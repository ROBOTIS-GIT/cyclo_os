# dxl-uart: Low-Latency PL011 UART Driver for Dynamixel

A custom Linux kernel driver that bypasses the TTY layer entirely, providing direct character device access (`/dev/dxlN`) to PL011 UARTs on the Raspberry Pi 5 for sub-100us Dynamixel servo communication.

## Problem

The stock `amba-pl011` kernel driver routes all UART data through the Linux TTY subsystem:

```
Hardware FIFO -> IRQ -> tty_flip_buffer_push() -> kworker thread -> N_TTY -> userspace
```

This introduces **2-40ms of jitter** due to:

- `tty_flip_buffer_push()` schedules a kworker thread instead of delivering data directly
- The kworker competes with the application thread for CPU time (priority inversion)
- The DynamixelSDK's `rxPacket()` spins in a `usleep(0)` loop calling non-blocking `read()` hundreds of times per packet
- The SDK pads timeouts with 32ms of USB latency (`LATENCY_TIMER = 16ms`, doubled) that is irrelevant for direct UART

At 6.25Mbps, a 23-byte Dynamixel status packet takes only **37us on the wire**, yet the application may not see it for **40ms**.

## Solution

dxl-uart eliminates every layer between the hardware and userspace:

```
Hardware FIFO -> IRQ -> ring buffer -> wake_up_interruptible() -> userspace
```

| Component | Stock Path | dxl-uart Path |
|---|---|---|
| Data delivery | kworker thread (deferred) | wake_up from hardirq (immediate) |
| Buffer | TTY flip buffer + N_TTY | 4KB lock-free SPSC ring buffer |
| Userspace wait | usleep(0) spin loop (~100+ syscalls) | ppoll() (1 syscall, sleeps until IRQ) |
| Timeout padding | +34ms (USB latency) | +0.5ms (IRQ + scheduling) |
| Typical latency | 2-40ms | < 100us |

## Architecture

```
 Userspace                    Kernel (dxl-uart)              Hardware (RP1)
+-----------------+    +---------------------------+    +------------------+
| DynamixelSDK    |    | /dev/dxlN chardev         |    | PL011 UART       |
| PortHandlerDXL  |    |                           |    |                  |
|                 |    |  open / close              |    |  32-byte TX FIFO |
|  ppoll(POLLIN)  |--->|  read  -> ring buffer     |<---|  32-byte RX FIFO |
|  read()         |    |  write -> PIO to TX FIFO  |    |                  |
|  write()        |    |  poll  -> POLLIN/POLLOUT   |    |  RXIS interrupt  |
|  ioctl(BAUD)    |    |  ioctl -> baud/flush/info  |    |  RTIS interrupt  |
+-----------------+    |                           |    +------------------+
                       |  IRQ handler (hardirq):    |
                       |    read FIFO -> ring buf   |
                       |    wake_up_interruptible() |
                       +---------------------------+
```

## Files

```
dxl-uart/
  dxl-uart.c                  Kernel driver (~530 lines)
  dxl-uart.h                  Shared ioctl definitions (kernel + userspace)
  dxl-uart-overlay.dts        Device tree overlay for RPi 5
  Makefile                    Out-of-tree module build

DynamixelSDK/c++/
  include/dynamixel_sdk/port_handler_dxl.h    Port handler header
  src/dynamixel_sdk/port_handler_dxl.cpp      Port handler implementation
```

## Building

### Kernel Module (on Raspberry Pi 5)

```bash
cd dxl-uart
make
```

### Cross-Compilation (from x86 host)

```bash
make KDIR=/path/to/rpi-kernel ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
```

### Device Tree Overlay

```bash
make dtbo
```

### Install Everything

```bash
sudo make install
```

This copies `dxl-uart.ko` to `/lib/modules/.../extra/` and `dxl-uart.dtbo` to `/boot/overlays/`.

## Configuration

### 1. Enable UARTs in config.txt

Edit `/boot/config.txt` (or `/boot/firmware/config.txt`):

```ini
# Enable the hardware UARTs you want to use
dtoverlay=uart2
dtoverlay=uart4

# Convert them to dxl-uart (must come AFTER the uart enable lines)
dtoverlay=dxl-uart
```

### 2. Reboot

```bash
sudo reboot
```

### 3. Verify

After reboot, the dxl-uart devices should appear:

```bash
ls -la /dev/dxl*
# /dev/dxl0  (was /dev/ttyAMA2)
# /dev/dxl1  (was /dev/ttyAMA4)

dmesg | grep dxl
# dxl-uart: driver loaded
# dxl0: PL011 UART, IRQ ..., clock ... Hz
# dxl1: PL011 UART, IRQ ..., clock ... Hz
```

### Port Mapping

| Original Device | dxl-uart Device | UART | GPIO Pins |
|---|---|---|---|
| /dev/ttyAMA2 | /dev/dxl0 | uart2 | GPIO 0 (TX) / 1 (RX) |
| /dev/ttyAMA4 | /dev/dxl1 | uart4 | Check board pinout |

The `dxl0`/`dxl1` index is assigned in probe order. To add or remove UARTs, edit the `fragment@N` blocks in `dxl-uart-overlay.dts`.

### Manual Loading (without reboot)

```bash
# Load the module
sudo insmod dxl-uart.ko

# Apply overlay at runtime (if supported)
sudo dtoverlay dxl-uart
```

## Usage with DynamixelSDK

### Automatic (factory method)

The SDK automatically selects `PortHandlerDXL` when the port name starts with `/dev/dxl`:

```cpp
#include <dynamixel_sdk.h>

// Automatically uses PortHandlerDXL (low-latency path)
auto *port = dynamixel::PortHandler::getPortHandler("/dev/dxl0");
port->openPort();
port->setBaudRate(6250000);

// Use normally with any SDK operation
auto *ph = dynamixel::PacketHandler::getPacketHandler(2.0);

// GroupFastSyncRead for 1kHz control loop (recommended)
dynamixel::GroupFastSyncRead fastReader(port, ph, ADDR_PRESENT_POSITION, 12);
fastReader.addParam(1);
fastReader.addParam(2);
// ...
fastReader.txRxPacket();

// Normal read/write for initialization
uint32_t model;
ph->read4ByteTxRx(port, 1, 0, &model);
```

### Direct Instantiation

```cpp
#include <dynamixel_sdk/port_handler_dxl.h>

auto *port = new dynamixel::PortHandlerDXL("/dev/dxl0");
port->openPort();
port->setBaudRate(6250000);
```

### Compatibility

`PortHandlerDXL` implements the full `PortHandler` interface. All SDK operations work without modification:

- `GroupSyncRead` / `GroupSyncWrite`
- `GroupFastSyncRead` / `GroupFastBulkRead`
- `GroupBulkRead` / `GroupBulkWrite`
- `readTxRx` / `writeTxRx` (single servo)
- `ping` / `reboot` / `factoryReset`

## Kernel Driver Details

### Interrupt Handling

The driver registers a shared IRQ handler that runs in **hardirq context** (not a threaded IRQ, not a tasklet, not a workqueue). When data arrives:

1. **RXIS** (RX FIFO half-full, 16 bytes): fires when the FIFO reaches 16/32 bytes. The ISR drains the entire FIFO into the ring buffer. Prevents overflow during continuous data reception.

2. **RTIS** (Receive Timeout): fires 32 bit-periods (~5us at 6.25Mbps) after the last received byte when the FIFO is non-empty. This is the primary end-of-packet indicator. The ISR drains remaining bytes and wakes the reader.

3. **Error interrupts** (OE/BE/PE/FE): overrun, break, parity, and framing errors are counted in per-port statistics and the FIFO is drained.

After draining the FIFO, the ISR calls `wake_up_interruptible()` directly from hardirq context. On a PREEMPT_RT kernel, the sleeping userspace thread resumes within ~5-15us.

### Ring Buffer

A 4096-byte single-producer single-consumer (SPSC) lock-free ring buffer:

- **Producer** (ISR): writes bytes at `ring_head` with `smp_store_release()`
- **Consumer** (userspace `read()`): reads bytes at `ring_tail` with `smp_load_acquire()`
- No locks needed between producer and consumer (memory ordering via acquire/release barriers)
- The spinlock protects only concurrent ISR access to hardware registers (shared IRQ)

### PIO TX

Transmit uses programmed I/O (PIO) -- bytes are written directly into the 32-byte TX FIFO. For typical Dynamixel packets (10-50 bytes), this completes in under 80us at 6.25Mbps. The `write()` syscall busy-waits on `TXFF` (TX FIFO Full) with `cpu_relax()` between bytes, which is appropriate given the ~1.6us per-byte drain rate.

### Baud Rate Configuration

The driver calculates PL011 IBRD/FBRD divisors from the UART reference clock:

```
BRD = UARTCLK / (16 * baud_rate)
IBRD = integer part
FBRD = fractional part * 64
```

The clock rate is obtained from the device tree's clock framework (`clk_get_rate()`). A `clock-frequency` device tree property can be used as a fallback if the clock framework returns 0.

### Supported ioctls

| ioctl | Description |
|---|---|
| `DXL_SET_BAUDRATE` | Set baud rate (e.g., 6250000) |
| `DXL_GET_BAUDRATE` | Get current baud rate |
| `FIONREAD` | Get number of bytes available in ring buffer |
| `TCFLSH` | Flush RX buffer (TCIFLUSH), wait for TX complete (TCOFLUSH), or both (TCIOFLUSH) |
| `TCGETS2` / `TCSETS2` | Get/set termios2 (baud rate via `c_ospeed` for compatibility with `stty`) |

### File Operations

| Operation | Behavior |
|---|---|
| `open` | Single-open only (returns `-EBUSY` if already open). Resets ring buffer, enables UART interrupts. |
| `close` | Disables interrupts, releases the device. |
| `read` | Blocking: sleeps on `wait_queue` until data arrives. Non-blocking (`O_NONBLOCK`): returns `-EAGAIN` if empty. Returns available data up to requested count. |
| `write` | PIO write to TX FIFO. Busy-waits if FIFO full (brief at high baud rates). 100ms timeout. |
| `poll` | `POLLIN` when ring buffer has data. `POLLOUT` when TX FIFO is not full. |
| `ioctl` | See table above. |

## Port Handler Details

### ppoll()-Based Blocking Read

The key optimization over the stock SDK. Instead of:

```
Stock SDK:
  while (!timeout) {
      n = read(fd, buf, len);   // non-blocking, often returns 0
      if (n > 0) process();
      usleep(0);                // yield CPU, ~100+ iterations
  }
```

The custom port handler does:

```
PortHandlerDXL:
  ppoll(fd, POLLIN, remaining_timeout);   // sleep until IRQ wakes us
  n = read(fd, buf, len);                 // data is ready, returns immediately
```

One `ppoll()` replaces 100+ `usleep(0)` + `read()` iterations. The thread sleeps with zero CPU usage until the driver's IRQ handler calls `wake_up_interruptible()`.

`ppoll()` is used instead of `poll()` because it accepts a `struct timespec` for **sub-millisecond timeout precision**. At 6.25Mbps, typical packet timeouts are < 1ms, and `poll()`'s millisecond granularity would round down to 0.

### Timeout Calculation

```
timeout = (wire_time_per_byte * packet_length) + 0.5ms
```

- No `LATENCY_TIMER` padding (eliminated the stock SDK's +34ms USB padding)
- The +0.5ms accounts for IRQ latency + PREEMPT_RT scheduling overhead
- Uses `CLOCK_MONOTONIC` for drift-free timing

## Performance

At 6.25Mbps, 6 servos, 12 bytes data per servo (read), 4 bytes (write):

### Timing Breakdown (GroupFastSyncRead + GroupSyncWrite)

| Phase | Time |
|---|---|
| SyncWrite TX (44 bytes on wire) | ~70us |
| FastSyncRead TX (26 bytes on wire) | ~42us |
| FastSyncRead RX (144 bytes on wire) | ~230us |
| RTIS interrupt latency | ~5us |
| ISR execution (drain FIFO) | ~5us |
| Userspace wakeup (PREEMPT_RT) | ~10us |
| **Total per 1kHz cycle** | **~370us** |
| **Remaining budget at 1kHz** | **~630us** |

### Comparison

| Metric | Stock SDK + TTY | dxl-uart + PortHandlerDXL |
|---|---|---|
| RX latency | 2-40ms | < 100us |
| Syscalls per cycle | ~300 (spin loop) | ~3 (write + ppoll + read) |
| CPU usage (waiting) | High (busy polling) | Near zero (sleeping) |
| Jitter | Unpredictable | Deterministic |

## Troubleshooting

### Module doesn't load

```bash
# Check kernel log
dmesg | tail -20

# Verify the overlay was applied
dtc -I fs /sys/firmware/devicetree/base | grep dxl
```

### /dev/dxlN doesn't appear

If you see `dxl-uart: driver loaded` in dmesg but no `dxl0: PL011 UART...` and no `/dev/dxl0`, the **device tree overlay was not applied** (or failed to apply). The driver only creates `/dev/dxlN` when it probes a platform device with `compatible = "dxl,dxl-uart"`; that only exists after the overlay is applied.

**1. Confirm overlay is requested and present**

```bash
# On the device (RPi5 often uses /boot/firmware with Mender)
grep -E 'dtoverlay|dtparam' /boot/firmware/config.txt 2>/dev/null || grep -E 'dtoverlay|dtparam' /boot/config.txt 2>/dev/null
# You must have (in this order): dtoverlay=uart2-pi5, dtoverlay=uart4-pi5, dtoverlay=dxl-uart

ls -la /boot/firmware/overlays/dxl-uart.dtbo 2>/dev/null || ls -la /boot/overlays/dxl-uart.dtbo 2>/dev/null
# The file must exist
```

**2. Confirm overlay was applied at boot**

```bash
# If the overlay applied, the running DT will contain "dxl,dxl-uart"
dtc -I fs /sys/firmware/devicetree/base 2>/dev/null | grep -A1 'compatible.*dxl'
# Should show at least one node with "dxl,dxl-uart"
```

If you see no `dxl,dxl-uart` then the overlay did not apply. Common causes:

- **Wrong boot config**: On A/B setups (e.g. Mender), ensure the **active** partition’s config has the lines above.
- **Overlay load order**: `dtoverlay=dxl-uart` must come **after** `dtoverlay=uart2-pi5` and `dtoverlay=uart4-pi5` so that `rp1_uart2` / `rp1_uart4` exist before the overlay targets them.
- **Boot log**: Check for overlay errors: `dmesg | grep -i overlay` or `journalctl -b | grep -i overlay`.

**3. If overlay is applied but still no /dev/dxl***

Probe may be failing (e.g. clock or IRQ). Check:

```bash
dmesg | grep -E 'dxl|dxl_uart'
# Look for "could not determine UART clock rate", "failed to request IRQ", "cdev_add failed", etc.
```

**4. Quick compatible check (RPi5)**

```bash
# List serial nodes and their compatible (path may vary)
find /sys/firmware/devicetree/base -name compatible -exec echo {} \; -exec cat {} \; 2>/dev/null | paste - - | grep -i serial
# Converted UARTs should show "dxl,dxl-uart" (and possibly a fallback).
```

### Clock rate is 0

If the driver reports "could not determine UART clock rate", add a `clock-frequency` property to the overlay (RPi5 use `rp1_uart2` / `rp1_uart4`, not `uart2` / `uart4`):

```dts
fragment@0 {
    target = <&rp1_uart2>;
    __overlay__ {
        compatible = "dxl,dxl-uart";
        clock-frequency = <50000000>;  /* 50 MHz, adjust for your board */
        status = "okay";
    };
};
```

### Permission denied

```bash
# Add udev rule for non-root access
echo 'KERNEL=="dxl[0-9]*", MODE="0666"' | sudo tee /etc/udev/rules.d/99-dxl-uart.rules
sudo udevadm control --reload-rules
sudo udevadm trigger
```

### Uninstalling

```bash
cd dxl-uart
sudo make uninstall

# Remove from config.txt:
#   dtoverlay=dxl-uart
```

## License

- Kernel driver: GPL-2.0+
- Port handler: Apache-2.0 (matching DynamixelSDK)
