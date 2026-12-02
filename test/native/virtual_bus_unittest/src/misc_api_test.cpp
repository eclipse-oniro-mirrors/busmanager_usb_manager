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
class MiscApiTest : public VirtualBusTest {};

HWTEST_F(MiscApiTest, Misc_KernelDriverUnknownDevice_001, TestSize.Level1)
{
    EXPECT_EQ(service_->UsbAttachKernelDriver(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, 0),
        UEC_SERVICE_PERMISSION_DENIED);
    EXPECT_EQ(service_->UsbDetachKernelDriver(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, 0),
        UEC_SERVICE_PERMISSION_DENIED);
}

HWTEST_F(MiscApiTest, Misc_BulkReadUnknownDevice_002, TestSize.Level1)
{
    sptr<Ashmem> ashmem = Ashmem::CreateAshmem("misc_read", VUSB_MEM_SIZE);
    ASSERT_NE(ashmem, nullptr);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    int32_t fd = dup(ashmem->GetAshmemFd());
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->BulkRead(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, endpoint, fd, VUSB_MEM_SIZE),
        UEC_SERVICE_PERMISSION_DENIED);
}

HWTEST_F(MiscApiTest, Misc_BulkWriteUnknownDevice_003, TestSize.Level1)
{
    sptr<Ashmem> ashmem = Ashmem::CreateAshmem("misc_write", VUSB_MEM_SIZE);
    ASSERT_NE(ashmem, nullptr);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_OUT);
    int32_t fd = dup(ashmem->GetAshmemFd());
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->BulkWrite(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, endpoint, fd, VUSB_MEM_SIZE),
        UEC_SERVICE_PERMISSION_DENIED);
}

HWTEST_F(MiscApiTest, Misc_BulkCancelUnknownDevice_004, TestSize.Level1)
{
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    EXPECT_EQ(service_->BulkCancel(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, endpoint),
        UEC_SERVICE_PERMISSION_DENIED);
}

HWTEST_F(MiscApiTest, Misc_ManageEmptyLists_005, TestSize.Level1)
{
    std::vector<UsbDeviceTypeInfo> types;
    EXPECT_EQ(service_->ManageUsbType(types, true), UEC_OK);
    EXPECT_EQ(service_->ManageInterfaceType(types, true), UEC_OK);
    std::vector<UsbDeviceIdInfo> ids;
    EXPECT_EQ(service_->ManageDevicePolicy(ids), UEC_OK);
}

HWTEST_F(MiscApiTest, Misc_GetPortsEmpty_006, TestSize.Level1)
{
    std::vector<UsbPort> ports;
    EXPECT_EQ(service_->GetPorts(ports), UEC_OK);
    EXPECT_TRUE(ports.empty());
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
