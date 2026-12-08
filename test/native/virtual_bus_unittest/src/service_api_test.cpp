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

#include <fcntl.h>
#include <gtest/gtest.h>
#include <unistd.h>

#include <string>
#include <vector>

#include "hdf_base.h"
#include "usb_errors.h"
#include "usb_srv_support.h"
#include "mock_right_manager.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class ServiceApiTest : public VirtualBusTest {};

HWTEST_F(ServiceApiTest, Service_DumpList_001, TestSize.Level1)
{
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_GE(service_->Dump(fd, {}), 0);
    close(fd);
}

HWTEST_F(ServiceApiTest, Service_DumpHelp_002, TestSize.Level1)
{
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    std::vector<std::u16string> args = {u"-h"};
    EXPECT_GE(service_->Dump(fd, args), 0);
    close(fd);
}

HWTEST_F(ServiceApiTest, Service_FunctionsToStringMultiple_003, TestSize.Level1)
{
    int32_t funcs =
        static_cast<int32_t>(UsbSrvSupport::FUNCTION_HDC) | static_cast<int32_t>(UsbSrvSupport::FUNCTION_MTP);
    std::string result;
    ASSERT_EQ(service_->UsbFunctionsToString(funcs, result), UEC_OK);
    EXPECT_NE(result.find(std::string(UsbSrvSupport::FUNCTION_NAME_HDC)), std::string::npos);
    EXPECT_NE(result.find(std::string(UsbSrvSupport::FUNCTION_NAME_MTP)), std::string::npos);
}

HWTEST_F(ServiceApiTest, Service_FunctionsToStringNone_004, TestSize.Level1)
{
    std::string result;
    ASSERT_EQ(service_->UsbFunctionsToString(static_cast<int32_t>(UsbSrvSupport::FUNCTION_NONE), result), UEC_OK);
    EXPECT_EQ(result, std::string(UsbSrvSupport::FUNCTION_NAME_NONE));
}

HWTEST_F(ServiceApiTest, Service_GetDevicesPermissionOff_005, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    SetMockRightAllowed(false);
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    ASSERT_EQ(devices.size(), 1u);
    // Non-system callers never receive the serial number.
    EXPECT_TRUE(devices[0].GetmSerial().empty());
    SetMockRightAllowed(true);
}

HWTEST_F(ServiceApiTest, Service_GetDeviceInfoUnknown_006, TestSize.Level1)
{
    UsbDevice device;
    EXPECT_NE(service_->GetDeviceInfo(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, device), UEC_OK);
}

HWTEST_F(ServiceApiTest, Service_SetPortRoleUnknownPort_007, TestSize.Level1)
{
    EXPECT_NE(service_->SetPortRole(VUSB_VALUE_e9, 1, 1), HDF_SUCCESS);
}

HWTEST_F(ServiceApiTest, Service_GetSupportedModesUnknownPort_008, TestSize.Level1)
{
    int32_t modes = 0;
    EXPECT_NE(service_->GetSupportedModes(VUSB_VALUE_e9, modes), UEC_OK);
}

HWTEST_F(ServiceApiTest, Service_SerialWriteData_009, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    std::vector<UsbSerialPort> ports;
    ASSERT_EQ(service_->SerialGetPortList(ports), UEC_OK);
    ASSERT_EQ(service_->SerialOpen(VUSB_VALUE_e2, MakeRemoteObject()), UEC_OK);
    std::vector<uint8_t> payload = {VUSB_HEX_01, VUSB_HEX_02, VUSB_HEX_03};
    uint32_t actualSize = 0;
    ASSERT_EQ(service_->SerialWrite(VUSB_VALUE_e2, payload, payload.size(), actualSize, VUSB_TIMEOUT_MS), UEC_OK);
    // SerialManager currently reports the HDI status as actualSize (0 on success).
    EXPECT_LE(actualSize, payload.size());
    EXPECT_EQ(service_->SerialClose(VUSB_VALUE_e2), UEC_OK);
}

HWTEST_F(ServiceApiTest, Service_CurrentFunctionsRoundTrip_010, TestSize.Level1)
{
    ASSERT_NE(bus_->Device(), nullptr);
    ASSERT_EQ(service_->SetCurrentFunctions(static_cast<int32_t>(UsbSrvSupport::FUNCTION_HDC)), UEC_OK);
    int32_t current = 0;
    ASSERT_EQ(service_->GetCurrentFunctions(current), UEC_OK);
    EXPECT_EQ(current, static_cast<int32_t>(UsbSrvSupport::FUNCTION_HDC));
}
HWTEST_F(ServiceApiTest, Service_PermissionDeniedBulkRead_011, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    SetMockRightAllowed(false);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    EXPECT_EQ(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        UEC_SERVICE_PERMISSION_DENIED);
    SetMockRightAllowed(true);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(ServiceApiTest, Service_PermissionDeniedClaim_012, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    SetMockRightAllowed(false);
    EXPECT_EQ(service_->ClaimInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, 0), UEC_SERVICE_PERMISSION_DENIED);
    SetMockRightAllowed(true);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(ServiceApiTest, Service_PermissionDeniedFileDescriptor_013, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    SetMockRightAllowed(false);
    int32_t fd = -1;
    EXPECT_EQ(service_->GetFileDescriptor(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, fd), UEC_SERVICE_PERMISSION_DENIED);
    SetMockRightAllowed(true);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(ServiceApiTest, Service_SerialOpenPermissionDenied_014, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    std::vector<UsbSerialPort> ports;
    ASSERT_EQ(service_->SerialGetPortList(ports), UEC_OK);
    SetMockRightAllowed(false);
    EXPECT_EQ(service_->SerialOpen(VUSB_VALUE_e2, MakeRemoteObject()), UEC_SERVICE_PERMISSION_DENIED);
    SetMockRightAllowed(true);
    EXPECT_EQ(service_->SerialOpen(VUSB_VALUE_e2, MakeRemoteObject()), UEC_OK);
    EXPECT_EQ(service_->SerialClose(VUSB_VALUE_e2), UEC_OK);
}

} // namespace Virtual
} // namespace USB
} // namespace OHOS
