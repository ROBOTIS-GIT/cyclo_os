#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <linux/reboot.h>
#include <sys/reboot.h>
#include "pi5_driver/include/gpio.h"

int main(void)
{
    int init = 0;

    printf("OMY Power Control Started\n");

    while(1) {
        if (init == 0) {
            if (gpio_init() == 0) {
                gpio_setMode(2, INPUT);
                gpio_setMode(3, OUTPUT);
                gpio_setMode(17, INPUT_PU);
                gpio_write(3, 0);

                init = 1;
                printf("Initialized\n");
            }
        }
        else {
            if (gpio_read(17) != 1) {
                printf("HAT Board Detected\n");
                if (gpio_read(2) == 1) {
                    printf("Shutdown\n");
                    sync();
                    usleep(100000);
                    system("shutdown -h now");
                }
            }
        }
        usleep(100000);
    }
    return 0;
}
