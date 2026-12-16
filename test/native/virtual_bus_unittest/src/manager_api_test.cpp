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

#include <ashmem.h>
#include <gtest/gtest.h>
#include <unistd.h>

#include <vector>

#include "hdf_base.h"
#include "usb_errors.h"
#include "usb_service.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class ManagerApiTest : public VirtualBusTest {};

HWTEST_F(ManagerApiTest, Mgmt_DevicePolicy_001, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    std::vector<UsbDeviceIdInfo> whitelist;
    EXPECT_EQ(service_->ManageDevicePolicy(whitelist), UEC_OK);
}

HWTEST_F(ManagerApiTest, Mgmt_InterfaceType_002, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    UsbDeviceTypeInfo info {
        VUSB_MASS_STORAGE_CLASS, VUSB_MASS_STORAGE_SUB_CLASS, VUSB_MASS_STORAGE_PROTOCOL, true, false};
    std::vector<UsbDeviceTypeInfo> types = {info};
    EXPECT_EQ(service_->ManageInterfaceType(types, true), UEC_OK);
}

HWTEST_F(ManagerApiTest, Mgmt_UsbType_003, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    UsbDeviceTypeInfo info {
        VUSB_MASS_STORAGE_CLASS, VUSB_MASS_STORAGE_SUB_CLASS, VUSB_MASS_STORAGE_PROTOCOL, true, false};
    std::vector<UsbDeviceTypeInfo> types = {info};
    EXPECT_EQ(service_->ManageUsbType(types, false), UEC_OK);
}

HWTEST_F(ManagerApiTest, Info_Descriptor_004, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    OHOS::HDI::Usb::V1_0::UsbDev dev {VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR};
    std::vector<uint8_t> descriptor;
    UsbDevice device;
    ASSERT_EQ(service_->GetDeviceInfoDescriptor(dev, descriptor, device), UEC_OK);
    // The API returns the full raw descriptor (device + configurations).
    ASSERT_GE(descriptor.size(), 18u);
    EXPECT_EQ(descriptor[0], VUSB_DEVICE_DESCRIPTOR_LENGTH);
    EXPECT_EQ(descriptor[1], VUSB_HEX_01);
    EXPECT_EQ(device.GetVendorId(), VUSB_HEX_0781);
    EXPECT_EQ(device.GetProductId(), VUSB_HEX_5567);
}

HWTEST_F(ManagerApiTest, Info_DescriptorNoDevice_005, TestSize.Level1)
{
    OHOS::HDI::Usb::V1_0::UsbDev dev {VUSB_VALUE_e9, VUSB_VALUE_e9};
    std::vector<uint8_t> descriptor;
    UsbDevice device;
    EXPECT_NE(service_->GetDeviceInfoDescriptor(dev, descriptor, device), UEC_OK);
}

HWTEST_F(ManagerApiTest, Submit_InvalidFd_006, TestSize.Level1)
{
    UsbTransInfo info {};
    info.endpoint = VUSB_HEX_82;
    info.length = VUSB_VALUE_e64;
    EXPECT_EQ(service_->UsbSubmitTransfer(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, info, nullptr, -1, VUSB_MEM_SIZE),
        UEC_SERVICE_INVALID_VALUE);
}

HWTEST_F(ManagerApiTest, Submit_ZeroMemSize_007, TestSize.Level1)
{
    sptr<Ashmem> ashmem = Ashmem::CreateAshmem("vusb_submit", VUSB_MEM_SIZE);
    ASSERT_NE(ashmem, nullptr);
    UsbTransInfo info {};
    info.endpoint = VUSB_HEX_82;
    int32_t fd = dup(ashmem->GetAshmemFd());
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->UsbSubmitTransfer(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, info, nullptr, fd, 0),
        UEC_SERVICE_INVALID_VALUE);
}

HWTEST_F(ManagerApiTest, Submit_NullCallback_008, TestSize.Level1)
{
    sptr<Ashmem> ashmem = Ashmem::CreateAshmem("vusb_submit2", VUSB_MEM_SIZE);
    ASSERT_NE(ashmem, nullptr);
    UsbTransInfo info {};
    info.endpoint = VUSB_HEX_82;
    int32_t fd = dup(ashmem->GetAshmemFd());
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->UsbSubmitTransfer(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, info, nullptr, fd, VUSB_MEM_SIZE),
        UEC_SERVICE_INVALID_VALUE);
}

HWTEST_F(ManagerApiTest, BulkRead_InvalidFd_009, TestSize.Level1)
{
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    EXPECT_EQ(service_->BulkRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, -1, VUSB_MEM_SIZE),
        UEC_SERVICE_INVALID_VALUE);
}

HWTEST_F(ManagerApiTest, BulkWrite_ZeroMemSize_010, TestSize.Level1)
{
    sptr<Ashmem> ashmem = Ashmem::CreateAshmem("vusb_bulk_write", VUSB_MEM_SIZE);
    ASSERT_NE(ashmem, nullptr);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_OUT);
    int32_t fd = dup(ashmem->GetAshmemFd());
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->BulkWrite(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, fd, 0), UEC_SERVICE_INVALID_VALUE);
}

HWTEST_F(ManagerApiTest, Serial_ReadTooLarge_011, TestSize.Level1)
{
    std::vector<uint8_t> data(VUSB_VALUE_e8, 0);
    uint32_t actualSize = 0;
    const uint32_t tooLarge = VUSB_VALUE_e64 * VUSB_VALUE_e1024 + 1;
    EXPECT_EQ(
        service_->SerialRead(VUSB_VALUE_e2, data, tooLarge, actualSize, VUSB_TIMEOUT_MS), UEC_SERIAL_IO_EXCEPTION);
}

HWTEST_F(ManagerApiTest, Serial_WriteTooLarge_012, TestSize.Level1)
{
    std::vector<uint8_t> data;
    uint32_t actualSize = 0;
    const uint32_t tooLarge = VUSB_VALUE_e200 * VUSB_VALUE_e1024 + 1;
    EXPECT_EQ(
        service_->SerialWrite(VUSB_VALUE_e2, data, tooLarge, actualSize, VUSB_TIMEOUT_MS), UEC_SERIAL_IO_EXCEPTION);
}

HWTEST_F(ManagerApiTest, Status_NoDevice_013, TestSize.Level1)
{
    bool unactivated = false;
    EXPECT_NE(service_->GetInterfaceActiveStatus(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, 0, unactivated), UEC_OK);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
