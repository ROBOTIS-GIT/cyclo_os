#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "../include/gpio.h"

static volatile unsigned *g_pvuiIO_Bank0 = 0;
static volatile unsigned *g_pvuiPads_Bank0 = 0;

int gpio_init(void)
{
	if (g_pvuiIO_Bank0 || g_pvuiPads_Bank0)
		return -1;

	const int fd = open("/dev/mem", O_RDWR | O_SYNC | O_CLOEXEC);
	if (fd < 0) {
		perror("gpio_init: /dev/mem");
		return -1;
	}

	const size_t length = getpagesize();
	const int access_flags = PROT_READ | PROT_WRITE;
	void *io = mmap(NULL, length, access_flags, MAP_SHARED, fd, RP1_IO_BANK0_BASE);
	if (io == MAP_FAILED) {
		perror("gpio_init: IO_BANK0");
		close(fd);
		return -1;
	}

	void *pads = mmap(NULL, length, access_flags, MAP_SHARED, fd, RP1_PADS_BANK0_BASE);
	if (pads == MAP_FAILED) {
		perror("gpio_init: PADS_BANK0");
		munmap(io, length);
		close(fd);
		return -1;
	}
	close(fd);

	g_pvuiIO_Bank0 = io;
	g_pvuiPads_Bank0 = pads;
	g_pvuiPads_Bank0[PADS_VOLTAGE_SELECT] = 0; // 3.3 V
	return 0;
}

void gpio_setMode(int pin, E_GPIO_MODE mode)
{
	uint32_t gpio_ctrl;
	uint32_t gpio_pad;

	if(GPIO_PIN_MAX < pin) return;

	gpio_ctrl = *(g_pvuiIO_Bank0 + GPIOx_CTRL_OFS(pin));
	gpio_pad = *(g_pvuiPads_Bank0 + PADS_GPIOx(pin));
	// printf("GPIO%d_CTRL: 0x%08X\n", pin, gpio_ctrl);
	// printf("GPIO%d_PADS: 0x%08X\n", pin, gpio_pad);
	if(mode < OUTPUT) { // input
		gpio_ctrl &= ~GPIO_CTRL_OEOVER_MSK;
		gpio_ctrl |= (0x02 << 14);
		gpio_pad |= PADS_GPIO_IE_MSK;
		gpio_pad &= ~PADS_GPIO_PUE_PDE_MSK;
		if(INPUT_PU == mode) {
			gpio_pad |= (0x02 << 2);
		}
		else if(INPUT_PD == mode) {
			gpio_pad |= (0x01 << 2);
		}
		gpio_ctrl &= ~GPIO_CTRL_FUNCSEL_MSK;
		gpio_ctrl |= 0x1f;
	}
	else if(OUTPUT == mode) { // output
		gpio_pad &= ~PADS_GPIO_PUE_PDE_MSK;
		gpio_pad &= ~PADS_GPIO_OD_MSK;
		gpio_ctrl |= GPIO_CTRL_OEOVER_MSK;
		gpio_ctrl &= ~GPIO_CTRL_OUTOVER_MSK;
		gpio_ctrl |= (0x02 << 12);
		gpio_ctrl &= ~GPIO_CTRL_FUNCSEL_MSK;
		gpio_ctrl |= 0x1f;
	}
	else { // alternative function
		gpio_pad |= PADS_GPIO_IE_MSK;
		gpio_pad &= ~PADS_GPIO_OD_MSK;
		gpio_ctrl &= ~GPIO_CTRL_OEOVER_MSK;
		gpio_ctrl &= ~GPIO_CTRL_OUTOVER_MSK;
		gpio_ctrl &= ~GPIO_CTRL_FUNCSEL_MSK;
		gpio_ctrl |= mode - 4;
	}
	*(g_pvuiIO_Bank0 + GPIOx_CTRL_OFS(pin)) = gpio_ctrl;
	*(g_pvuiPads_Bank0 + PADS_GPIOx(pin)) = gpio_pad;
	// printf("GPIO%d_CTRL: 0x%08X\n", pin, *(g_pvuiIO_Bank0 + GPIOx_CTRL_OFS(pin)));
	// printf("GPIO%d_PADS: 0x%08X\n", pin, *(g_pvuiPads_Bank0 + PADS_GPIOx(pin)));
}

void gpio_write(int pin, int val)
{
	uint32_t gpio_ctrl = *(g_pvuiIO_Bank0 + GPIOx_CTRL_OFS(pin));
	if(val) {
		gpio_ctrl |= 0x1000;
	}
	else {
		gpio_ctrl &= ~0x1000;
	}
	*(g_pvuiIO_Bank0 + GPIOx_CTRL_OFS(pin)) = gpio_ctrl;
}

int gpio_read(int pin)
{
	uint32_t gpio_status = *(g_pvuiIO_Bank0 + GPIOx_STATUS_OFS(pin));
	return ((gpio_status & GPIO_STATUS_LEVEL_HIGH_MSK) == GPIO_STATUS_LEVEL_HIGH_MSK);
}
