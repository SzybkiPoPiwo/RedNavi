# DisplayPort mode changes, sound and brightness on the RX 7700 XT (2026-12-23)

Gigabyte RX 7700 XT (`1002:747E`, `1458:2414`), Ryzen 5 7500F, macOS 26.7.5, OpenCore, one iiyama PL3486WQ on DP-1. The desktop was drawn by the GPU. The files are properties of the driver's nodes read with `ioreg`; no EDID, VBIOS, serial number or firmware is in them.

The runs were made with this work on top of commit `bc166c9`. The branch as it is submitted, on top of `dec3596`, was built and passes the host tests, and has not run on the card.

| File | Mode | What it shows |
|---|---|---|
| `black-before.txt` | 1920x1080@60 | the driver before the change: lanes trained, DPCD 205h = 00, black |
| `3440x1440-120.txt` | 3440x1440@120 | HBR2, 8 bits per colour, first try |
| `3440x1440-240-6bpc.txt` | 3440x1440@240 | HBR3, 6 bits per colour, first try |
| `3440x1440-240-dsc.txt` | 3440x1440@240 | DSC and FEC, 10 bits per colour, about ten minutes after the switch |

## DSC, every try

| Driver | Tries | Video started |
|---|---|---|
| encoder switched to DSC after its FIFOs were reset | 4 | 2 (in the other 2 the driver went on to 6 bits per colour) |
| encoder switched to DSC before (the submitted order) | 5 in a row | 5, each at the first start (`dsc-starts` 1) |

One GPU hang happened the same evening, about ten seconds after an automatic switch to 240 Hz with DSC that followed the login directly: WindowServer waited for the GPU and was restarted by the watchdog until the machine was restarted. A switch by hand about two and a half minutes after the login did not hang. The cause is not known.

## Sound

`sound.txt`: the registers while a test tone played, which was heard in the speakers of the monitor.

## Brightness

`brightness.txt`: the HID device macOS uses, and the values the monitor answered over DDC/CI.
