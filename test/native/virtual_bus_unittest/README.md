# Virtual USB Bus — device-free unit tests for `base/usb/usb_manager`

This directory contains the in-process unit-test suite for the USB manager
system ability. It runs the **real service code** while replacing the five USB
HDI proxies with a scriptable **virtual USB bus**, so the tests pass on a device
or emulator **without any physical USB peripheral**.

```
test/native/virtual_bus_unittest/
├── BUILD.gn                     # usbservice_test + virtual_bus + test_virtual_usb_bus
├── include/vusb_fixture.h       # gtest fixture (device attach/open helpers)
├── src/vusb_fixture.cpp
├── src/enumeration_test.cpp     # 14 cases: descriptors, hotplug, strings, speeds
├── src/enumeration_edge_test.cpp# 10 cases: address bounds, dup VID/PID, malformed
├── src/open_config_test.cpp     # 13 cases: open/close/config/claim/fd/reset
├── src/transfer_test.cpp        # 13 cases: bulk/interrupt/iso/control/stall
├── src/behavior_edge_test.cpp   # 20 cases: claim force, short read, ports, serial,
│                                #   permission denial, fault injection
├── src/port_serial_test.cpp     # 12 cases: ports, role switch, serial IO/attributes
├── src/device_mode_test.cpp     # 10 cases: gadget functions, accessory list, EDM
├── src/service_api_test.cpp     # 14 cases: DFX dump, functions string, permission, serial write
├── src/request_queue_test.cpp   # 6 cases: RequestQueue/Wait/Cancel, active status, config descriptor
├── src/transfer_callback_test.cpp# 7 cases: async submit + IUsbdTransferCallback wrappers
├── src/bulk_callback_test.cpp   # 6 cases: RegBulkCallback/BulkRead/BulkCancel + bulk callback wrappers
├── src/subscriber_test.cpp      # 3 cases: SA subscriber device/port/accessory events
├── src/parcel_test.cpp          # 6 cases: ISO parcel marshalling round trips
├── src/function_switch_test.cpp # 3 cases: function switch window init/dialog/popup
├── src/dump_test.cpp            # 10 cases: DFX dump subcommands (host/device/port/serial)
├── src/manager_api_test.cpp     # 13 cases: manage APIs, descriptor, transfer arg checks
├── src/right_manager_test.cpp   # 7 cases: in-memory right DB, add/has/remove/expiry
├── src/right_extra_test.cpp     # 7 cases: right DB query/delete/cleanup variants
├── src/accessory_flow_test.cpp  # 5 cases: accessory attach/detach, list, rights/open denial
├── src/misc_api_test.cpp        # 6 cases: kernel driver/bulk/management negative branches
├── src/negative_api_test.cpp    # 7 cases: unknown-device reset/close/config/interface/cancel
└── src/error_path_test.cpp      # 10 cases: faults, malformed descriptors, concurrency
```

Companion infrastructure lives in `test/mock/virtual_bus/`:

| File | Purpose |
|------|---------|
| `include/virtual_device.h`, `src/virtual_device.cpp` | device/config/interface/endpoint model, raw-descriptor builder, 7 device templates |
| `include/virtual_device_store.h`, `src/virtual_device_store.cpp` | device registry, attach/detach events, endpoint FIFOs, control-request table, fault rules |
| `include/fake_usb_hdi.h`, `src/fake_usb_hdi.cpp` | fake `IUsbHostInterface` (43 methods), `IUsbDeviceInterface` (9), `IUsbPortInterface` (5), `ISerialInterface` (7) |
| `include/virtual_usb_bus.h`, `src/virtual_usb_bus.cpp` | aggregates the fakes, installs them into `UsbHdiProvider`, dispatches hotplug events |
| `include/usb_connection_notifier.h`, `src/usb_connection_notifier_stub.cpp` | no-op notification stub (keeps the ArkUI/ArkTS stack out of the test build) |
| `include/ability_manager_client.h`, `src/ability_manager_client_stub.cpp` | no-op dialog connector stub |
| `include/napi/native_api.h` | minimal NAPI declarations (the service only needs the shared error enum) |

## How the injection works

Production code obtains every HDI proxy through `services/native/include/usb_hdi_provider.h`.
When a test target is built with `USB_MANAGER_TEST_SUPPORT`, the provider exposes
`SetHostForTest()` / `SetDeviceForTest()` / `SetPortForTest()` / `SetSerialForTest()` /
`SetLegacyForTest()` and `ResetForTest()`. The fixture installs a `VirtualUsbBus`
before calling `UsbService::InitForTest()`, which wires the managers and binds the
subscribers to the fake interfaces. Production `libusbservice.z.so` never sees
this code path: the setters are compiled out and `UsbService::InitForTest` does
not exist.

## Building

```bash
cd <openharmony-root>
./build.sh --product-name rk3568 --build-target test_virtual_usb_bus
# or, with an existing GN/Ninja tree:
prebuilts/build-tools/linux-x86/bin/gn gen out/rk3568
prebuilts/build-tools/linux-x86/bin/ninja -C out/rk3568 -w dupbuild=warn test_virtual_usb_bus
```

The binary is produced at
`out/rk3568/tests/unittest/usb_manager/usb_unittest_test/test_virtual_usb_bus`.

## Running on a device

```bash
hdc file send out/rk3568/tests/unittest/usb_manager/usb_unittest_test/test_virtual_usb_bus /data/local/tmp/
hdc shell "chmod +x /data/local/tmp/test_virtual_usb_bus && /data/local/tmp/test_virtual_usb_bus"
```

The whole suite takes ~3.5 s (188 cases). Tests create the `/dev/bus/usb/<bus>/<dev>`
node for virtual devices so that `UsbHostManager::CheckDevPathIsExist()` does not
spin in its retry loop; this requires root (the device shell is root by default).

Useful filters:

```bash
./test_virtual_usb_bus --gtest_filter=EnumerationTest.*
./test_virtual_usb_bus --gtest_filter=TransferTest.BulkRead_Data_002
./test_virtual_usb_bus --gtest_list_tests
```

## Adding a test

```cpp
HWTEST_F(EnumerationTest, MyCase, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));      // hotplug + enumeration
    ASSERT_TRUE(OpenDevice(1, 2));                       // service-level open
    bus_->FeedIn(1, 2, 0x82, {0x01, 0x02});              // device -> host data
    USBEndpoint endpoint = MakeEndpoint(0, 0x82);
    UsbBulkTransData data;
    ASSERT_EQ(service_->BulkTransferRead(1, 2, endpoint, data, 100), HDF_SUCCESS);
    EXPECT_EQ(data.data_, (std::vector<uint8_t> {0x01, 0x02}));
    EXPECT_EQ(service_->Close(1, 2), HDF_SUCCESS);
}
```

Fault injection:

```cpp
bus_->AddFault("OpenDevice", VR_FAIL, 1);        // fail the next call only
bus_->AddFault("BulkTransferRead", VR_TIMEOUT);  // fail every call
bus_->ClearFaults();
```

## Coverage

The `usb_manager_virtual_bus_coverage` GN arg (default `false`) instruments only this
test domain with LLVM source-based coverage (`-fprofile-instr-generate -fcoverage-mapping`),
so no full-system rebuild is needed:

```bash
echo 'usb_manager_virtual_bus_coverage = true' >> out/rk3568/args.gn
prebuilts/build-tools/linux-x86/bin/gn gen out/rk3568
prebuilts/build-tools/linux-x86/bin/ninja -C out/rk3568 -w dupbuild=warn test_virtual_usb_bus

hdc shell "chmod +x /data/local/tmp/test_virtual_usb_bus && \
  LLVM_PROFILE_FILE=/data/local/tmp/vusb.profraw /data/local/tmp/test_virtual_usb_bus"
hdc file recv /data/local/tmp/vusb.profraw .

LLVM=$(dirname "$(find prebuilts -type f -name llvm-profdata | head -1)")
$LLVM/llvm-profdata merge -sparse vusb.profraw -o /tmp/vusb.profdata
# use the *unstripped* artifact: coverage mapping is removed by strip
$LLVM/llvm-cov report \
  out/rk3568/exe.unstripped/tests/unittest/usb_manager/usb_unittest_test/test_virtual_usb_bus \
  -instr-profile=/tmp/vusb.profdata
```

Current baseline (188 cases, rk3568): 43.9% of `services/` lines and 44.1% of
`services/native/src` + `utils/native/src`. Details and per-file numbers:
`usb_manager_inprocess_coverage_baseline.md` in the workspace root.

## Known limitations

- Accessory attach (`USBAccessory` non-empty list) requires the gadget function
  switch path and is not driven here; only the empty-list contract is asserted.
- Permission database tests are not part of this suite; the fixture runs with
  `SetPermissionBypassForTest(true)` and has dedicated denial-path cases.
- The suite is in-process only. The system-ability and QEMU layers described in
  the coverage plan are not implemented yet.
