/* SPDX-License-Identifier: GPL-2.0+ WITH Linux-syscall-note */
/*
 * dxl-uart.h - Shared ioctl definitions for dxl-uart driver
 *
 * Used by both the kernel driver and the userspace DynamixelSDK port handler.
 */
#ifndef _DXL_UART_H
#define _DXL_UART_H

#ifdef __KERNEL__
#include <linux/ioctl.h>
#include <linux/types.h>
#else
#include <sys/ioctl.h>
#include <stdint.h>
#endif

#define DXL_IOC_MAGIC    'D'

/* Set UART baud rate (int, e.g. 6250000) */
#define DXL_SET_BAUDRATE _IOW(DXL_IOC_MAGIC, 1, int)

/* Get current UART baud rate (int) */
#define DXL_GET_BAUDRATE _IOR(DXL_IOC_MAGIC, 2, int)

/* Driver statistics (counters since module load, not reset on open/close) */
struct dxl_stats {
	__u32 rx_bytes;
	__u32 tx_bytes;
	__u32 overrun;
	__u32 framing_err;
	__u32 parity_err;
	__u32 break_err;
	__u32 rx_irqs;
	__u32 dma_rx_bytes;  /* bytes received via DMA buffer */
	__u32 pio_rx_bytes;  /* bytes received via PIO FIFO drain */
};

/* Get driver statistics */
#define DXL_GET_STATS    _IOR(DXL_IOC_MAGIC, 3, struct dxl_stats)

#endif /* _DXL_UART_H */
