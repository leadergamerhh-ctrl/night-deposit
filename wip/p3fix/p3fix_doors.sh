cd /home/user/NickelRain; S=$1
g++ -std=c++20 -O2 -w -I$S/oc Tests/drive_tests.cpp -o $S/dt_old; g++ -std=c++20 -O2 -w -ISource/NickelRain/Core Tests/drive_tests.cpp -o $S/dt_new
(time timeout 400 $S/dt_old) > $S/dt_old.txt 2>&1 & (time timeout 400 $S/dt_new) > $S/dt_new.txt 2>&1 & wait

