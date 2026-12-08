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
class PortSerialTest : public VirtualBusTest {};

HWTEST_F(PortSerialTest, Ports_Empty_001, TestSize.Level1)
{
    std::vector<UsbPort> ports;
    EXPECT_EQ(service_->GetPorts(ports), UEC_OK);
    EXPECT_TRUE(ports.empty());
}

HWTEST_F(PortSerialTest, Ports_One_002, TestSize.Level1)
{
    bus_->AddPort(VUSB_PORT_ID, VUSB_SUPPORTED_MODES, VUSB_POWER_ROLE, VUSB_DATA_ROLE, VUSB_PORT_MODE);
    std::vector<UsbPort> ports;
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    ASSERT_EQ(ports.size(), 1u);
    EXPECT_EQ(ports[0].id, 1);
}

HWTEST_F(PortSerialTest, Ports_Cached_003, TestSize.Level1)
{
    bus_->AddPort(VUSB_PORT_ID, VUSB_SUPPORTED_MODES, VUSB_POWER_ROLE, VUSB_DATA_ROLE, VUSB_PORT_MODE);
    std::vector<UsbPort> first;
    ASSERT_EQ(service_->GetPorts(first), UEC_OK);
    ASSERT_EQ(first.size(), 1u);
    std::vector<UsbPort> second;
    ASSERT_EQ(service_->GetPorts(second), UEC_OK);
    ASSERT_EQ(second.size(), 1u);
    EXPECT_EQ(second[0].id, first[0].id);
}

HWTEST_F(PortSerialTest, SupportedModes_004, TestSize.Level1)
{
    bus_->AddPort(VUSB_VALUE_e3, VUSB_HEX_07, VUSB_VALUE_e2, VUSB_VALUE_e2, VUSB_VALUE_e2);
    std::vector<UsbPort> ports;
    // GetPorts() triggers UsbPortManager::QueryPort(), which fills portMap_.
    // AddSupportedMode() then derives supportedModeMap_ from portMap_, matching
    // the production order used by UsbPortManager::Init().
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    service_->usbPortManager_->AddSupportedMode();
    int32_t modes = 0;
    EXPECT_EQ(service_->GetSupportedModes(VUSB_VALUE_e3, modes), UEC_OK);
    EXPECT_EQ(modes, VUSB_HEX_07);
}

HWTEST_F(PortSerialTest, SupportedModes_Unknown_005, TestSize.Level1)
{
    int32_t modes = 0;
    EXPECT_NE(service_->GetSupportedModes(VUSB_VALUE_e9, modes), UEC_OK);
}

HWTEST_F(PortSerialTest, SetPortRole_006, TestSize.Level1)
{
    bus_->AddPort(VUSB_PORT_ID, VUSB_SUPPORTED_MODES, VUSB_POWER_ROLE, VUSB_DATA_ROLE, VUSB_PORT_MODE);
    std::vector<UsbPort> ports;
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    EXPECT_EQ(service_->SetPortRole(1, 1, 1), HDF_SUCCESS); // SOURCE + HOST
}

HWTEST_F(PortSerialTest, SetPortRole_InvalidPort_007, TestSize.Level1)
{
    bus_->AddPort(VUSB_PORT_ID, VUSB_SUPPORTED_MODES, VUSB_POWER_ROLE, VUSB_DATA_ROLE, VUSB_PORT_MODE);
    std::vector<UsbPort> ports;
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    EXPECT_NE(service_->SetPortRole(VUSB_VALUE_e9, 1, 1), HDF_SUCCESS);
}

HWTEST_F(PortSerialTest, SerialPortList_Empty_008, TestSize.Level1)
{
    std::vector<UsbSerialPort> ports;
    EXPECT_EQ(service_->SerialGetPortList(ports), UEC_OK);
    EXPECT_TRUE(ports.empty());
}

HWTEST_F(PortSerialTest, SerialPortList_One_009, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    std::vector<UsbSerialPort> ports;
    ASSERT_EQ(service_->SerialGetPortList(ports), UEC_OK);
    ASSERT_EQ(ports.size(), 1u);
}

HWTEST_F(PortSerialTest, SerialOpen_010, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    std::vector<UsbSerialPort> ports;
    ASSERT_EQ(service_->SerialGetPortList(ports), UEC_OK);
    EXPECT_EQ(service_->SerialOpen(VUSB_VALUE_e2, MakeRemoteObject()), UEC_OK);
    EXPECT_EQ(service_->SerialClose(VUSB_VALUE_e2), UEC_OK);
}

HWTEST_F(PortSerialTest, SerialReadWrite_011, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    std::vector<UsbSerialPort> ports;
    ASSERT_EQ(service_->SerialGetPortList(ports), UEC_OK);
    ASSERT_EQ(service_->SerialOpen(VUSB_VALUE_e2, MakeRemoteObject()), UEC_OK);
    bus_->Serial()->FeedIn(VUSB_VALUE_e2, {VUSB_HEX_31, VUSB_HEX_32, VUSB_HEX_33});
    std::vector<uint8_t> data;
    uint32_t actualSize = 0;
    ASSERT_EQ(service_->SerialRead(VUSB_VALUE_e2, data, VUSB_VALUE_e8, actualSize, VUSB_TIMEOUT_MS), UEC_OK);
    EXPECT_EQ(data.size(), 3u);
    std::vector<uint8_t> out = {VUSB_HEX_41, VUSB_HEX_42};
    EXPECT_EQ(service_->SerialWrite(VUSB_VALUE_e2, out, VUSB_VALUE_e2, actualSize, VUSB_TIMEOUT_MS), UEC_OK);
    EXPECT_EQ(bus_->Serial()->DrainOut(VUSB_VALUE_e2), out);
    EXPECT_EQ(service_->SerialClose(VUSB_VALUE_e2), UEC_OK);
}

HWTEST_F(PortSerialTest, SerialAttribute_012, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    std::vector<UsbSerialPort> ports;
    ASSERT_EQ(service_->SerialGetPortList(ports), UEC_OK);
    ASSERT_EQ(service_->SerialOpen(VUSB_VALUE_e2, MakeRemoteObject()), UEC_OK);
    UsbSerialAttr attribute;
    attribute.baudRate_ = VUSB_VALUE_e115200;
    attribute.dataBits_ = 0;
    attribute.parity_ = 0;
    attribute.stopBits_ = 0;
    EXPECT_EQ(service_->SerialSetAttribute(VUSB_VALUE_e2, attribute), UEC_OK);
    UsbSerialAttr readBack;
    EXPECT_EQ(service_->SerialGetAttribute(VUSB_VALUE_e2, readBack), UEC_OK);
    EXPECT_EQ(readBack.baudRate_, 115200u);
    EXPECT_EQ(service_->SerialClose(VUSB_VALUE_e2), UEC_OK);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
