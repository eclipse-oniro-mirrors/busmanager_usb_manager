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

#include <vector>

#include "hdf_base.h"
#include "usb_errors.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class EnumerationEdgeTest : public VirtualBusTest {};

HWTEST_F(EnumerationEdgeTest, Enumeration_AddressZero_001, TestSize.Level1)
{
    VirtualDevice device = CreateHidKeyboard(VUSB_BUS_ZERO, VUSB_DEV_ZERO);
    ASSERT_TRUE(AttachDevice(device));
    UsbDevice info = GetDevice(0, 0);
    EXPECT_EQ(info.GetBusNum(), 0);
    EXPECT_EQ(info.GetDevAddr(), 0);
}

HWTEST_F(EnumerationEdgeTest, Enumeration_AddressMax_002, TestSize.Level1)
{
    VirtualDevice device = CreateHidKeyboard(VUSB_MAX_BUS_NUM, VUSB_MAX_DEV_ADDR);
    ASSERT_TRUE(AttachDevice(device));
    UsbDevice info = GetDevice(VUSB_MAX_BUS_NUM, VUSB_MAX_DEV_ADDR);
    EXPECT_EQ(info.GetBusNum(), VUSB_VALUE_e255);
    EXPECT_EQ(info.GetDevAddr(), VUSB_VALUE_e255);
}

HWTEST_F(EnumerationEdgeTest, Enumeration_SameVidPidTwoSerials_003, TestSize.Level1)
{
    VirtualDevice first = CreateVendorSpecific(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    VirtualDevice second = CreateVendorSpecific(VUSB_TEST_BUS_NUM, VUSB_SECOND_DEV_ADDR);
    second.strings[VUSB_VALUE_e3] = "SN-VIRTUAL-0002";
    ASSERT_TRUE(AttachDevice(first));
    ASSERT_TRUE(AttachDevice(second));
    UsbDevice firstInfo = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    UsbDevice secondInfo = GetDevice(1, VUSB_VALUE_e3);
    EXPECT_EQ(firstInfo.GetVendorId(), secondInfo.GetVendorId());
    EXPECT_EQ(firstInfo.GetProductId(), secondInfo.GetProductId());
    EXPECT_NE(firstInfo.GetmSerial(), secondInfo.GetmSerial());
}

HWTEST_F(EnumerationEdgeTest, Enumeration_ManyDevices_004, TestSize.Level1)
{
    for (uint8_t addr = VUSB_VALUE_e2; addr < VUSB_VALUE_e12; ++addr) {
        ASSERT_TRUE(AttachDevice(CreateHidKeyboard(VUSB_TEST_BUS_NUM, addr)));
    }
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_EQ(devices.size(), 10u);
}

HWTEST_F(EnumerationEdgeTest, Enumeration_NoConfiguration_005, TestSize.Level1)
{
    VirtualDevice device = CreateHidKeyboard();
    device.configs.clear();
    ASSERT_TRUE(AttachDevice(device));
    UsbDevice info = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    EXPECT_EQ(info.GetVendorId(), VUSB_HEX_046D);
    EXPECT_TRUE(info.GetConfigs().empty());
}

HWTEST_F(EnumerationEdgeTest, Enumeration_RawDescriptorNoDevice_006, TestSize.Level1)
{
    std::vector<uint8_t> descriptor;
    EXPECT_NE(service_->GetRawDescriptor(VUSB_VALUE_e4, VUSB_VALUE_e5, descriptor), UEC_OK);
}

HWTEST_F(EnumerationEdgeTest, Enumeration_Reattach_007, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    ASSERT_EQ(devices.size(), 1u);
    EXPECT_TRUE(bus_->Detach(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    devices.clear();
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    devices.clear();
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    ASSERT_EQ(devices.size(), 1u);
    EXPECT_EQ(devices[0].GetVendorId(), VUSB_HEX_0781);
}

HWTEST_F(EnumerationEdgeTest, Enumeration_DescriptorOverrideShort_008, TestSize.Level1)
{
    VirtualDevice device = CreateHidKeyboard();
    device.rawDescriptorOverride = {VUSB_HEX_12, VUSB_HEX_01};
    ASSERT_TRUE(AttachDevice(device));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
}

HWTEST_F(EnumerationEdgeTest, Enumeration_HubFiltered_009, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHub()));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    // A hub is only listed for system applications; never more than one entry.
    EXPECT_LE(devices.size(), 1u);
}

HWTEST_F(EnumerationEdgeTest, Enumeration_UpdateDeviceState_010, TestSize.Level1)
{
    // Device-mode events must not create host devices (2 == ACT_UPDEVICE).
    HDI::Usb::V1_0::USBDeviceInfo info {VUSB_ACT_DEV_UP, 0, 0};
    EXPECT_EQ(service_->DeviceEvent(info), UEC_OK);
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
