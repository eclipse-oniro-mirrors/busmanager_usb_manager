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

#include "hdf_base.h"
#include "usb_errors.h"
#include "usb_service.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class NegativeApiTest : public VirtualBusTest {};

HWTEST_F(NegativeApiTest, Neg_ResetUnknownDevice_001, TestSize.Level1)
{
    EXPECT_EQ(service_->ResetDevice(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR), UEC_INTERFACE_NAME_NOT_FOUND);
}

HWTEST_F(NegativeApiTest, Neg_CloseUnknownDevice_002, TestSize.Level1)
{
    EXPECT_EQ(service_->Close(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR), UEC_SERVICE_PERMISSION_DENIED);
}

HWTEST_F(NegativeApiTest, Neg_ActiveConfigUnknownDevice_003, TestSize.Level1)
{
    uint8_t config = 0;
    EXPECT_EQ(service_->GetActiveConfig(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, config),
        UEC_SERVICE_PERMISSION_DENIED);
    EXPECT_EQ(service_->SetActiveConfig(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, 1), UEC_SERVICE_PERMISSION_DENIED);
}

HWTEST_F(NegativeApiTest, Neg_InterfaceUnknownDevice_004, TestSize.Level1)
{
    EXPECT_EQ(service_->ClaimInterface(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, 0, 0),
        UEC_SERVICE_PERMISSION_DENIED);
    EXPECT_EQ(service_->ReleaseInterface(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, 0),
        UEC_SERVICE_PERMISSION_DENIED);
    EXPECT_EQ(service_->SetInterface(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, 0, 0), UEC_SERVICE_PERMISSION_DENIED);
}

HWTEST_F(NegativeApiTest, Neg_ClearHaltUnknownDevice_005, TestSize.Level1)
{
    EXPECT_EQ(service_->ClearHalt(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, 0, VUSB_HEX_82),
        UEC_SERVICE_PERMISSION_DENIED);
}

HWTEST_F(NegativeApiTest, Neg_UnregBulkCallback_006, TestSize.Level1)
{
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    EXPECT_EQ(service_->UnRegBulkCallback(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, endpoint),
        UEC_SERVICE_PERMISSION_DENIED);
}

HWTEST_F(NegativeApiTest, Neg_CancelTransfers_007, TestSize.Level1)
{
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    EXPECT_EQ(service_->UsbCancelTransfer(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, VUSB_HEX_82),
        UEC_SERVICE_PERMISSION_DENIED);
    // Cancel of a request that was never queued is rejected; the exact code
    // depends on whether the device is resolved before the queue lookup.
    int32_t cancelRet = service_->RequestCancel(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, 0, VUSB_HEX_82);
    EXPECT_NE(cancelRet, HDF_SUCCESS);
    EXPECT_EQ(service_->BulkCancel(VUSB_UNKNOWN_BUS_NUM, VUSB_UNKNOWN_DEV_ADDR, endpoint),
        UEC_SERVICE_PERMISSION_DENIED);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
