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
#include "usb_errors.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class DeviceModeTest : public VirtualBusTest {};

HWTEST_F(DeviceModeTest, Device_GetCurrentFunctions_001, TestSize.Level1)
{
    int32_t functions = 0;
    EXPECT_EQ(service_->GetCurrentFunctions(functions), UEC_OK);
    EXPECT_EQ(functions, VUSB_HEX_04);
}

HWTEST_F(DeviceModeTest, Device_SetCurrentFunctions_002, TestSize.Level1)
{
    ASSERT_EQ(service_->SetCurrentFunctions(VUSB_HEX_08), UEC_OK); // MTP
    int32_t functions = 0;
    ASSERT_EQ(service_->GetCurrentFunctions(functions), UEC_OK);
    EXPECT_EQ(functions, VUSB_HEX_08);
    ASSERT_EQ(service_->SetCurrentFunctions(VUSB_HEX_04), UEC_OK);
}

HWTEST_F(DeviceModeTest, Device_SetCurrentFunctions_Same_003, TestSize.Level1)
{
    int32_t functions = 0;
    ASSERT_EQ(service_->GetCurrentFunctions(functions), UEC_OK);
    EXPECT_EQ(service_->SetCurrentFunctions(functions), UEC_OK);
}

HWTEST_F(DeviceModeTest, Device_FunctionsFromString_004, TestSize.Level1)
{
    int32_t result = 0;
    EXPECT_EQ(service_->UsbFunctionsFromString("hdc", result), UEC_OK);
    EXPECT_EQ(result, VUSB_HEX_04);
    EXPECT_EQ(service_->UsbFunctionsFromString("mtp", result), UEC_OK);
    EXPECT_EQ(result, VUSB_HEX_08);
}

HWTEST_F(DeviceModeTest, Device_FunctionsToString_005, TestSize.Level1)
{
    std::string result;
    EXPECT_EQ(service_->UsbFunctionsToString(VUSB_HEX_04, result), UEC_OK);
    EXPECT_EQ(result, "hdc");
}

HWTEST_F(DeviceModeTest, Device_FunctionsFromString_Invalid_006, TestSize.Level1)
{
    int32_t result = 0;
    EXPECT_EQ(service_->UsbFunctionsFromString("not_exist_function", result), UEC_OK);
    EXPECT_EQ(result, UEC_SERVICE_INVALID_VALUE);
}

HWTEST_F(DeviceModeTest, Device_AccessoryList_007, TestSize.Level1)
{
    std::vector<USBAccessory> accessories;
    EXPECT_EQ(service_->GetAccessoryList(accessories), UEC_OK);
    EXPECT_TRUE(accessories.empty());
    auto deviceManager = service_->usbDeviceManager_;
    ASSERT_NE(deviceManager, nullptr);
    ASSERT_NE(bus_->Device(), nullptr);
    // Accessory attach requires the gadget function switch path, which is not
    // driven in this unit-test environment; here we only assert the list API
    // stays consistent when no accessory is attached.
    bus_->Device()->SetAccessoryInfo({"OHOS", "VirtualAccessory", "1.0", "accessory description", "SN-ACC"});
    EXPECT_EQ(service_->GetAccessoryList(accessories), UEC_OK);
    EXPECT_TRUE(accessories.empty());
}

HWTEST_F(DeviceModeTest, Device_ManageGlobalInterface_008, TestSize.Level1)
{
    EXPECT_EQ(service_->ManageGlobalInterface(false), UEC_OK);
}

HWTEST_F(DeviceModeTest, Device_ManageDevice_009, TestSize.Level1)
{
    EXPECT_EQ(service_->ManageDevice(VUSB_HEX_1234, VUSB_HEX_5678, false), UEC_OK);
}

HWTEST_F(DeviceModeTest, Device_ManageDevicePolicy_010, TestSize.Level1)
{
    std::vector<UsbDeviceIdInfo> trustList;
    UsbDeviceIdInfo info;
    info.vendorId = VUSB_HEX_1234;
    info.productId = VUSB_HEX_5678;
    trustList.push_back(info);
    EXPECT_EQ(service_->ManageDevicePolicy(trustList), UEC_OK);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
