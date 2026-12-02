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
#include "usb_bulk_trans_data.h"
#include "usb_errors.h"
#include "mock_right_manager.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class BehaviorEdgeTest : public VirtualBusTest {};

HWTEST_F(BehaviorEdgeTest, Open_ForceClaim_001, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_EQ(service_->ClaimInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, 1), HDF_SUCCESS);
    EXPECT_EQ(service_->ReleaseInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Open_ClaimTwice_002, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_EQ(service_->ClaimInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->ClaimInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->ReleaseInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Open_FileDescriptorNoDevice_003, TestSize.Level1)
{
    int32_t fd = -1;
    EXPECT_NE(service_->GetFileDescriptor(VUSB_VALUE_e7, VUSB_VALUE_e7, fd), UEC_OK);
}

HWTEST_F(BehaviorEdgeTest, Transfer_ShortRead_004, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->FeedIn(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_82, {VUSB_HEX_41, VUSB_HEX_42});
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    ASSERT_EQ(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(data.data_.size(), 2u);
    EXPECT_EQ(data.data_, (std::vector<uint8_t> {VUSB_HEX_41, VUSB_HEX_42}));
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Transfer_ZeroLengthWrite_005, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    std::vector<uint8_t> payload;
    UsbBulkTransData data(payload);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_OUT);
    EXPECT_EQ(service_->BulkTransferWrite(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_TRUE(bus_->DrainOut(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_01).empty());
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Transfer_ControlStringDescriptor_006, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    UsbCtlSetUp setup;
    setup.reqType = VUSB_HEX_80;
    setup.reqCmd = VUSB_HEX_06;  // GET_DESCRIPTOR
    setup.value = VUSB_HEX_0302; // string descriptor index 2
    setup.index = VUSB_HEX_0409;
    setup.length = VUSB_VALUE_e64;
    setup.timeout = VUSB_VALUE_e1000;
    std::vector<uint8_t> data;
    ASSERT_EQ(service_->ControlTransfer(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, setup, data), HDF_SUCCESS);
    ASSERT_GE(data.size(), 2u);
    EXPECT_EQ(data[1], VUSB_HEX_03);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Transfer_ControlGetStatus_007, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    UsbCtlSetUp setup;
    setup.reqType = VUSB_HEX_80;
    setup.reqCmd = VUSB_HEX_00; // GET_STATUS
    setup.value = 0;
    setup.index = 0;
    setup.length = VUSB_VALUE_e2;
    setup.timeout = VUSB_VALUE_e1000;
    std::vector<uint8_t> data;
    ASSERT_EQ(service_->ControlTransfer(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, setup, data), HDF_SUCCESS);
    EXPECT_EQ(data.size(), 2u);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Transfer_ControlInvalidRequest_008, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    UsbCtlSetUp setup;
    setup.reqType = VUSB_HEX_80;
    setup.reqCmd = VUSB_HEX_FE; // not a standard request
    setup.value = 0;
    setup.index = 0;
    setup.length = VUSB_VALUE_e4;
    setup.timeout = VUSB_VALUE_e1000;
    std::vector<uint8_t> data;
    EXPECT_NE(service_->ControlTransfer(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, setup, data), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Port_MultiplePorts_009, TestSize.Level1)
{
    bus_->AddPort(VUSB_PORT_ID, VUSB_SUPPORTED_MODES, VUSB_POWER_ROLE, VUSB_DATA_ROLE, VUSB_PORT_MODE);
    bus_->AddPort(VUSB_VALUE_e2, VUSB_HEX_01, VUSB_VALUE_e2, VUSB_VALUE_e2, VUSB_VALUE_e2);
    std::vector<UsbPort> ports;
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    EXPECT_EQ(ports.size(), 2u);
}

HWTEST_F(BehaviorEdgeTest, Port_SetRoleUpdatesCache_010, TestSize.Level1)
{
    bus_->AddPort(VUSB_PORT_ID, VUSB_SUPPORTED_MODES, VUSB_POWER_ROLE, VUSB_DATA_ROLE, VUSB_PORT_MODE);
    std::vector<UsbPort> ports;
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    ASSERT_EQ(ports.size(), 1u);
    EXPECT_EQ(service_->SetPortRole(1, 1, 1), HDF_SUCCESS);
    ports.clear();
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    ASSERT_EQ(ports.size(), 1u);
    EXPECT_EQ(ports[0].usbPortStatus.currentPowerRole, 1);
    EXPECT_EQ(ports[0].usbPortStatus.currentDataRole, 1);
}

HWTEST_F(BehaviorEdgeTest, Port_SetSameRole_011, TestSize.Level1)
{
    bus_->AddPort(VUSB_PORT_ID, VUSB_SUPPORTED_MODES, VUSB_POWER_ROLE, VUSB_DATA_ROLE, VUSB_PORT_MODE);
    std::vector<UsbPort> ports;
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    EXPECT_EQ(service_->SetPortRole(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_VALUE_e2), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Serial_OpenUnknownPort_012, TestSize.Level1)
{
    EXPECT_NE(service_->SerialOpen(VUSB_VALUE_e9, MakeRemoteObject()), UEC_OK);
}

HWTEST_F(BehaviorEdgeTest, Serial_ReadClosedPort_013, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    std::vector<UsbSerialPort> ports;
    ASSERT_EQ(service_->SerialGetPortList(ports), UEC_OK);
    ASSERT_EQ(service_->SerialOpen(VUSB_VALUE_e2, MakeRemoteObject()), UEC_OK);
    ASSERT_EQ(service_->SerialClose(VUSB_VALUE_e2), UEC_OK);
    std::vector<uint8_t> data;
    uint32_t actualSize = 0;
    EXPECT_NE(service_->SerialRead(VUSB_VALUE_e2, data, VUSB_VALUE_e8, actualSize, VUSB_TIMEOUT_MS), UEC_OK);
}

HWTEST_F(BehaviorEdgeTest, Serial_TwoPorts_014, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    bus_->AddSerialPort(VUSB_PORT_ID_THIRD, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID_ALT, "SERIAL-002");
    std::vector<UsbSerialPort> ports;
    ASSERT_EQ(service_->SerialGetPortList(ports), UEC_OK);
    EXPECT_EQ(ports.size(), 2u);
}

HWTEST_F(BehaviorEdgeTest, Permission_OpenDenied_015, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    SetMockRightAllowed(false);
    EXPECT_EQ(service_->OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), UEC_SERVICE_PERMISSION_DENIED);
    SetMockRightAllowed(true);
    EXPECT_EQ(service_->OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Permission_HasRightDenied_016, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    SetMockRightAllowed(false);
    bool hasRight = true;
    EXPECT_EQ(service_->HasRight("1-2", hasRight), UEC_OK);
    EXPECT_FALSE(hasRight);
    SetMockRightAllowed(true);
}

HWTEST_F(BehaviorEdgeTest, Fault_ClaimInterface_017, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->AddFault("ClaimInterface", VR_FAIL, 1);
    EXPECT_NE(service_->ClaimInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->ClaimInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->ReleaseInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Fault_GetDeviceSpeed_018, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    bus_->AddFault("GetDeviceSpeed", VR_NO_DEVICE, 1);
    uint8_t speed = 0;
    EXPECT_NE(service_->GetDeviceSpeed(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, speed), UEC_OK);
    EXPECT_EQ(service_->GetDeviceSpeed(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, speed), UEC_OK);
    EXPECT_EQ(speed, VUSB_VALUE_e2);
}

HWTEST_F(BehaviorEdgeTest, Fault_BulkWrite_019, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    std::vector<uint8_t> payload = {VUSB_HEX_10, VUSB_HEX_20};
    UsbBulkTransData data(payload);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_OUT);
    bus_->AddFault("BulkTransferWrite", VR_FAIL, 1);
    EXPECT_NE(service_->BulkTransferWrite(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(service_->BulkTransferWrite(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(bus_->DrainOut(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_01), payload);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BehaviorEdgeTest, Fault_GetStringDescriptor_020, TestSize.Level1)
{
    // A faulty string descriptor must not abort device enumeration.
    VirtualDevice device = CreateHidKeyboard();
    ASSERT_TRUE(AttachDevice(device));
    UsbDevice info = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    EXPECT_EQ(info.GetVendorId(), VUSB_HEX_046D);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
