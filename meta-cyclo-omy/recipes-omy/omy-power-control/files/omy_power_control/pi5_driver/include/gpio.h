#ifndef __GPIO_H__
#define __GPIO_H__

// RPi 5

#ifdef __cplusplus
extern "C" {
#endif

#define RP1_PERI_ADRS_BASE				0x1f00000000

#define GPIO_PIN_MAX					(54)

#define RP1_IO_BANK0_BASE				(RP1_PERI_ADRS_BASE + 0xd0000)
#define RP1_PADS_BANK0_BASE				(RP1_PERI_ADRS_BASE + 0xf0000)

#define GPIOx_STATUS_OFS(x)				((0x008 * x) >> 2)
  #define GPIO_STATUS_LEVEL_HIGH_MSK	(0x01 << 23)
  #define GPIO_STATUS_LEVEL_LOW_MSK		(0x01 << 22)

#define GPIOx_CTRL_OFS(x)				((0x008 * x + 0x004) >> 2)
  #define GPIO_CTRL_OEOVER_MSK			(0x03 << 14)
  #define GPIO_CTRL_OUTOVER_MSK			(0x03 << 12)
  #define GPIO_CTRL_FUNCSEL_MSK			(0x1f << 0)

#define PADS_VOLTAGE_SELECT				(0x00 >> 2)
#define PADS_GPIOx(x)					((0x04 + 0x04 * x) >> 2)
  #define PADS_GPIO_OD_MSK				(0x01 << 7)
  #define PADS_GPIO_IE_MSK				(0x01 << 6)
  #define PADS_GPIO_DRIVE_MSK			(0x03 << 4)
  #define PADS_GPIO_PUE_PDE_MSK			(0x03 << 2) // PUE | PDE
  #define PADS_GPIO_SCHMITT_MSK			(0x01 << 1)
  #define PADS_GPIO_SLEWFAST_MSK		(0x01 << 0)

typedef enum {
	INPUT		= 0,
	INPUT_PU	= 1,
	INPUT_PD	= 2,
	OUTPUT		= 3,
	ALT0		= 4,
	ALT1		= 5,
	ALT2		= 6,
	ALT3		= 7,
	ALT4		= 8,
	ALT5		= 9,
	ALT6		= 10,
	ALT7		= 11,
	ALT8		= 12,
} E_GPIO_MODE;

extern int gpio_init(void);
extern void gpio_setMode(int pin, E_GPIO_MODE mode);
extern void gpio_write(int pin, int val);
extern int gpio_read(int pin);

#ifdef __cplusplus
}
#endif

#endif /* __GPIO_H__ */
