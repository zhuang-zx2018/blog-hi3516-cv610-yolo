bspmm 0x1113003c 0x1107
cd /sys/class/pwm/pwmchip3/
echo 1 > export
cd pwm1/
echo 1000000 > period
echo 500000 > duty_cycle
echo normal > polarity
echo 1 > enable
