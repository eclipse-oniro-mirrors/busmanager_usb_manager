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

#include "usb_errors.h"
#include "usb_function_switch_window.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
class FunctionSwitchTest : public testing::Test {};

HWTEST_F(FunctionSwitchTest, FunctionSwitch_Init_001, TestSize.Level1)
{
    std::shared_ptr<UsbFunctionSwitchWindow> window = UsbFunctionSwitchWindow::GetInstance();
    ASSERT_NE(window, nullptr);
    EXPECT_EQ(window->Init(), UEC_OK);
}

HWTEST_F(FunctionSwitchTest, FunctionSwitch_DialogStatus_002, TestSize.Level1)
{
    std::shared_ptr<UsbFunctionSwitchWindow> window = UsbFunctionSwitchWindow::GetInstance();
    ASSERT_NE(window, nullptr);
    // The test environment resolves the dialog bundle through the stub bundle manager.
    EXPECT_TRUE(window->CheckDialogInstallStatus());
}

HWTEST_F(FunctionSwitchTest, FunctionSwitch_PopUpDismiss_003, TestSize.Level1)
{
    std::shared_ptr<UsbFunctionSwitchWindow> window = UsbFunctionSwitchWindow::GetInstance();
    ASSERT_NE(window, nullptr);
    ASSERT_EQ(window->Init(), UEC_OK);
    // No real AbilityManager connection can be established in the unit-test process.
    EXPECT_FALSE(window->PopUpFunctionSwitchWindow());
    EXPECT_TRUE(window->DismissFunctionSwitchWindow());
}
} // namespace USB
} // namespace OHOS
