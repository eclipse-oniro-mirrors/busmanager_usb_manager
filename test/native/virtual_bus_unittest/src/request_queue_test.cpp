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
class RequestQueueTest : public VirtualBusTest {};

HWTEST_F(RequestQueueTest, Queue_WaitSuccess_001, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    std::vector<uint8_t> clientData = {VUSB_HEX_11, VUSB_HEX_22};
    std::vector<uint8_t> bufferData = {VUSB_HEX_33, VUSB_HEX_44, VUSB_HEX_55};
    ASSERT_EQ(service_->RequestQueue(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, clientData, bufferData), UEC_OK);

    std::vector<uint8_t> waitedClient;
    std::vector<uint8_t> waitedBuffer;
    ASSERT_EQ(service_->RequestWait(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_TIMEOUT_MS, waitedClient, waitedBuffer),
        UEC_OK);
    EXPECT_EQ(waitedClient, clientData);
    EXPECT_EQ(waitedBuffer, bufferData);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(RequestQueueTest, Queue_WaitEmpty_002, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    std::vector<uint8_t> clientData;
    std::vector<uint8_t> bufferData;
    EXPECT_NE(
        service_->RequestWait(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_VALUE_e10, clientData, bufferData), UEC_OK);
    EXPECT_TRUE(clientData.empty());
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(RequestQueueTest, Queue_Cancel_003, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    ASSERT_EQ(
        service_->RequestQueue(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, {VUSB_HEX_01}, {VUSB_HEX_02}), UEC_OK);
    EXPECT_EQ(service_->RequestCancel(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, VUSB_HEX_82), HDF_SUCCESS);
    std::vector<uint8_t> clientData;
    std::vector<uint8_t> bufferData;
    EXPECT_NE(
        service_->RequestWait(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_VALUE_e10, clientData, bufferData), UEC_OK);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(RequestQueueTest, Queue_InterfaceActiveStatus_004, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    bool unactivated = false;
    EXPECT_EQ(service_->GetInterfaceActiveStatus(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, unactivated), UEC_OK);
    EXPECT_TRUE(unactivated); // interface not claimed yet
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    ASSERT_EQ(service_->ClaimInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->GetInterfaceActiveStatus(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, unactivated), UEC_OK);
    EXPECT_FALSE(unactivated);
    EXPECT_EQ(service_->ReleaseInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(RequestQueueTest, Queue_BulkCancel_005, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    EXPECT_EQ(service_->BulkCancel(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(RequestQueueTest, Queue_ConfigDescriptor_006, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    std::vector<uint8_t> raw;
    ASSERT_EQ(service_->GetRawDescriptor(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, raw), UEC_OK);
    ASSERT_GT(raw.size(), 18u);
    // The API parses a caller supplied raw descriptor: device descriptor first,
    // configuration data starting at sizeof(UsbdDeviceDescriptor) == 18.
    UsbDevice device = GetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR);
    EXPECT_EQ(service_->GetConfigDescriptor(device, raw), UEC_OK);
    ASSERT_FALSE(device.GetConfigs().empty());
    EXPECT_EQ(device.GetConfigs()[0].GetId(), 1);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
