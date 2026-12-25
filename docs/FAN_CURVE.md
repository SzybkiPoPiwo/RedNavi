# Fan curve

The firmware of the card (SMU) runs the fan by itself: with its factory rules, or with a curve of five points that the driver hands over in the overdrive table. The curve then runs
in the firmware, so the fan keeps following the temperature whatever the driver does. Nothing is changed at the start of the machine; without a command the factory rules stay.

```
clang -O2 -Wall tools/rn_fan.c -framework IOKit -framework CoreFoundation -o rn_fan
sudo ./rn_fan read
sudo ./rn_fan "50:25 65:35 75:45 85:60 95:100"
sudo ./rn_fan factory
```

A point is the hotspot temperature in C and the fan speed in percent. `zero=0` at the end keeps the fan from stopping on an idle card, where the firmware allows that.

What the driver checks before it sends anything (`RedNavi/rn_fan.h`, host test `tests/host/fan_test.cpp`):

- the limits come from the card's own power table, and limits that make no sense stop the command;
- temperatures rise, speeds do not fall, and the last point is at least 80 % at 100 C or less;
- the table names only the fan settings. Clocks, voltage and the power limit stay as they are.

The table is read back afterwards. If the card does not show the curve, it gets its factory rules again, and also when the machine is switched off or restarted. The state is the
`fan` property of the `RedNaviProbe` node.

Layouts, offsets and the order of the messages follow Linux 6.17 (`smu13_driver_if_v13_0_0.h`, `smu_v13_0_0_pptable.h`, `smu_v13_0_0_ppt.c`), which are for SMU 13.0.0 and 13.0.10
(Navi 31 and Navi 32). Navi 33 (13.0.7) has other layouts, so the driver refuses the command there.

Status: not run on hardware yet.
