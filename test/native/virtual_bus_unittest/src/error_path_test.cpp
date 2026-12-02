/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>

#include <atomic>
#include <functional>
#include <thread>
#include <vector>

#include "hdf_base.h"
#include "usb_bulk_trans_data.h"
#include "usb_errors.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class ErrorPathTest : public VirtualBusTest {};

namespace {
void QueryDevices(const sptr<UsbService> &service, std::atomic<int32_t> &failures)
{
    for (int32_t round = 0; round < VUSB_VALUE_e100; ++round) {
        std::vector<UsbDevice> devices;
        if (service->GetDevices(devices) != UEC_OK || devices.size() != 1) {
            failures++;
        }
    }
}
} // namespace

HWTEST_F(ErrorPathTest, Fault_OpenDevice_001, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    bus_->AddFault("OpenDevice", VR_FAIL, 1);
    EXPECT_NE(service_->OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
    // Next call is no longer faulted.
    EXPECT_EQ(service_->OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(ErrorPathTest, Fault_GetRawDescriptor_002, TestSize.Level1)
{
    bus_->AddFault("GetRawDescriptor", VR_FAIL, 1);
    EXPECT_TRUE(AttachDevice(CreateHidKeyboard()));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
    bus_->ClearFaults();
}

HWTEST_F(ErrorPathTest, Fault_BulkRead_003, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->FeedIn(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_82, {VUSB_HEX_01, VUSB_HEX_02});
    bus_->AddFault("BulkTransferRead", VR_FAIL, 1);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    EXPECT_NE(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_SHORT_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_SHORT_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(ErrorPathTest, NoDevice_Operations_004, TestSize.Level1)
{
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
    EXPECT_NE(service_->OpenDevice(VUSB_VALUE_e3, VUSB_VALUE_e4), HDF_SUCCESS);
    EXPECT_NE(service_->Close(VUSB_VALUE_e3, VUSB_VALUE_e4), HDF_SUCCESS);
    EXPECT_NE(service_->ResetDevice(VUSB_VALUE_e3, VUSB_VALUE_e4), HDF_SUCCESS);
    uint8_t speed = 0;
    EXPECT_NE(service_->GetDeviceSpeed(VUSB_VALUE_e3, VUSB_VALUE_e4, speed), HDF_SUCCESS);
    int32_t fd = -1;
    EXPECT_NE(service_->GetFileDescriptor(VUSB_VALUE_e3, VUSB_VALUE_e4, fd), HDF_SUCCESS);
}

HWTEST_F(ErrorPathTest, Malformed_DeviceDescriptor_005, TestSize.Level1)
{
    VirtualDevice device = CreateHidKeyboard();
    device.rawDescriptorOverride = {
        VUSB_HEX_08, VUSB_HEX_01, VUSB_HEX_00, VUSB_HEX_02, VUSB_HEX_00, VUSB_HEX_00, VUSB_HEX_00, VUSB_HEX_40};
    EXPECT_TRUE(AttachDevice(device));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
}

HWTEST_F(ErrorPathTest, Malformed_ConfigDescriptor_006, TestSize.Level1)
{
    VirtualDevice device = CreateHidKeyboard();
    std::vector<uint8_t> raw = BuildDeviceDescriptor(device);
    // Config descriptor with a wrong bLength (8 instead of 9).
    raw.insert(raw.end(),
        {VUSB_HEX_08, VUSB_HEX_02, VUSB_HEX_12, VUSB_HEX_00, VUSB_HEX_01, VUSB_HEX_01, VUSB_HEX_00, VUSB_HEX_80});
    device.rawDescriptorOverride = raw;
    EXPECT_TRUE(AttachDevice(device));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
}

HWTEST_F(ErrorPathTest, Concurrent_GetDevices_007, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    std::atomic<int32_t> failures {0};
    std::vector<std::thread> threads;
    for (int32_t i = 0; i < VUSB_VALUE_e4; ++i) {
        threads.emplace_back(QueryDevices, service_, std::ref(failures));
    }
    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_EQ(failures.load(), 0);
}

HWTEST_F(ErrorPathTest, DetachUnknown_008, TestSize.Level1)
{
    EXPECT_FALSE(bus_->Detach(VUSB_VALUE_e5, VUSB_VALUE_e6));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
}

HWTEST_F(ErrorPathTest, Fault_ResetDevice_009, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->AddFault("ResetDevice", VR_NO_DEVICE, 1);
    EXPECT_NE(service_->ResetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(ErrorPathTest, EmptyDescriptor_010, TestSize.Level1)
{
    VirtualDevice device = CreateHidKeyboard();
    device.rawDescriptorOverride = {};
    EXPECT_TRUE(AttachDevice(device));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_EQ(devices.size(), 1u);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
