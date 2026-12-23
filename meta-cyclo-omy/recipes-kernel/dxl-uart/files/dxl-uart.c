// SPDX-License-Identifier: GPL-2.0+
/*
 * dxl-uart.c - Low-latency PL011 UART driver for Dynamixel communication
 *
 * Bypasses the Linux TTY layer entirely, providing a minimal character device
 * (/dev/dxlN) with direct PL011 register access, IRQ-driven ring buffer,
 * and sub-100us RX latency.
 *
 * Designed for Raspberry Pi 5 (RP1 PL011 UARTs) at up to 6.25Mbps.
 * Supports optional DMA RX (eliminates per-byte MMIO reads over PCIe)
 * with automatic fallback to PIO when DMA is unavailable.
 * TX uses PIO. RTIS (receive timeout interrupt) provides immediate
 * end-of-packet notification in both DMA and PIO modes.
 *
 * Uses spinlock_t (not raw_spinlock_t) so the IRQ handler is force-threaded
 * on PREEMPT_RT. This matches the stock amba-pl011.c and prevents system
 * freeze when MMIO reads stall due to RP1 PCIe bus contention with Ethernet.
 */

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/poll.h>
#include <linux/clk.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/mutex.h>
#include <linux/dmaengine.h>
#include <linux/dma-mapping.h>

#include "dxl-uart.h"

/* ========================================================================
 * PL011 Register Offsets
 * ======================================================================== */
#define PL011_DR        0x00    /* Data Register */
#define PL011_RSR       0x04    /* Receive Status / Error Clear */
#define PL011_FR        0x18    /* Flag Register */
#define PL011_IBRD      0x24    /* Integer Baud Rate Divisor */
#define PL011_FBRD      0x28    /* Fractional Baud Rate Divisor */
#define PL011_LCRH      0x2C    /* Line Control Register */
#define PL011_CR        0x30    /* Control Register */
#define PL011_IFLS      0x34    /* Interrupt FIFO Level Select */
#define PL011_IMSC      0x38    /* Interrupt Mask Set/Clear */
#define PL011_RIS       0x3C    /* Raw Interrupt Status */
#define PL011_MIS       0x40    /* Masked Interrupt Status */
#define PL011_ICR       0x44    /* Interrupt Clear Register */
#define PL011_DMACR     0x48    /* DMA Control Register */

/* DMA Control Register bits */
#define PL011_DMACR_RXDMAE  BIT(0)  /* RX DMA enable */
#define PL011_DMACR_TXDMAE  BIT(1)  /* TX DMA enable */
#define PL011_DMACR_DMAONERR BIT(2) /* DMA on error */

/* Flag Register bits */
#define PL011_FR_TXFE   BIT(7)  /* TX FIFO empty */
#define PL011_FR_RXFF   BIT(6)  /* RX FIFO full */
#define PL011_FR_TXFF   BIT(5)  /* TX FIFO full */
#define PL011_FR_RXFE   BIT(4)  /* RX FIFO empty */
#define PL011_FR_BUSY   BIT(3)  /* UART busy transmitting */

/* Control Register bits */
#define PL011_CR_RXE    BIT(9)  /* Receive enable */
#define PL011_CR_TXE    BIT(8)  /* Transmit enable */
#define PL011_CR_UARTEN BIT(0)  /* UART enable */

/* Line Control Register bits */
#define PL011_LCRH_WLEN8 (3 << 5) /* 8 data bits */
#define PL011_LCRH_FEN   BIT(4)   /* FIFO enable */

/* FIFO Level Select */
#define PL011_IFLS_RX1_8 (0 << 3) /* RX trigger at 1/8 full (4/32 bytes) */
#define PL011_IFLS_RX2_8 (1 << 3) /* RX trigger at 1/4 full (8/32 bytes) */
#define PL011_IFLS_RX4_8 (2 << 3) /* RX trigger at 4/8 full (16/32 bytes) */
#define PL011_IFLS_TX4_8 (2 << 0) /* TX trigger at 4/8 full */

/* Interrupt bits (shared across IMSC, RIS, MIS, ICR) */
#define PL011_INT_OE    BIT(10) /* Overrun error */
#define PL011_INT_BE    BIT(9)  /* Break error */
#define PL011_INT_PE    BIT(8)  /* Parity error */
#define PL011_INT_FE    BIT(7)  /* Framing error */
#define PL011_INT_RT    BIT(6)  /* Receive timeout (RTIS) */
#define PL011_INT_TX    BIT(5)  /* Transmit */
#define PL011_INT_RX    BIT(4)  /* Receive (FIFO level) */

#define PL011_INT_ERR   (PL011_INT_OE | PL011_INT_BE | PL011_INT_PE | PL011_INT_FE)

/* DR error bits */
#define PL011_DR_OE     BIT(11)
#define PL011_DR_BE     BIT(10)
#define PL011_DR_PE     BIT(9)
#define PL011_DR_FE     BIT(8)

/* All interrupts we care about */
#define PL011_ICR_ALL   0x7FF

/* ========================================================================
 * termios2 ioctl support (for baud rate compatibility with stty / SDK)
 * ======================================================================== */
#ifndef BOTHER
#define BOTHER  0010000
#endif
#ifndef CS8
#define CS8     0000060
#endif
/* Minimal termios2 struct matching aarch64 ABI (44 bytes) */
struct dxl_termios2 {
	u32 c_iflag;
	u32 c_oflag;
	u32 c_cflag;
	u32 c_lflag;
	u8  c_line;
	u8  c_cc[19];
	u32 c_ispeed;
	u32 c_ospeed;
};
/* ioctl numbers for TCGETS2/TCSETS2 on aarch64 (stable ABI) */
#define DXL_TCGETS2     _IOR('T', 0x2A, struct dxl_termios2)
#define DXL_TCSETS2     _IOW('T', 0x2B, struct dxl_termios2)
#define DXL_TCSETSW2    _IOW('T', 0x2C, struct dxl_termios2)
#define DXL_TCSETSF2    _IOW('T', 0x2D, struct dxl_termios2)

/* Standard ioctl numbers */
#ifndef FIONREAD
#define FIONREAD        0x541B
#endif
#ifndef TCFLSH
#define TCFLSH          0x540B
#endif

/* ========================================================================
 * Ring Buffer
 * ======================================================================== */
#define DXL_RING_BITS   12              /* 4096 bytes */
#define DXL_RING_SIZE   (1 << DXL_RING_BITS)
#define DXL_RING_MASK   (DXL_RING_SIZE - 1)

/* ========================================================================
 * Driver Constants
 * ======================================================================== */
#define DXL_MAX_DEVICES 6
#define DXL_FIFO_SIZE   32              /* PL011 FIFO depth on RP1 */
#define DXL_TX_TIMEOUT  (HZ / 10)      /* 100ms TX timeout */
#define DXL_DMA_BUF_SIZE PAGE_SIZE      /* DMA RX buffer size (4KB) */
#define DRIVER_NAME     "dxl-uart"

/* ========================================================================
 * Per-device Structure
 * ======================================================================== */
struct dxl_port {
	/* Hardware */
	void __iomem            *base;
	struct device           *dev;
	int                      irq;
	struct clk              *uartclk;
	struct clk              *apb_pclk;
	unsigned int             clk_rate;      /* UART reference clock Hz */
	int                      baudrate;

	/* Character device */
	struct cdev              cdev;
	dev_t                    devno;
	int                      index;

	/* Ring buffer: ISR writes at head, userspace reads from tail */
	u8                       ring_buf[DXL_RING_SIZE];
	unsigned int             ring_head;     /* modified by ISR only */
	unsigned int             ring_tail;     /* modified by reader only */

	/* Synchronization */
	spinlock_t               lock;          /* protects HW regs + ring buf */
	wait_queue_head_t        rx_wait;       /* woken from thread handler */
	struct mutex             mutex;         /* serializes ioctl config */

	/* State */
	atomic_t                 open_count;

	/* DMA RX (optional, falls back to PIO if unavailable) */
	struct {
		struct dma_chan  *chan;       /* RX DMA channel */
		dma_addr_t       dma_a;     /* Buffer A physical addr */
		dma_addr_t       dma_b;     /* Buffer B physical addr */
		char            *buf_a;     /* Buffer A virtual addr */
		char            *buf_b;     /* Buffer B virtual addr */
		dma_cookie_t     cookie;    /* Current DMA transaction */
		bool             running;   /* DMA transfer active */
		bool             use_buf_b; /* Which buffer is active */
	} dmarx;
	bool                     using_rx_dma;  /* DMA RX enabled */
	resource_size_t          mapbase;       /* Physical base for DMA */
	u32                      dmacr;         /* Cached DMACR register */

	/* Statistics */
	u32                      stat_rx_bytes;
	u32                      stat_tx_bytes;
	u32                      stat_overrun;
	u32                      stat_framing_err;
	u32                      stat_parity_err;
	u32                      stat_break_err;
	u32                      stat_rx_irqs;
	u32                      stat_dma_rx_bytes; /* bytes from DMA buffer */
	u32                      stat_pio_rx_bytes; /* bytes from PIO FIFO drain */
};

/* ========================================================================
 * Global State
 * ======================================================================== */
static dev_t dxl_devno_base;
static struct class *dxl_class;
static DEFINE_IDA(dxl_ida);

/* ========================================================================
 * Register Access Helpers
 * ======================================================================== */
static inline u32 pl011_read(struct dxl_port *port, unsigned int reg)
{
	return readl_relaxed(port->base + reg);
}

static inline void pl011_write(struct dxl_port *port, unsigned int reg, u32 val)
{
	writel_relaxed(val, port->base + reg);
}

/* ========================================================================
 * Ring Buffer Helpers (single-producer single-consumer, lock-free)
 * ======================================================================== */
static inline unsigned int ring_count(struct dxl_port *port)
{
	unsigned int head = smp_load_acquire(&port->ring_head);
	unsigned int tail = smp_load_acquire(&port->ring_tail);

	return (head - tail) & DXL_RING_MASK;
}

static inline unsigned int ring_space(struct dxl_port *port)
{
	return DXL_RING_SIZE - 1 - ring_count(port);
}

/* Called from ISR only (single producer) */
static inline void ring_put(struct dxl_port *port, u8 byte)
{
	unsigned int head = port->ring_head;

	port->ring_buf[head] = byte;
	smp_store_release(&port->ring_head, (head + 1) & DXL_RING_MASK);
}

/* ========================================================================
 * PIO RX: Drain FIFO into ring buffer (used as PIO fallback and by DMA
 * to drain residual FIFO bytes after a DMA transfer)
 * ======================================================================== */

/* Drain FIFO into ring buffer. Called with port->lock held. */
static unsigned int dxl_rx_chars(struct dxl_port *port)
{
	u32 dr;
	unsigned int count = 0;

	while (!(pl011_read(port, PL011_FR) & PL011_FR_RXFE)) {
		dr = pl011_read(port, PL011_DR);

		/* Track errors */
		if (dr & PL011_DR_OE)
			port->stat_overrun++;
		if (dr & PL011_DR_FE)
			port->stat_framing_err++;
		if (dr & PL011_DR_PE)
			port->stat_parity_err++;
		if (dr & PL011_DR_BE)
			port->stat_break_err++;

		/* Store data byte (drop if ring buffer full) */
		if (ring_space(port) > 0) {
			ring_put(port, (u8)(dr & 0xFF));
			count++;
		} else {
			port->stat_overrun++;
		}
	}

	port->stat_rx_bytes += count;
	port->stat_pio_rx_bytes += count;
	port->stat_rx_irqs++;

	return count;
}

/* ========================================================================
 * DMA RX Support (optional, transparent fallback to PIO)
 *
 * Adapted from stock amba-pl011.c DMA implementation.
 * Uses double-buffered DMA with RTIS (receive timeout) interrupt
 * for end-of-packet detection. The RTIS handler pauses DMA, copies
 * the partial buffer to the ring, drains residual FIFO via PIO,
 * and retriggers DMA on the alternate buffer.
 *
 * Unlike the stock driver, we use a minimal DMA completion callback
 * (no data processing) because:
 *   1. Dynamixel packets are small (<<4096 bytes), so the DMA buffer
 *      should never fill during normal operation.
 *   2. A complex callback races with the RTIS hardirq handler: both
 *      try to terminate/retrigger the same DMA channel, which can
 *      corrupt the RP1 DMA controller state and cause a permanent
 *      dead state (no further data received).
 *   3. If the buffer does fill (pathological case), the RTIS or error
 *      interrupt recovers by processing the full buffer + FIFO.
 * ======================================================================== */

static void dxl_dma_rx_callback(void *data);

/*
 * Probe for RX DMA channel during driver probe.
 * If DMA is unavailable, driver continues with PIO -- no error.
 */
static void dxl_dma_rx_probe(struct dxl_port *port)
{
	struct device *dev = port->dev;
	struct dma_slave_config rx_conf;
	struct dma_chan *chan;
	struct dma_slave_caps caps;

	chan = dma_request_chan(dev, "rx");
	if (IS_ERR(chan)) {
		if (PTR_ERR(chan) != -ENODEV && PTR_ERR(chan) != -ENOENT)
			dev_dbg(dev, "DMA RX channel request failed: %ld\n",
				PTR_ERR(chan));
		dev_info(dev, "no RX DMA channel, using PIO\n");
		port->using_rx_dma = false;
		return;
	}

	/*
	 * Check DMA controller capabilities: we need byte-level residue
	 * reporting to know how many bytes were received on timeout.
	 */
	if (dma_get_slave_caps(chan, &caps) == 0) {
		if (caps.residue_granularity ==
				DMA_RESIDUE_GRANULARITY_DESCRIPTOR) {
			dma_release_channel(chan);
			dev_info(dev, "RX DMA disabled - no residue processing\n");
			port->using_rx_dma = false;
			return;
		}
	}

	/* Configure DMA slave for RX: device-to-memory, 1 byte width */
	memset(&rx_conf, 0, sizeof(rx_conf));
	rx_conf.src_addr = port->mapbase + PL011_DR;
	rx_conf.src_addr_width = DMA_SLAVE_BUSWIDTH_1_BYTE;
	rx_conf.dst_addr_width = DMA_SLAVE_BUSWIDTH_1_BYTE;
	rx_conf.direction = DMA_DEV_TO_MEM;
	rx_conf.src_maxburst = 4; /* RP1 DMA max burst = 4 */
	rx_conf.device_fc = false;

	dmaengine_slave_config(chan, &rx_conf);
	port->dmarx.chan = chan;
	port->using_rx_dma = true;

	dev_info(dev, "DMA RX channel: %s\n", dma_chan_name(chan));
}

/*
 * Trigger a DMA transfer on the currently active buffer.
 * Called with port->lock held.
 * Returns 0 on success, negative on failure (caller falls back to PIO).
 */
static int dxl_dma_rx_trigger(struct dxl_port *port)
{
	struct dma_chan *rxchan = port->dmarx.chan;
	struct dma_async_tx_descriptor *desc;
	dma_addr_t dma_addr;

	if (!rxchan)
		return -EIO;

	dma_addr = port->dmarx.use_buf_b ?
		port->dmarx.dma_b : port->dmarx.dma_a;

	desc = dmaengine_prep_slave_single(rxchan, dma_addr, DXL_DMA_BUF_SIZE,
					   DMA_DEV_TO_MEM,
					   DMA_PREP_INTERRUPT | DMA_CTRL_ACK);
	if (!desc) {
		port->dmarx.running = false;
		dmaengine_terminate_all(rxchan);
		return -EBUSY;
	}

	desc->callback = dxl_dma_rx_callback;
	desc->callback_param = port;
	port->dmarx.cookie = dmaengine_submit(desc);
	dma_async_issue_pending(rxchan);

	/* Enable RX DMA in hardware */
	port->dmacr |= PL011_DMACR_RXDMAE;
	pl011_write(port, PL011_DMACR, port->dmacr);
	port->dmarx.running = true;

	/*
	 * Disable RXIS (FIFO level interrupt) -- DMA handles bulk data.
	 * This is done on every trigger (not just initial start) as a
	 * safety net: if RXIS were left enabled, the PIO hardirq path
	 * would race with DMA reading the same FIFO, corrupting data.
	 * Matches stock amba-pl011.c pl011_dma_rx_trigger_dma() behavior.
	 */
	{
		u32 imsc = pl011_read(port, PL011_IMSC);

		imsc &= ~PL011_INT_RX;
		pl011_write(port, PL011_IMSC, imsc);
	}

	return 0;
}

/*
 * Allocate DMA buffers and start DMA RX.
 * Called from open/set_baudrate when DMA is available.
 */
static int dxl_dma_rx_start(struct dxl_port *port)
{
	struct dma_chan *chan = port->dmarx.chan;
	unsigned long flags;
	int ret;

	if (!port->using_rx_dma || !chan)
		return -ENODEV;

	/* Allocate double buffers if not already allocated */
	if (!port->dmarx.buf_a) {
		port->dmarx.buf_a = dma_alloc_coherent(chan->device->dev,
				DXL_DMA_BUF_SIZE, &port->dmarx.dma_a,
				GFP_KERNEL);
		if (!port->dmarx.buf_a)
			return -ENOMEM;
	}
	if (!port->dmarx.buf_b) {
		port->dmarx.buf_b = dma_alloc_coherent(chan->device->dev,
				DXL_DMA_BUF_SIZE, &port->dmarx.dma_b,
				GFP_KERNEL);
		if (!port->dmarx.buf_b) {
			dma_free_coherent(chan->device->dev, DXL_DMA_BUF_SIZE,
					  port->dmarx.buf_a, port->dmarx.dma_a);
			port->dmarx.buf_a = NULL;
			return -ENOMEM;
		}
	}

	port->dmarx.use_buf_b = false;

	spin_lock_irqsave(&port->lock, flags);

	/* Trigger first DMA transfer */
	ret = dxl_dma_rx_trigger(port);
	if (ret == 0) {
		/*
		 * dxl_dma_rx_trigger() already disabled RXIS. Additionally
		 * ensure RTIS (receive timeout) and error IRQs are enabled.
		 * RTIS fires when data stops arriving -- needed for
		 * end-of-packet detection in Dynamixel protocol.
		 */
		u32 imsc = pl011_read(port, PL011_IMSC);

		imsc |= PL011_INT_RT | PL011_INT_ERR;
		pl011_write(port, PL011_IMSC, imsc);

		dev_dbg(port->dev, "DMA RX started\n");
	}

	spin_unlock_irqrestore(&port->lock, flags);

	return ret;
}

/*
 * Copy `pending` bytes from a DMA buffer into the ring buffer.
 * Called with port->lock held. Returns number of bytes copied.
 */
static unsigned int dxl_dma_rx_chars(struct dxl_port *port,
				     const char *buf, u32 pending)
{
	unsigned int count = 0;
	unsigned int space;
	u32 i;

	space = ring_space(port);
	if (pending > space) {
		port->stat_overrun += (pending - space);
		pending = space;
	}

	for (i = 0; i < pending; i++) {
		ring_put(port, buf[i]);
		count++;
	}

	port->stat_rx_bytes += count;
	port->stat_dma_rx_bytes += count;
	return count;
}

/*
 * Handle RTIS or error interrupt while DMA is running.
 * Pauses DMA, copies partial buffer to ring, drains remaining FIFO via PIO,
 * switches buffer, and retriggers DMA.
 * Called with port->lock held. Returns total bytes received.
 */
static unsigned int dxl_dma_rx_irq(struct dxl_port *port)
{
	struct dma_chan *rxchan = port->dmarx.chan;
	struct dma_tx_state state;
	const char *buf;
	size_t pending;
	unsigned int count = 0;

	/*
	 * Pause DMA first so we can trust the residue counter.
	 * Do this before disabling RXDMAE to avoid FIFO overflow.
	 */
	if (dmaengine_pause(rxchan))
		dev_err(port->dev, "unable to pause DMA transfer\n");

	rxchan->device->device_tx_status(rxchan, port->dmarx.cookie, &state);

	/* Disable RX DMA -- incoming data waits in the FIFO */
	port->dmacr &= ~PL011_DMACR_RXDMAE;
	pl011_write(port, PL011_DMACR, port->dmacr);
	port->dmarx.running = false;

	/* Calculate bytes received in DMA buffer */
	buf = port->dmarx.use_buf_b ?
		port->dmarx.buf_b : port->dmarx.buf_a;

	/*
	 * Sanity check: residue should never exceed the buffer size.
	 * If it does, the DMA state is corrupted -- skip the DMA buffer
	 * and fall through to PIO FIFO drain.
	 */
	if (state.residue > DXL_DMA_BUF_SIZE) {
		dev_err(port->dev, "DMA residue %u > buf %u, skipping DMA data\n",
			state.residue, DXL_DMA_BUF_SIZE);
		pending = 0;
	} else {
		pending = DXL_DMA_BUF_SIZE - state.residue;
	}

	/* Terminate the paused transfer */
	dmaengine_terminate_all(rxchan);

	/* Copy DMA buffer data to ring */
	if (pending > 0)
		count += dxl_dma_rx_chars(port, buf, pending);

	/* Drain any remaining bytes from the FIFO via PIO (errors live here) */
	count += dxl_rx_chars(port);

	/* Switch buffer and retrigger DMA */
	port->dmarx.use_buf_b = !port->dmarx.use_buf_b;
	if (dxl_dma_rx_trigger(port)) {
		/*
		 * DMA retrigger failed -- fall back to PIO mode.
		 * Re-enable RXIS so the PIO ISR handles incoming data.
		 */
		u32 imsc = pl011_read(port, PL011_IMSC);

		imsc |= PL011_INT_RX;
		pl011_write(port, PL011_IMSC, imsc);
		dev_dbg(port->dev, "DMA retrigger failed, falling back to PIO\n");
	}

	return count;
}

/*
 * DMA completion callback: the DMA buffer is full.
 *
 * For Dynamixel protocol, packets are small (<<4096 bytes), so this
 * should rarely fire. We intentionally do NOT process data here to
 * avoid a race with the RTIS hardirq handler (both would try to
 * terminate/retrigger the same DMA channel, corrupting RP1 DMA state).
 *
 * Recovery: the FIFO buffers incoming data after DMA stops. The next
 * RTIS or error interrupt fires, and dxl_dma_rx_irq() handles it:
 * it sees residue=0 (completed transfer), copies the full DMA buffer,
 * drains the FIFO, and retriggers DMA.
 */
static void dxl_dma_rx_callback(void *data)
{
	struct dxl_port *port = data;

	dev_warn_ratelimited(port->dev,
			     "DMA RX buffer full (%u bytes) -- RTIS/error IRQ will recover\n",
			     DXL_DMA_BUF_SIZE);
}

/*
 * Stop DMA and free buffers. Called from release.
 */
static void dxl_dma_rx_stop(struct dxl_port *port)
{
	unsigned long flags;

	if (!port->using_rx_dma || !port->dmarx.chan)
		return;

	spin_lock_irqsave(&port->lock, flags);

	/* Disable RX DMA in hardware */
	port->dmacr &= ~PL011_DMACR_RXDMAE;
	pl011_write(port, PL011_DMACR, port->dmacr);
	port->dmarx.running = false;

	spin_unlock_irqrestore(&port->lock, flags);

	dmaengine_terminate_all(port->dmarx.chan);

	/* Free DMA buffers */
	if (port->dmarx.buf_a) {
		dma_free_coherent(port->dmarx.chan->device->dev,
				  DXL_DMA_BUF_SIZE,
				  port->dmarx.buf_a, port->dmarx.dma_a);
		port->dmarx.buf_a = NULL;
	}
	if (port->dmarx.buf_b) {
		dma_free_coherent(port->dmarx.chan->device->dev,
				  DXL_DMA_BUF_SIZE,
				  port->dmarx.buf_b, port->dmarx.dma_b);
		port->dmarx.buf_b = NULL;
	}
}

/* ========================================================================
 * UART Configuration
 * ======================================================================== */
static void dxl_uart_disable(struct dxl_port *port)
{
	u32 cr, lcrh;
	int timeout = 10000; /* ~10ms at cpu_relax pace */

	/* Disable UART */
	cr = pl011_read(port, PL011_CR);
	cr &= ~(PL011_CR_UARTEN | PL011_CR_TXE | PL011_CR_RXE);
	pl011_write(port, PL011_CR, cr);

	/* Wait for current TX to finish */
	while ((pl011_read(port, PL011_FR) & PL011_FR_BUSY) && --timeout > 0)
		cpu_relax();

	/* Disable all interrupts */
	pl011_write(port, PL011_IMSC, 0);

	/* Clear all pending interrupts */
	pl011_write(port, PL011_ICR, PL011_ICR_ALL);

	/* Flush FIFOs by toggling FIFO enable */
	lcrh = pl011_read(port, PL011_LCRH);
	pl011_write(port, PL011_LCRH, lcrh & ~PL011_LCRH_FEN);
}

static int dxl_set_baudrate(struct dxl_port *port, int baudrate)
{
	u32 ibrd, fbrd;
	u64 divisor;

	if (baudrate <= 0)
		return -EINVAL;

	/*
	 * Baud rate divisor = UARTCLK / (16 * baud)
	 * We compute: divisor_fixed = UARTCLK * 4 / baud
	 *   IBRD = divisor_fixed >> 6
	 *   FBRD = divisor_fixed & 0x3F
	 */
	divisor = (u64)port->clk_rate * 4;
	do_div(divisor, baudrate);

	ibrd = (u32)(divisor >> 6);
	fbrd = (u32)(divisor & 0x3F);

	if (ibrd == 0 && fbrd == 0) {
		dev_err(port->dev, "baud rate %d too high for clock %u Hz\n",
			baudrate, port->clk_rate);
		return -EINVAL;
	}
	if (ibrd > 0xFFFF) {
		dev_err(port->dev, "baud rate %d too low for clock %u Hz\n",
			baudrate, port->clk_rate);
		return -EINVAL;
	}

	/*
	 * Stop any in-flight DMA before disabling the UART.
	 * An active DMA transfer or its completion callback could race
	 * with the UART reconfiguration below, reading stale FIFO data
	 * or writing to registers mid-reconfigure.
	 */
	if (port->dmarx.running)
		dxl_dma_rx_stop(port);

	/* Disable UART for reconfiguration */
	dxl_uart_disable(port);

	/* Set baud rate divisors */
	pl011_write(port, PL011_IBRD, ibrd);
	pl011_write(port, PL011_FBRD, fbrd);

	/* Set line control: 8N1, FIFO enabled */
	pl011_write(port, PL011_LCRH, PL011_LCRH_WLEN8 | PL011_LCRH_FEN);

	/*
	 * Set FIFO levels:
	 *   RX 1/4 (8 bytes) - must be strictly greater than DMA burst (4)
	 *   so the FIFO always retains bytes after a DMA burst drain.
	 *   This guarantees RTIS fires at end-of-packet (RTIS requires
	 *   FIFO non-empty). With threshold=8 and burst=4, the FIFO
	 *   retains at least 4 bytes, giving reliable end-of-packet
	 *   detection. Leaves 24 bytes of headroom (~38us at 6.25Mbps)
	 *   for PIO fallback mode.
	 *   TX 4/8 - not critical since we PIO-write directly.
	 */
	pl011_write(port, PL011_IFLS, PL011_IFLS_RX2_8 | PL011_IFLS_TX4_8);

	/* Clear all pending interrupts */
	pl011_write(port, PL011_ICR, PL011_ICR_ALL);

	/* Reset DMA control */
	port->dmacr = 0;
	pl011_write(port, PL011_DMACR, 0);

	/* Enable RX + error interrupts (DMA start will adjust if needed) */
	pl011_write(port, PL011_IMSC,
		    PL011_INT_RX | PL011_INT_RT | PL011_INT_ERR);

	/* Enable UART: TX + RX + UARTEN */
	pl011_write(port, PL011_CR,
		    PL011_CR_UARTEN | PL011_CR_TXE | PL011_CR_RXE);

	port->baudrate = baudrate;

	/* Start DMA RX if available and device is open */
	if (port->using_rx_dma && atomic_read(&port->open_count) > 0)
		dxl_dma_rx_start(port);

	dev_info(port->dev, "baud rate set to %d (IBRD=%u FBRD=%u clk=%u dma=%s)\n",
		 baudrate, ibrd, fbrd, port->clk_rate,
		 port->using_rx_dma ? "yes" : "no");

	return 0;
}

/* ========================================================================
 * Interrupt Handler
 *
 * Single handler using spinlock_t (not raw_spinlock_t). On PREEMPT_RT
 * this is force-threaded and the lock becomes a sleeping rt_mutex, so
 * MMIO stalls (from PCIe contention with Ethernet) block the handler
 * thread instead of freezing the CPU. This matches the stock
 * amba-pl011.c architecture.
 *
 * With DMA active, only RTIS (receive timeout) and error interrupts
 * fire. The handler pauses DMA, copies the partial buffer, drains
 * residual FIFO via PIO, and retriggers DMA. Without DMA, the handler
 * drains the FIFO directly (PIO mode).
 * ======================================================================== */

static irqreturn_t dxl_irq_handler(int irq, void *dev_id)
{
	struct dxl_port *port = dev_id;
	u32 status;
	unsigned long flags;
	unsigned int pass_limit = 256;
	int handled = 0;
	unsigned int rx_count = 0;

	spin_lock_irqsave(&port->lock, flags);

	do {
		status = pl011_read(port, PL011_MIS);
		if (!status)
			break;

		if (status & (PL011_INT_RX | PL011_INT_RT | PL011_INT_ERR)) {
			if (port->dmarx.running) {
				rx_count += dxl_dma_rx_irq(port);
			} else {
				rx_count += dxl_rx_chars(port);
			}
		}

		/*
		 * Clear handled interrupts, but NOT condition-based flags
		 * (RXIS, RTIS, TXIS) -- they self-clear when the FIFO state
		 * changes. Matches stock amba-pl011.c behavior.
		 */
		pl011_write(port, PL011_ICR,
			    status & ~(PL011_INT_RX | PL011_INT_RT | PL011_INT_TX));

		handled = 1;
	} while (--pass_limit > 0);

	spin_unlock_irqrestore(&port->lock, flags);

	if (!handled)
		return IRQ_NONE;

	/* Wake userspace poll/read waiters */
	if (rx_count > 0)
		wake_up_interruptible(&port->rx_wait);

	return IRQ_HANDLED;
}

/* ========================================================================
 * File Operations
 * ======================================================================== */
static int dxl_fop_open(struct inode *inode, struct file *filp)
{
	struct dxl_port *port;

	port = container_of(inode->i_cdev, struct dxl_port, cdev);

	/* Single-open only */
	if (atomic_cmpxchg(&port->open_count, 0, 1) != 0)
		return -EBUSY;

	filp->private_data = port;

	/* Reset ring buffer */
	port->ring_head = 0;
	port->ring_tail = 0;

	/* Drain stale data from hardware FIFO */
	{
		unsigned long flags;

		spin_lock_irqsave(&port->lock, flags);
		while (!(pl011_read(port, PL011_FR) & PL011_FR_RXFE))
			(void)pl011_read(port, PL011_DR);
		spin_unlock_irqrestore(&port->lock, flags);
	}

	/* If baud rate already configured, ensure UART and IRQs are active */
	if (port->baudrate > 0) {
		pl011_write(port, PL011_ICR, PL011_ICR_ALL);
		pl011_write(port, PL011_IMSC,
			    PL011_INT_RX | PL011_INT_RT | PL011_INT_ERR);
		pl011_write(port, PL011_CR,
			    PL011_CR_UARTEN | PL011_CR_TXE | PL011_CR_RXE);

		/* Start DMA RX if available */
		if (port->using_rx_dma)
			dxl_dma_rx_start(port);
	}

	dev_dbg(port->dev, "opened (baud=%d, dma=%s)\n",
		port->baudrate, port->using_rx_dma ? "yes" : "no");
	return 0;
}

static int dxl_fop_release(struct inode *inode, struct file *filp)
{
	struct dxl_port *port = filp->private_data;

	/* Stop DMA RX first */
	dxl_dma_rx_stop(port);

	/* Disable interrupts */
	pl011_write(port, PL011_IMSC, 0);
	pl011_write(port, PL011_ICR, PL011_ICR_ALL);

	/* Disable DMA */
	port->dmacr = 0;
	pl011_write(port, PL011_DMACR, 0);

	/* Wait for any in-flight ISR to complete */
	synchronize_irq(port->irq);

	atomic_set(&port->open_count, 0);
	dev_dbg(port->dev, "closed\n");
	return 0;
}

static ssize_t dxl_fop_read(struct file *filp, char __user *buf,
			     size_t count, loff_t *ppos)
{
	struct dxl_port *port = filp->private_data;
	unsigned int head, tail, avail, n, first_chunk;
	u8 tmp[256];
	int ret;

	if (count == 0)
		return 0;

	/* Wait for data if blocking mode */
	if (ring_count(port) == 0) {
		if (filp->f_flags & O_NONBLOCK)
			return -EAGAIN;

		ret = wait_event_interruptible(port->rx_wait,
					       ring_count(port) > 0);
		if (ret)
			return ret;
	}

	/* Snapshot head with acquire semantics */
	head = smp_load_acquire(&port->ring_head);
	tail = port->ring_tail;
	avail = (head - tail) & DXL_RING_MASK;

	/* Limit copy to available data, requested amount, and buffer size */
	n = min_t(size_t, count, avail);
	n = min_t(size_t, n, sizeof(tmp));

	/* Copy from ring buffer, handling wrap-around */
	first_chunk = DXL_RING_SIZE - (tail & DXL_RING_MASK);
	if (n <= first_chunk) {
		memcpy(tmp, &port->ring_buf[tail], n);
	} else {
		memcpy(tmp, &port->ring_buf[tail], first_chunk);
		memcpy(tmp + first_chunk, port->ring_buf, n - first_chunk);
	}

	if (copy_to_user(buf, tmp, n))
		return -EFAULT;

	/* Advance tail with release semantics */
	smp_store_release(&port->ring_tail, (tail + n) & DXL_RING_MASK);

	return n;
}

static ssize_t dxl_fop_write(struct file *filp, const char __user *buf,
			      size_t count, loff_t *ppos)
{
	struct dxl_port *port = filp->private_data;
	u8 tx_buf[256];
	size_t to_send, written = 0;
	unsigned long timeout;

	if (count == 0)
		return 0;

	to_send = min(count, sizeof(tx_buf));
	if (copy_from_user(tx_buf, buf, to_send))
		return -EFAULT;

	timeout = jiffies + DXL_TX_TIMEOUT;

	/*
	 * PIO write: push bytes directly into TX FIFO.
	 * At 6.25Mbps, each byte clears in ~1.6us, so the busy-wait
	 * between FIFO-full checks is very brief.
	 */
	while (written < to_send) {
		if (!(pl011_read(port, PL011_FR) & PL011_FR_TXFF)) {
			pl011_write(port, PL011_DR, tx_buf[written]);
			written++;
		} else {
			if (time_after(jiffies, timeout))
				return written > 0 ? (ssize_t)written : -ETIMEDOUT;
			cpu_relax();
		}
	}

	port->stat_tx_bytes += written;
	return written;
}

static __poll_t dxl_fop_poll(struct file *filp, struct poll_table_struct *wait)
{
	struct dxl_port *port = filp->private_data;
	__poll_t mask = 0;

	poll_wait(filp, &port->rx_wait, wait);

	if (ring_count(port) > 0)
		mask |= EPOLLIN | EPOLLRDNORM;

	if (!(pl011_read(port, PL011_FR) & PL011_FR_TXFF))
		mask |= EPOLLOUT | EPOLLWRNORM;

	return mask;
}

static long dxl_fop_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct dxl_port *port = filp->private_data;
	int ret = 0;

	switch (cmd) {
	case FIONREAD: {
		int avail = ring_count(port);

		if (put_user(avail, (int __user *)arg))
			return -EFAULT;
		return 0;
	}

	case TCFLSH: {
		unsigned long flags;
		int queue = (int)arg;

		if (queue == 0 /* TCIFLUSH */ || queue == 2 /* TCIOFLUSH */) {
			spin_lock_irqsave(&port->lock, flags);
			port->ring_head = 0;
			port->ring_tail = 0;
			/* Drain hardware RX FIFO */
			while (!(pl011_read(port, PL011_FR) & PL011_FR_RXFE))
				(void)pl011_read(port, PL011_DR);
			spin_unlock_irqrestore(&port->lock, flags);
		}
		if (queue == 1 /* TCOFLUSH */ || queue == 2 /* TCIOFLUSH */) {
			/* Wait for TX FIFO to empty */
			unsigned long tmout = jiffies + DXL_TX_TIMEOUT;

			while (!(pl011_read(port, PL011_FR) & PL011_FR_TXFE)) {
				if (time_after(jiffies, tmout))
					return -ETIMEDOUT;
				cpu_relax();
			}
		}
		return 0;
	}

	case DXL_SET_BAUDRATE: {
		int baudrate;

		if (get_user(baudrate, (int __user *)arg))
			return -EFAULT;
		mutex_lock(&port->mutex);
		ret = dxl_set_baudrate(port, baudrate);
		mutex_unlock(&port->mutex);
		return ret;
	}

	case DXL_GET_BAUDRATE: {
		if (put_user(port->baudrate, (int __user *)arg))
			return -EFAULT;
		return 0;
	}

	case DXL_GET_STATS: {
		struct dxl_stats st;

		st.rx_bytes      = port->stat_rx_bytes;
		st.tx_bytes      = port->stat_tx_bytes;
		st.overrun       = port->stat_overrun;
		st.framing_err   = port->stat_framing_err;
		st.parity_err    = port->stat_parity_err;
		st.break_err     = port->stat_break_err;
		st.rx_irqs       = port->stat_rx_irqs;
		st.dma_rx_bytes  = port->stat_dma_rx_bytes;
		st.pio_rx_bytes  = port->stat_pio_rx_bytes;
		if (copy_to_user((void __user *)arg, &st, sizeof(st)))
			return -EFAULT;
		return 0;
	}

	default:
		break;
	}

	/* Handle TCGETS2 / TCSETS2 for baud rate compatibility */
	if (cmd == DXL_TCGETS2) {
		struct dxl_termios2 t = {};

		t.c_cflag = BOTHER | CS8;
		t.c_ispeed = port->baudrate;
		t.c_ospeed = port->baudrate;
		if (copy_to_user((void __user *)arg, &t, sizeof(t)))
			return -EFAULT;
		return 0;
	}

	if (cmd == DXL_TCSETS2 || cmd == DXL_TCSETSW2 || cmd == DXL_TCSETSF2) {
		struct dxl_termios2 t;

		if (copy_from_user(&t, (void __user *)arg, sizeof(t)))
			return -EFAULT;
		if (t.c_ospeed > 0 && (int)t.c_ospeed != port->baudrate) {
			mutex_lock(&port->mutex);
			ret = dxl_set_baudrate(port, t.c_ospeed);
			mutex_unlock(&port->mutex);
		}
		return ret;
	}

	return -ENOTTY;
}

static const struct file_operations dxl_fops = {
	.owner          = THIS_MODULE,
	.open           = dxl_fop_open,
	.release        = dxl_fop_release,
	.read           = dxl_fop_read,
	.write          = dxl_fop_write,
	.poll           = dxl_fop_poll,
	.unlocked_ioctl = dxl_fop_ioctl,
};

/* ========================================================================
 * Platform Driver
 * ======================================================================== */
static int dxl_uart_probe(struct platform_device *pdev)
{
	struct dxl_port *port;
	struct device *dev = &pdev->dev;
	struct device *char_dev;
	int ret, id;

	port = devm_kzalloc(dev, sizeof(*port), GFP_KERNEL);
	if (!port)
		return -ENOMEM;

	port->dev = dev;
	platform_set_drvdata(pdev, port);

	/* Map registers */
	port->base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(port->base))
		return PTR_ERR(port->base);

	/* Save physical base address for DMA slave config */
	{
		struct resource *res;

		res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
		if (res)
			port->mapbase = res->start;
	}

	/* Get IRQ */
	port->irq = platform_get_irq(pdev, 0);
	if (port->irq < 0)
		return port->irq;

	/* Get UART reference clock */
	port->uartclk = devm_clk_get(dev, "uartclk");
	if (IS_ERR(port->uartclk)) {
		port->uartclk = devm_clk_get(dev, NULL);
		if (IS_ERR(port->uartclk))
			return dev_err_probe(dev, PTR_ERR(port->uartclk),
					     "failed to get uart clock\n");
	}

	/* Get optional APB bus clock */
	port->apb_pclk = devm_clk_get_optional(dev, "apb_pclk");
	if (IS_ERR(port->apb_pclk))
		return PTR_ERR(port->apb_pclk);

	/* Enable clocks */
	ret = clk_prepare_enable(port->uartclk);
	if (ret)
		return ret;

	if (port->apb_pclk) {
		ret = clk_prepare_enable(port->apb_pclk);
		if (ret)
			goto err_uartclk;
	}

	/* Determine clock rate */
	port->clk_rate = clk_get_rate(port->uartclk);
	if (port->clk_rate == 0) {
		/* Fallback: read from device tree property */
		of_property_read_u32(dev->of_node, "clock-frequency",
				     &port->clk_rate);
	}
	if (port->clk_rate == 0) {
		dev_err(dev, "could not determine UART clock rate\n");
		ret = -EINVAL;
		goto err_apbclk;
	}

	/* Initialize synchronization primitives */
	spin_lock_init(&port->lock);
	init_waitqueue_head(&port->rx_wait);
	mutex_init(&port->mutex);
	atomic_set(&port->open_count, 0);

	/* Probe for RX DMA channel (optional, falls back to PIO) */
	dxl_dma_rx_probe(port);

	/* Disable UART hardware before requesting IRQ */
	dxl_uart_disable(port);

	/*
	 * Request IRQ -- shared (RPi5 UARTs share GIC SPI 121).
	 *
	 * Uses spinlock_t (not raw_spinlock_t) so on PREEMPT_RT the
	 * handler is force-threaded and the lock becomes a sleeping
	 * rt_mutex. This prevents system freeze if MMIO reads stall
	 * due to RP1 PCIe bus contention with Ethernet.
	 *
	 * This is the same approach as the stock amba-pl011.c driver.
	 */
	ret = devm_request_irq(dev, port->irq, dxl_irq_handler,
			       IRQF_SHARED, DRIVER_NAME, port);
	if (ret) {
		dev_err(dev, "failed to request IRQ %d: %d\n", port->irq, ret);
		goto err_apbclk;
	}

	/* Allocate unique device index */
	id = ida_alloc_max(&dxl_ida, DXL_MAX_DEVICES - 1, GFP_KERNEL);
	if (id < 0) {
		ret = id;
		goto err_apbclk;
	}
	port->index = id;
	port->devno = MKDEV(MAJOR(dxl_devno_base), MINOR(dxl_devno_base) + id);

	/* Initialize and register character device */
	cdev_init(&port->cdev, &dxl_fops);
	port->cdev.owner = THIS_MODULE;
	ret = cdev_add(&port->cdev, port->devno, 1);
	if (ret) {
		dev_err(dev, "cdev_add failed: %d\n", ret);
		goto err_ida;
	}

	/* Create /dev/dxlN device node */
	char_dev = device_create(dxl_class, dev, port->devno, NULL, "dxl%d", id);
	if (IS_ERR(char_dev)) {
		ret = PTR_ERR(char_dev);
		dev_err(dev, "device_create failed: %d\n", ret);
		goto err_cdev;
	}

	port->baudrate = 0; /* User must set via ioctl before communication */

	dev_info(dev, "dxl%d: PL011 UART, IRQ %d, clock %u Hz, DMA RX %s\n",
		 id, port->irq, port->clk_rate,
		 port->using_rx_dma ? "enabled" : "disabled (PIO)");

	return 0;

err_cdev:
	cdev_del(&port->cdev);
err_ida:
	ida_free(&dxl_ida, id);
err_apbclk:
	if (port->apb_pclk)
		clk_disable_unprepare(port->apb_pclk);
err_uartclk:
	clk_disable_unprepare(port->uartclk);
	return ret;
}

static int dxl_uart_remove(struct platform_device *pdev)
{
	struct dxl_port *port = platform_get_drvdata(pdev);

	dxl_dma_rx_stop(port);
	dxl_uart_disable(port);

	/* Release DMA channel */
	if (port->dmarx.chan) {
		dma_release_channel(port->dmarx.chan);
		port->dmarx.chan = NULL;
	}

	device_destroy(dxl_class, port->devno);
	cdev_del(&port->cdev);
	ida_free(&dxl_ida, port->index);

	if (port->apb_pclk)
		clk_disable_unprepare(port->apb_pclk);
	clk_disable_unprepare(port->uartclk);

	return 0;
}

static const struct of_device_id dxl_uart_of_match[] = {
	{ .compatible = "dxl,dxl-uart" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, dxl_uart_of_match);

static struct platform_driver dxl_uart_driver = {
	.probe  = dxl_uart_probe,
	.remove = dxl_uart_remove,
	.driver = {
		.name           = DRIVER_NAME,
		.of_match_table = dxl_uart_of_match,
	},
};

/* ========================================================================
 * Module Init / Exit
 * ======================================================================== */
static int __init dxl_uart_init(void)
{
	int ret;

	ret = alloc_chrdev_region(&dxl_devno_base, 0, DXL_MAX_DEVICES,
				  DRIVER_NAME);
	if (ret) {
		pr_err(DRIVER_NAME ": failed to allocate chrdev region: %d\n",
		       ret);
		return ret;
	}

	dxl_class = class_create(DRIVER_NAME);
	if (IS_ERR(dxl_class)) {
		ret = PTR_ERR(dxl_class);
		goto err_chrdev;
	}

	ret = platform_driver_register(&dxl_uart_driver);
	if (ret)
		goto err_class;

	pr_info(DRIVER_NAME ": driver loaded\n");
	return 0;

err_class:
	class_destroy(dxl_class);
err_chrdev:
	unregister_chrdev_region(dxl_devno_base, DXL_MAX_DEVICES);
	return ret;
}

static void __exit dxl_uart_exit(void)
{
	platform_driver_unregister(&dxl_uart_driver);
	class_destroy(dxl_class);
	unregister_chrdev_region(dxl_devno_base, DXL_MAX_DEVICES);
	pr_info(DRIVER_NAME ": driver unloaded\n");
}

module_init(dxl_uart_init);
module_exit(dxl_uart_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Low-latency PL011 UART driver for Dynamixel communication");
MODULE_AUTHOR("DXL");
