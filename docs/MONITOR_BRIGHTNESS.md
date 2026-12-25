# Brightness of the monitor

The brightness slider of macOS (Control Center, System Settings) for a DisplayPort monitor that answers DDC/CI. Run on a Gigabyte RX 7700 XT with an iiyama PL3486WQ on DP-1 and macOS 26.7.5 (2026-12-23, `docs/logs/navi32/rx7700xt-gigabyte/macOS/displayport-modes/brightness.txt`): the slider moves the monitor's own brightness, at 60 Hz and at 240 Hz with DSC. Other monitors and other versions of macOS were not tested.

## How macOS reaches the monitor

macOS does not send DDC/CI itself. It looks for a HID device of the USB monitor class (usage page 80h) with the VESA brightness control (page 82h, usage 10h), the interface of Apple's own displays, and it finds the one that belongs to a display by a container ID. The driver gives it both:

- `RedNaviProbe::monitorStart` appends a DisplayID extension with a container ID data block (29h) to the EDID that the framebuffer passes on. The ID is made of "RNAVI" and the manufacturer and product number of the monitor.
- `RedNaviMonitor` (`kern_monitor.cpp`), an `IOHIDDevice`, has the same ID in `kUSBContainerID`. It answers at once and passes the newest value on in a thread of its own, because a DDC/CI message takes about 60 ms and a moving slider sends many.
- `RedNaviProbe::ddcTransfer` carries the messages as I2C over AUX. The mode lock is held for one try at a time, so page flips do not wait for the monitor.

Both exist before the framebuffer is registered, since it reads the EDID once. A monitor that does not answer the question for its brightness at the start gets neither (`monitor-hid` says why). `rednavi_brightness=0` leaves both out.

macOS applies its own curve: 60% in its interface was 40 at the monitor.

`IOHIDDevice` in macOS 26 has two virtual methods that MacKernelSDK does not declare, in slots the SDK calls reserved (16 and 17). The kext overrides neither, and OpenCore fills them in when it links the kext; this was checked in the injected kernel collection.

## From the command line

`rn_probe_set ddc-get 0x10` asks for a value; the answer is in the property `ddc-10` as maximum << 16 | value. `rn_probe_set ddc-set 0x100032` sets the brightness to 50 (code << 16 | value). Only brightness (10), contrast (12), speaker volume (62) and mute (8D) can be set.
