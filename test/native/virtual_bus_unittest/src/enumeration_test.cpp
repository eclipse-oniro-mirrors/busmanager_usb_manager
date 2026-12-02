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
class EnumerationTest : public VirtualBusTest {};

HWTEST_F(EnumerationTest, Enumeration_HidKeyboard_001, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    ASSERT_EQ(devices.size(), 1);
    EXPECT_EQ(devices[0].GetVendorId(), VUSB_HEX_046D);
    EXPECT_EQ(devices[0].GetProductId(), VUSB_HEX_C31C);
    EXPECT_EQ(devices[0].GetBusNum(), 1);
    EXPECT_EQ(devices[0].GetDevAddr(), VUSB_VALUE_e2);
    EXPECT_EQ(devices[0].GetProductName(), "Virtual HID Keyboard");
}

HWTEST_F(EnumerationTest, Enumeration_MassStorage_002, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    UsbDevice device = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    EXPECT_EQ(device.GetVendorId(), VUSB_HEX_0781);
    ASSERT_EQ(device.GetConfigs().size(), 1);
    ASSERT_EQ(device.GetConfigs()[0].GetInterfaces().size(), 1);
    EXPECT_EQ(device.GetConfigs()[0].GetInterfaces()[0].GetClass(), VUSB_HEX_08);
    EXPECT_EQ(device.GetConfigs()[0].GetInterfaces()[0].GetEndpoints().size(), VUSB_VALUE_e2);
}

HWTEST_F(EnumerationTest, Enumeration_MultiConfig_003, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMultiConfig()));
    UsbDevice device = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    EXPECT_EQ(device.GetDescConfigCount(), VUSB_VALUE_e2);
    ASSERT_EQ(device.GetConfigs().size(), VUSB_VALUE_e2);
    EXPECT_EQ(device.GetConfigs()[0].GetId(), 1);
    EXPECT_EQ(device.GetConfigs()[1].GetId(), VUSB_VALUE_e2);
}

HWTEST_F(EnumerationTest, Enumeration_Composite_004, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateComposite()));
    UsbDevice device = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    ASSERT_EQ(device.GetConfigs().size(), 1);
    EXPECT_EQ(device.GetConfigs()[0].GetInterfaces().size(), VUSB_VALUE_e3);
    EXPECT_EQ(device.GetClass(), VUSB_HEX_EF);
}

HWTEST_F(EnumerationTest, Enumeration_CdcAcm_005, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateCdcAcm()));
    UsbDevice device = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    ASSERT_EQ(device.GetConfigs().size(), 1);
    ASSERT_EQ(device.GetConfigs()[0].GetInterfaces().size(), VUSB_VALUE_e2);
    EXPECT_EQ(device.GetConfigs()[0].GetInterfaces()[0].GetClass(), VUSB_HEX_02);
    EXPECT_EQ(device.GetConfigs()[0].GetInterfaces()[1].GetClass(), VUSB_HEX_0A);
}

HWTEST_F(EnumerationTest, Enumeration_StringDescriptors_006, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateVendorSpecific()));
    UsbDevice device = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    EXPECT_EQ(device.GetManufacturerName(), "OHOS");
    EXPECT_EQ(device.GetProductName(), "Virtual Vendor Specific");
    EXPECT_EQ(device.GetmSerial(), "SN-VIRTUAL-0001");
    EXPECT_FALSE(device.GetVersion().empty());
}

HWTEST_F(EnumerationTest, Enumeration_Detach_007, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    ASSERT_EQ(devices.size(), 1);
    EXPECT_TRUE(bus_->Detach(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    devices.clear();
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
}

HWTEST_F(EnumerationTest, Enumeration_DuplicateAttach_008, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_EQ(devices.size(), 1);
}

HWTEST_F(EnumerationTest, Enumeration_TwoDevices_009, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR)));
    ASSERT_TRUE(AttachDevice(CreateMassStorage(1, VUSB_VALUE_e3)));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_EQ(devices.size(), VUSB_VALUE_e2);
}

HWTEST_F(EnumerationTest, Enumeration_HubAndHid_010, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR)));
    ASSERT_TRUE(AttachDevice(CreateHub(1, VUSB_VALUE_e4)));
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    bool hidFound = false;
    for (const auto &device : devices) {
        if (device.GetVendorId() == VUSB_HEX_046D) {
            hidFound = true;
        }
    }
    EXPECT_TRUE(hidFound);
    // Hub visibility depends on the caller identity (system app sees hubs).
    EXPECT_LE(devices.size(), 2u);
}

HWTEST_F(EnumerationTest, Enumeration_GetDeviceSpeed_011, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    uint8_t speed = 0;
    EXPECT_EQ(service_->GetDeviceSpeed(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, speed), UEC_OK);
    EXPECT_EQ(speed, VUSB_VALUE_e2);
}

HWTEST_F(EnumerationTest, Enumeration_RawDescriptorSize_012, TestSize.Level1)
{
    VirtualDevice source = CreateMassStorage();
    ASSERT_TRUE(AttachDevice(source));
    std::vector<uint8_t> descriptor;
    EXPECT_EQ(service_->GetRawDescriptor(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, descriptor), UEC_OK);
    EXPECT_EQ(descriptor, BuildRawDescriptor(source));
}

HWTEST_F(EnumerationTest, Enumeration_UnknownDevice_013, TestSize.Level1)
{
    UsbDevice device;
    int32_t ret = service_->GetDeviceInfo(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, device);
    EXPECT_NE(ret, UEC_OK);
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
}

HWTEST_F(EnumerationTest, Enumeration_EndpointFields_014, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    UsbDevice device = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    ASSERT_EQ(device.GetConfigs().size(), 1);
    ASSERT_EQ(device.GetConfigs()[0].GetInterfaces().size(), 1);
    const auto &endpoints = device.GetConfigs()[0].GetInterfaces()[0].GetEndpoints();
    ASSERT_EQ(endpoints.size(), VUSB_VALUE_e2);
    EXPECT_EQ(endpoints[0].GetAddress(), VUSB_HEX_01);
    EXPECT_EQ(endpoints[1].GetAddress(), VUSB_HEX_82);
    EXPECT_EQ(endpoints[0].GetMaxPacketSize(), VUSB_VALUE_e512);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
