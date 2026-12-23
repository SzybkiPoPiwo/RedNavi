# RX 7700 XT (1458:2414): Metal compute in one process

Mateusz Bierowiec (@SzybkiPoPiwo). Local experiment on top of `bc166c9`, macOS 26.7.5, `rednavi_accel2=2 rednavi_accel2_nodisplay=1`.

The plug-in is loaded only by `tools/mtl_init_harness`, run as root. It is not installed and the accelerator is not registered. The kernels are SPIR-V, so the AIR translator is not used. Rendering and WindowServer were not tested.

| Test | Result | Detail |
|---|---|---|
| RADV inside a process with Metal loaded | PASS | exit 0 |
| Metal device on the unregistered accelerator | PASS | exit 0 |
| Metal compute through the official API | PASS | exit 0 |

## Output (pointers removed)

### RADV inside a process with Metal loaded

```
rn_vk: device AMD Radeon RX 7700 XT (RADV NAVI32)
rn_vk_selftest: 0 of 256 values wrong
bundle load: 1
rn_vk_selftest found
rn_vk_selftest -> 0
```

### Metal device on the unregistered accelerator

```
bundle load: 1
class: RedNaviMTLDevice
accelerator port 4135 class RedNaviAccel2
initWithAcceleratorPort: -> <ptr>
class RedNaviMTLDevice, conforms to MTLDevice: 1
name: AMD Radeon RX 7700 XT (RADV NAVI32)
```

### Metal compute through the official API

```
bundle load: 1
class: RedNaviMTLDevice
accelerator port 5491 class RedNaviAccel2
initWithAcceleratorPort: -> <ptr>
class RedNaviMTLDevice, conforms to MTLDevice: 1
name: AMD Radeon RX 7700 XT (RADV NAVI32)
queue <ptr>, buffer <ptr> (length 1024), pipeline <ptr>
command buffer status 4, completion handler 1, error none
compute through Metal on RADV: 0 of 256 values wrong (v[255] = 772)
two buffers with offsets through setBuffers:offsets:withRange: status 4: 0 of 512 words wrong (B[256] = 5, B[383] = 259, B[384] = 0xbbbbbbbb)
misaligned offset: status 5 (5 = error), error: a buffer offset is not a multiple of the storage buffer offset alignment, or beyond the buffer
```

## New lines in rednavi-accel2-log

```
[160.887] getStampMemory(size <ptr>)
[160.887] getStampMemory -> descriptor <ptr> (bytes <ptr>)
[160.887] newUserClient(type 5, properties 0) -> 0x0, client <ptr> (IOAccelDevice2)
[160.890] createUserGPUTask: IOAccelTask <ptr>, init(<ptr>, 1, allocators) -> true
[160.890] newUserClient(type 6, properties 0) -> 0x0, client <ptr> (IOAccelSharedUserClient2)
[161.093] getStampMemory(size <ptr>)
[161.093] getStampMemory -> descriptor <ptr> (bytes <ptr>)
[161.093] newUserClient(type 5, properties 0) -> 0x0, client <ptr> (IOAccelDevice2)
[161.096] createUserGPUTask: IOAccelTask <ptr>, init(<ptr>, 1, allocators) -> true
[161.096] newUserClient(type 6, properties 0) -> 0x0, client <ptr> (IOAccelSharedUserClient2)
```
