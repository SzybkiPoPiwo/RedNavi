# RX 7700 XT on macOS after rung 5: DisplayPort, accelerator, Metal compute

Tested by Mateusz Bierowiec (@SzybkiPoPiwo), 2026-12-22 and 23. This is a tester's report on local, opt-in experiments. They go further than rung 5 of the ladder and were not agreed beforehand. `write_ok` and the default boot-args are unchanged.

**Machine:** Gigabyte RX 7700 XT (`1002:747E` rev `ff`, subsystem `1458:2414`), Ryzen 5 7500F without an integrated GPU, macOS 26.7.5 (25G450), iiyama PL3486WQ on DisplayPort, 3440x1440 at 60 Hz.

**Base:** RedNavi `bc166c9`, except the RADV dispatch runs, which used rung 4 at `e2759ed`.

## What was done

I ran every hardware test. The code, scripts and texts were written with AI assistants, in two phases (a different assistant in each).

| Phase | Work | Result on the card |
|---|---|---|
| 1 | RADV reports the card by name; Vulkan compute | six `vk_dispatch` runs, 64 to 1048576 results, pass ([vk-dispatch.csv](vk-dispatch.csv)) |
| 1 | Offscreen Vulkan rendering | triangle at four sizes up to 3840x2160, 0 wrong pixels, the diagonal is excluded ([offscreen-triangle.txt](offscreen-triangle.txt)); four different cube frames |
| 1 | DisplayPort trial, `rednavi_trialdp=1` | picture taken over, `AMDRedNaviFB` active, monitor online at 3440x1440, 60 Hz |
| 2 | RedNaviAccel2 next to the trial, stage 2, not registered | 6 of 6 checks pass, 1 boot ([stage-b2-accelerator.md](stage-b2-accelerator.md)) |
| 2 | Metal compute through the plug-in on RADV | 3 of 3 tests pass ([stage-c-metal-compute.md](stage-c-metal-compute.md)) |
| 2 | Three display surfaces, `rednavi_scanout_high=1` | 11 of 11 checks pass, 1 boot; 600 vsync flips at 60.06 fps, no late frame |
| 2 | Existing option `rednavi_fb_exp=63` | display link from 30.00 to 60.33 Hz, 1 boot |
| 2 | Existing option `rednavi_fb_pmreg=2` | framebuffer power state from 0 to 1, 1 boot |

The rows without a link are results read from the test output; their full reports are not in this directory.

## What does not work or was not tested

- **The desktop is still composed in software.** The accelerator has not been registered on this card.
- Metal was tested with SPIR-V kernels only, as root, in a test process. No AIR translation, no Metal rendering, and the plug-in was not installed.
- Code for a registered accelerator was built on the machine but its kexts were never loaded.
- WindowServer is signed with library validation. A test program with the same flag refuses the ad hoc signed plug-in, also with `DisableLibraryValidation` set and after a reboot. WindowServer itself was not tried.
- Not tested: display sleep and wake, hot-plug, mode changes, other monitors, long runs.

## Problems met

| Problem | Cause | Solution |
|---|---|---|
| 208 W at an idle desktop, hotspot 97 C (rung 3) | clock gating is not on by default on the ladder | `rednavi_gfx_cg=1`; 70 W socket power afterwards |
| `rednavi_accel2=3` turned the DisplayPort trial off | the trial refused any `rednavi_accel2`, RedNaviAccel2 refuses 0 | one shared check, `rn_trial_accel_ok()`, allows none or the unregistered stage 2 |
| Display link at 30 Hz on a 60 Hz mode | RedNaviFB reports no vertical blank unless bit 4 of `rednavi_fb_exp` is set, and the boot-arg defaults do not apply to this board | `rednavi_fb_exp=63` |
| Occasional freeze at boot, also read-only (early rungs) | not isolated | none |

## Open observations

- Selector 10 returned `0xe00002c7` twice in each printed `vk_dispatch` run, and the runs still passed. Cause unknown.
- `gfx_activity_pct` reads 100 at idle.
- `fan_rpm` read 0 in the offscreen tests with the memory at 82 C. In later stages the fan was seen turning, up to 977 rpm. Whether 0 is the normal fan stop is not verified.
