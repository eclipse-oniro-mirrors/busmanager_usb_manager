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

#include <unistd.h>

#include <vector>

#include "hdf_base.h"
#include "usb_errors.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class OpenConfigTest : public VirtualBusTest {};

HWTEST_F(OpenConfigTest, Open_Success_001, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    EXPECT_EQ(service_->OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, Open_NotAttached_002, TestSize.Level1)
{
    EXPECT_NE(service_->OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, Close_NotOpened_003, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    // Closing a present but not opened device: the HDI close returns success in
    // the virtual bus, but the service must not crash and must stay consistent.
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_EQ(devices.size(), 1);
}

HWTEST_F(OpenConfigTest, Open_Twice_004, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    EXPECT_EQ(service_->OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
    EXPECT_EQ(service_->OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, SetActiveConfig_Valid_005, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMultiConfig()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_EQ(service_->SetActiveConfig(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_VALUE_e2), HDF_SUCCESS);
    uint8_t configIndex = 0;
    EXPECT_EQ(service_->GetActiveConfig(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, configIndex), HDF_SUCCESS);
    EXPECT_EQ(configIndex, VUSB_VALUE_e2);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, SetActiveConfig_Invalid_006, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMultiConfig()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_NE(service_->SetActiveConfig(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_VALUE_e9), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, GetActiveConfig_NoDevice_007, TestSize.Level1)
{
    uint8_t configIndex = 0;
    EXPECT_NE(service_->GetActiveConfig(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, configIndex), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, ClaimInterface_008, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_EQ(service_->ClaimInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->ReleaseInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, ReleaseInterface_NotClaimed_009, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_NE(service_->ReleaseInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, SetInterface_010, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_EQ(service_->SetInterface(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, 0), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, GetFileDescriptor_011, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    int32_t fd = -1;
    EXPECT_EQ(service_->GetFileDescriptor(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, fd), HDF_SUCCESS);
    EXPECT_GT(fd, 0);
    if (fd > 0) {
        close(fd);
    }
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, ResetDevice_012, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_EQ(service_->ResetDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(OpenConfigTest, ClearHalt_013, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateHidKeyboard()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    EXPECT_EQ(service_->ClearHalt(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, 0, VUSB_HEX_81), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
