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

#include <string>
#include <vector>

#include "hdf_base.h"
#include "mock_right_manager.h"
#include "usb_accessory.h"
#include "usb_errors.h"
#include "usb_service.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
namespace {
constexpr int32_t FUN_ACCESSORY_BIT = 1 << VUSB_VALUE_e11;
constexpr int32_t ACT_ACCESSORY_UP = VUSB_VALUE_e4;
constexpr int32_t ACT_ACCESSORY_DOWN = VUSB_VALUE_e5;
const std::vector<std::string> ACC_INFO = {"OHOS", "VirtualAccessory", "acc-desc", "1.0", "SN-ACC-0001"};
} // namespace

class AccessoryFlowTest : public VirtualBusTest {
protected:
    void AttachAccessory()
    {
        ASSERT_NE(bus_->Device(), nullptr);
        bus_->Device()->SetAccessoryInfo(ACC_INFO);
        ASSERT_EQ(bus_->Device()->SetCurrentFunctions(FUN_ACCESSORY_BIT), HDF_SUCCESS);
        HDI::Usb::V1_0::USBDeviceInfo info {ACT_ACCESSORY_UP, 0, 0};
        ASSERT_EQ(service_->DeviceEvent(info), UEC_OK);
    }
};

HWTEST_F(AccessoryFlowTest, Accessory_ListAfterStart_001, TestSize.Level1)
{
    AttachAccessory();
    std::vector<USBAccessory> accessories;
    ASSERT_EQ(service_->GetAccessoryList(accessories), UEC_OK);
    ASSERT_EQ(accessories.size(), 1u);
    EXPECT_EQ(accessories[0].GetManufacturer(), "OHOS");
    EXPECT_EQ(accessories[0].GetProduct(), "VirtualAccessory");
    EXPECT_EQ(accessories[0].GetDescription(), "acc-desc");
    EXPECT_EQ(accessories[0].GetVersion(), "1.0");
    // serial number is hashed before being exposed to clients
    EXPECT_FALSE(accessories[0].GetSerialNumber().empty());
    EXPECT_NE(accessories[0].GetSerialNumber(), "SN-ACC-0001");
}

HWTEST_F(AccessoryFlowTest, Accessory_HasRightDenied_002, TestSize.Level1)
{
    AttachAccessory();
    std::vector<USBAccessory> accessories;
    ASSERT_EQ(service_->GetAccessoryList(accessories), UEC_OK);
    ASSERT_EQ(accessories.size(), 1u);
    bool hasRight = true;
    SetMockRightAllowed(false);
    EXPECT_EQ(service_->HasAccessoryRight(accessories[0], hasRight), UEC_OK);
    EXPECT_FALSE(hasRight);
    SetMockRightAllowed(true);
}

HWTEST_F(AccessoryFlowTest, Accessory_OpenDenied_003, TestSize.Level1)
{
    AttachAccessory();
    std::vector<USBAccessory> accessories;
    ASSERT_EQ(service_->GetAccessoryList(accessories), UEC_OK);
    ASSERT_EQ(accessories.size(), 1u);
    int32_t fd = -1;
    SetMockRightAllowed(false);
    EXPECT_EQ(service_->OpenAccessory(accessories[0], fd, service_), UEC_SERVICE_PERMISSION_DENIED);
    SetMockRightAllowed(true);
}

HWTEST_F(AccessoryFlowTest, Accessory_DetachStops_004, TestSize.Level1)
{
    AttachAccessory();
    HDI::Usb::V1_0::USBDeviceInfo info {ACT_ACCESSORY_DOWN, 0, 0};
    ASSERT_EQ(service_->DeviceEvent(info), UEC_OK);
    std::vector<USBAccessory> accessories;
    ASSERT_EQ(service_->GetAccessoryList(accessories), UEC_OK);
    EXPECT_TRUE(accessories.empty());
}

HWTEST_F(AccessoryFlowTest, Accessory_ListEmptyInitially_005, TestSize.Level1)
{
    std::vector<USBAccessory> accessories;
    ASSERT_EQ(service_->GetAccessoryList(accessories), UEC_OK);
    EXPECT_TRUE(accessories.empty());
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
