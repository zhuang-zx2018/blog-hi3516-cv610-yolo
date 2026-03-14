cd /sys/class/gpio
echo 63 > export
cd gpio63
echo out > direction
echo 1 > value
echo 0 > value

