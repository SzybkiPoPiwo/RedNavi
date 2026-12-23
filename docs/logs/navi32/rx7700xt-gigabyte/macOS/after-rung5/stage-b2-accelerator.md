# RX 7700 XT (1458:2414): private accelerator stage on hardware

Mateusz Bierowiec (@SzybkiPoPiwo). Local experiment on top of `bc166c9`, macOS 26.7.5 (25G450).

| Check | Result | Observed |
|---|---|---|
| boot-args of stage B2 | PASS | rednavi_accel2=2 rednavi_accel2_nodisplay=1 |
| kext builds | PASS | RedNavi F88D640B-7FB8-3598-92A3-0583C8DA3895, RedNaviFB 9FBA4D34-DF48-3EB3-BBCA-10294C00613E, RedNaviAccel2 34323224-29B1-3CCA-94F6-52AA7FD2281D |
| DisplayPort picture | PASS | trial-dp "published", fb-ready Yes |
| graphics queue | PASS | step 0x7, fault_status 0x0 |
| accelerator started | PASS | [10.981] family start -> true |
| accelerator not registered | PASS | RedNaviAccel2, !registered, !matched, active, busy 0, retain 4 |

Metal, the plug-in and WindowServer composition were not tested in this stage.

## rednavi-accel2-log (kernel addresses removed)

```
[10.965] probe on VGA, stage 2
[10.967] configureDevice(VGA)
[10.968] populateAccelConfig(<ptr>)
[10.970] IOAccelConfig +0x0: 00000000 00000000 00000000 00000000 00000000 00000000 00000001 00000000
[10.972] IOAccelConfig +0x20: 00000000 00000000 00000001 00000001 10001000 00004000 00040000 00000200
[10.974] newEventMachine: RedNaviEventMachine size 3376 -> <ptr>
[10.976] event machine init(<ptr>, 1000, 1) asked by the family, called with (1000, 64): family init true, stamp page <ptr>
[10.978] newDisplayMachine: RedNaviDisplayMachine size 376 -> <ptr>
[10.979] createKernelGPUTask: IOAccelTask <ptr>, init(<ptr>, 4, allocators) -> true
[10.981] family start -> true
[10.983] createDisplayPipe(<ptr> AMDRedNaviFB, 0)
[11.060] newDisplayPipe -> <ptr> (family), class IOAccelDisplayPipe
[11.074] newResource: 384 bytes -> <ptr>
[11.147] createDisplayPipe -> <ptr>
[11.149] pipe <ptr> +0x88 holds the accelerator
[11.151] pipe <ptr> +0x90 holds the display machine
[11.153] pipe <ptr> +0x98 holds the framebuffer
[11.156] pipe words +0x70: 0 0 0 <ptr> <ptr> <ptr> <ptr> <ptr>
[11.158] pipe words +0xb0: 0 0 0 0 0 0 <ptr> 0
[11.214] display machine displayModeWillChange
[11.215] display machine displayModeDidChange
[11.223] display machine displayModeWillChange
[11.223] display machine displayModeDidChange
[11.276] display machine displayModeWillChange
[11.277] display machine displayModeDidChange
```
