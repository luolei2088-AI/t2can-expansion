# Vendored Arduino libraries

These libraries are build-time copies of the versions the firmware is validated
against (see `VALIDATION.md`). `Compile-T2CAN-Variants.ps1` passes this folder to
`arduino-cli compile --libraries`, so a build uses these sources instead of
whatever happens to be installed in the Arduino data directory.

Keeping them here makes the build reproducible on a clean machine: the HID
remote support in `s3xy_ble.h` depends on the BLE changes below, and the stock
core library crashes without them.

## `BLE` — arduino-esp32 3.3.12 BLE library (patched)

Upstream: <https://github.com/espressif/arduino-esp32> (`libraries/BLE`),
Apache-2.0. Only two files differ from the released 3.3.12 sources:

### 1. `src/FreeRTOS.cpp` — `FreeRTOS::Semaphore::Semaphore(String)`

Stock code calls `xSemaphoreGive(m_semaphore)` without checking the result of
`xSemaphoreCreateBinary()`. When that allocation fails the null queue trips
`configASSERT(pxQueue)` inside `xQueueGenericSend` and reboots the board in the
middle of a GATT operation. The patched constructor only gives the semaphore
when creation succeeded.

### 2. `src/BLERemoteCharacteristic.cpp` — `BLERemoteCharacteristic::setNotify()`

Stock code always runs `retrieveDescriptors()` before it can write the CCCD.
Descriptor discovery allocates one `BLERemoteDescriptor` (and one FreeRTOS
semaphore) per attribute via lazy loading, which fails on this firmware once the
HID service has been discovered and the internal heap is down to roughly 25 kB.
The subscribe then aborts.

The patched version keeps the same `m_notifyCallback` registration, but writes
the CCCD with `ble_gattc_write_flat()` directly, probing the two handles that
follow the characteristic value handle (a HID Report characteristic can carry a
`0x2908` Report Reference before the `0x2902` CCCD). The first successful write
wins; no descriptors are discovered. This is called only when
`CONFIG_NIMBLE_ENABLED` is set, which is the case for this board configuration.

Everything else in the library is untouched. Replacing this folder with the
pristine 3.3.12 `BLE` library brings back the mid-pairing reboot.
