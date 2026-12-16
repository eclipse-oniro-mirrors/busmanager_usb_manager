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
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class TransferTest : public VirtualBusTest {};

HWTEST_F(TransferTest, BulkRead_NoData_001, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    EXPECT_NE(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_SHORT_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, BulkRead_Data_002, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    std::vector<uint8_t> payload = {VUSB_HEX_01, VUSB_HEX_02, VUSB_HEX_03, VUSB_HEX_04};
    bus_->FeedIn(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_82, payload);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    ASSERT_EQ(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(data.data_, payload);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, BulkRead_WithLength_003, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->FeedIn(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_82,
        {VUSB_HEX_01, VUSB_HEX_02, VUSB_HEX_03, VUSB_HEX_04, VUSB_HEX_05, VUSB_HEX_06});
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    ASSERT_EQ(service_->BulkTransferReadwithLength(
                  VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, VUSB_VALUE_e3, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(data.data_.size(), 3u);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, BulkWrite_004, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    std::vector<uint8_t> payload = {VUSB_HEX_AA, VUSB_HEX_BB, VUSB_HEX_CC};
    UsbBulkTransData data(payload);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_OUT);
    ASSERT_EQ(service_->BulkTransferWrite(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(bus_->DrainOut(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_01), payload);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, ControlGetDeviceDescriptor_005, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    UsbCtlSetUp setup;
    setup.reqType = VUSB_HEX_80;
    setup.reqCmd = VUSB_HEX_06;  // GET_DESCRIPTOR
    setup.value = VUSB_HEX_0100; // device descriptor
    setup.index = 0;
    setup.length = VUSB_VALUE_e18;
    setup.timeout = VUSB_VALUE_e1000;
    std::vector<uint8_t> data;
    ASSERT_EQ(service_->ControlTransfer(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, setup, data), HDF_SUCCESS);
    ASSERT_EQ(data.size(), 18u);
    EXPECT_EQ(data[0], VUSB_VALUE_e18);
    EXPECT_EQ(data[1], 1);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, ControlGetConfiguration_006, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    UsbCtlSetUp setup;
    setup.reqType = VUSB_HEX_80;
    setup.reqCmd = VUSB_HEX_08; // GET_CONFIGURATION
    setup.value = 0;
    setup.index = 0;
    setup.length = 1;
    setup.timeout = VUSB_VALUE_e1000;
    std::vector<uint8_t> data;
    ASSERT_EQ(service_->ControlTransfer(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, setup, data), HDF_SUCCESS);
    ASSERT_EQ(data.size(), 1u);
    EXPECT_EQ(data[0], 1);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, ControlSetConfiguration_007, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMultiConfig()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    UsbCtlSetUp setup;
    setup.reqType = VUSB_HEX_00;
    setup.reqCmd = VUSB_HEX_09; // SET_CONFIGURATION
    setup.value = VUSB_VALUE_e2;
    setup.index = 0;
    setup.length = 0;
    setup.timeout = VUSB_VALUE_e1000;
    std::vector<uint8_t> data;
    ASSERT_EQ(service_->ControlTransfer(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, setup, data), HDF_SUCCESS);
    uint8_t configIndex = 0;
    EXPECT_EQ(service_->GetActiveConfig(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, configIndex), HDF_SUCCESS);
    EXPECT_EQ(configIndex, VUSB_VALUE_e2);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, Stall_Read_008, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->SetStall(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, true);
    bus_->FeedIn(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_82, {VUSB_HEX_01, VUSB_HEX_02});
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    EXPECT_NE(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_SHORT_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, ClearHalt_Recover_009, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->SetStall(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, true);
    bus_->FeedIn(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_82, {VUSB_HEX_11});
    EXPECT_EQ(service_->ClearHalt(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, VUSB_HEX_82), HDF_SUCCESS);
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    EXPECT_EQ(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, InterruptRead_010, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->FeedIn(
        VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_81, {VUSB_HEX_00, VUSB_HEX_00, VUSB_HEX_04, VUSB_HEX_00});
    USBEndpoint endpoint = MakeEndpoint(0, VUSB_HEX_81, VUSB_HEX_03, VUSB_VALUE_e8);
    UsbBulkTransData data;
    ASSERT_EQ(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(data.data_.size(), 4u);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, IsoRead_011, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->FeedIn(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_82, {VUSB_HEX_21, VUSB_HEX_22});
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    ASSERT_EQ(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_TIMEOUT_MS),
        HDF_SUCCESS);
    EXPECT_EQ(data.data_, (std::vector<uint8_t> {VUSB_HEX_21, VUSB_HEX_22}));
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferTest, Transfer_AfterDetach_012, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_TRUE(bus_->Detach(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    UsbBulkTransData data;
    EXPECT_NE(service_->BulkTransferRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_SHORT_TIMEOUT_MS),
        HDF_SUCCESS);
}

HWTEST_F(TransferTest, BulkWrite_NoDevice_013, TestSize.Level1)
{
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_OUT);
    std::vector<uint8_t> payload = {VUSB_HEX_01};
    UsbBulkTransData data(payload);
    EXPECT_NE(service_->BulkTransferWrite(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, data, VUSB_SHORT_TIMEOUT_MS),
        HDF_SUCCESS);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
