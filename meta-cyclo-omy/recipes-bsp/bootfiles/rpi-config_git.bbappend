do_deploy:append:raspberrypi5() {
    echo "# Enable UART-based console" >> $CONFIG
    echo "dtparam=uart0" >> $CONFIG
    echo "# Enable OM-Y hat UART" >> $CONFIG
    echo "dtoverlay=uart2-pi5" >> $CONFIG
    # echo "dtoverlay=uart3-pi5" >> $CONFIG
    echo "dtoverlay=uart4-pi5" >> $CONFIG

    echo "" >> $CONFIG
    echo "# Configure PWM fan with temperature-dependent speed" >> $CONFIG
    echo "dtoverlay=pwm-fan" >> $CONFIG
    echo "dtparam=fan_temp0=40000,fan_temp0_hyst=40000,fan_temp0_speed=128" >> $CONFIG
    echo "dtparam=fan_temp1=45000,fan_temp0_hyst=45000,fan_temp1_speed=160" >> $CONFIG
    echo "dtparam=fan_temp2=50000,fan_temp0_hyst=50000,fan_temp2_speed=192" >> $CONFIG
    echo "dtparam=fan_temp3=55000,fan_temp3_hyst=55000,fan_temp3_speed=255" >> $CONFIG
    echo "dtoverlay=uart-speed" >> $CONFIG
    echo "" >> $CONFIG
    # echo "# Convert uart2/uart4 to low-latency dxl-uart chardev driver" >> $CONFIG
    # echo "dtoverlay=dxl-uart" >> $CONFIG
}
