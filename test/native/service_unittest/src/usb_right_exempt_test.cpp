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

#include <string>

#include <gtest/gtest.h>

#include "parameters.h"
#include "usb_errors.h"
#include "usb_right_exempt_db_helper.h"
#include "usb_right_manager.h"
#include "usb_srv_client.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace {
constexpr int32_t TEST_EXEMPT_USER_ID = 100;
constexpr int32_t TEST_EXEMPT_USER_ID_2 = 101;
constexpr int32_t TEST_EXEMPT_USER_ID_3 = 102;
const char *TEST_EXEMPT_BUNDLE_NAME = "com.example.usbexempttest";
const char *TEST_EXEMPT_DEVICE_NAME = "/dev/bus/usb/001/002";
const char *TEST_EXEMPT_TOKEN_ID = "0";
const char *TEST_EDM_PARAM_NAME = "persist.edm.enterprise_config_enable";

void SetTestEdmEnabled(bool enabled)
{
    std::string value = enabled ? "true" : "false";
    OHOS::system::SetParameter(TEST_EDM_PARAM_NAME, value);
    USB_HILOGI(MODULE_USB_SERVICE, "set edm param to %{public}s", value.c_str());
}

/* delete all exempt records of test users, keep db clean for next case */
void CleanExemptRecords(UsbRightManager &rightManager)
{
    rightManager.DelUsbRightExemptApp(TEST_EXEMPT_USER_ID, "");
    rightManager.DelUsbRightExemptApp(TEST_EXEMPT_USER_ID_2, "");
    rightManager.DelUsbRightExemptApp(TEST_EXEMPT_USER_ID_3, "");
}
} // namespace

class UsbRightExemptTest : public testing::Test {
public:
    static void SetUpTestCase() {}
    static void TearDownTestCase() {}

    void TearDown() override
    {
        UsbRightManager rightManager;
        CleanExemptRecords(rightManager);
        SetTestEdmEnabled(false);
    }
};

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_001
 * @tc.desc: 入参防御：bundleName 为空、userId 为负时拒绝，返回 UEC_SERVICE_INVALID_VALUE，无落库
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_AddUsbRightExemptApp_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_001 start");
    UsbRightManager rightManager;
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, ""), UEC_SERVICE_INVALID_VALUE);
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(-1, TEST_EXEMPT_BUNDLE_NAME), UEC_SERVICE_INVALID_VALUE);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_001 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_002
 * @tc.desc: 正常添加成功，记录可查询到。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_AddUsbRightExemptApp_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_002 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    uint32_t recordCount = 0;
    auto helper = UsbRightExemptDbHelper::GetInstance();
    ASSERT_NE(helper, nullptr);
    EXPECT_EQ(helper->QueryExemptRecord(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME, recordCount), USB_RIGHT_OK);
    EXPECT_EQ(recordCount, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_002 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_003
 * @tc.desc: 重复添加同一 (userId, bundleName) 返回 UEC_SERVICE_INVALID_VALUE，计数不增。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_AddUsbRightExemptApp_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_003 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME),
        UEC_SERVICE_INVALID_VALUE);
    auto helper = UsbRightExemptDbHelper::GetInstance();
    ASSERT_NE(helper, nullptr);
    uint32_t recordCount = 0;
    EXPECT_EQ(helper->QueryExemptRecord(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME, recordCount), USB_RIGHT_OK);
    EXPECT_EQ(recordCount, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_003 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_004
 * @tc.desc: 查重键为 (userId, bundleName) 二元组： 同 userId 不同包、不同 userId 同包均可添加成功。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_AddUsbRightExemptApp_004, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_004 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, "com.example.usbexempttest2"), UEC_OK);
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID_2, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_004 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_005
 * @tc.desc: 名单总数达到 USB_RIGHT_EXEMPT_COUNT_MAX(32) 后第 33 条返回
 *           UEC_SERVICE_EDM_DEVICE_SIZE_EXCEED 且不落库（依赖干净 db，脏库时跳过）。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_AddUsbRightExemptApp_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_005 start");
    auto helper = UsbRightExemptDbHelper::GetInstance();
    ASSERT_NE(helper, nullptr);
    uint32_t totalCount = 0;
    ASSERT_EQ(helper->QueryExemptRecordCount(totalCount), USB_RIGHT_OK);
    if (totalCount != 0) {
        USB_HILOGW(MODULE_USB_SERVICE, "db not clean: total=%{public}u, skip", totalCount);
        return;
    }
    UsbRightManager rightManager;
    for (uint32_t i = 0; i < USB_RIGHT_EXEMPT_COUNT_MAX; i++) {
        std::string bundleName = TEST_EXEMPT_BUNDLE_NAME + std::to_string(i);
        ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, bundleName), UEC_OK);
    }
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME),
        UEC_SERVICE_EDM_DEVICE_SIZE_EXCEED);
    ASSERT_EQ(helper->QueryExemptRecordCount(totalCount), USB_RIGHT_OK);
    EXPECT_EQ(totalCount, USB_RIGHT_EXEMPT_COUNT_MAX);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_005 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_006
 * @tc.desc: 32 上限为跨用户全局计数：用户 100/101 各 10 条， 用户 102 只能再成功添加
 *           12 条（总计 32），第 33 条返回 UEC_SERVICE_EDM_DEVICE_SIZE_EXCEED 且不落库。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_AddUsbRightExemptApp_006, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_006 start");
    auto helper = UsbRightExemptDbHelper::GetInstance();
    ASSERT_NE(helper, nullptr);
    uint32_t totalCount = 0;
    ASSERT_EQ(helper->QueryExemptRecordCount(totalCount), USB_RIGHT_OK);
    if (totalCount != 0) {
        USB_HILOGW(MODULE_USB_SERVICE, "db not clean: total=%{public}u, skip", totalCount);
        return;
    }
    UsbRightManager rightManager;
    for (uint32_t i = 0; i < 10; i++) {
        std::string bundleName = TEST_EXEMPT_BUNDLE_NAME + std::to_string(i);
        ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, bundleName), UEC_OK);
        ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID_2, bundleName), UEC_OK);
    }
    ASSERT_EQ(helper->QueryExemptRecordCount(totalCount), USB_RIGHT_OK);
    ASSERT_EQ(totalCount, 20U);
    for (uint32_t i = 0; i < USB_RIGHT_EXEMPT_COUNT_MAX - 20; i++) {
        std::string bundleName = TEST_EXEMPT_BUNDLE_NAME + std::to_string(i);
        ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID_3, bundleName), UEC_OK);
    }
    ASSERT_EQ(helper->QueryExemptRecordCount(totalCount), USB_RIGHT_OK);
    ASSERT_EQ(totalCount, USB_RIGHT_EXEMPT_COUNT_MAX);
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID_3, TEST_EXEMPT_BUNDLE_NAME),
        UEC_SERVICE_EDM_DEVICE_SIZE_EXCEED);
    ASSERT_EQ(helper->QueryExemptRecordCount(totalCount), USB_RIGHT_OK);
    EXPECT_EQ(totalCount, USB_RIGHT_EXEMPT_COUNT_MAX);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_006 end");
}

/**
 * @tc.name: UsbRightManager_DelUsbRightExemptApp_001
 * @tc.desc: 精确删除已存在记录成功，删除后计数为 0。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_DelUsbRightExemptApp_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_001 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    auto helper = UsbRightExemptDbHelper::GetInstance();
    ASSERT_NE(helper, nullptr);
    uint32_t recordCount = 0;
    EXPECT_EQ(helper->QueryExemptRecord(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME, recordCount), USB_RIGHT_OK);
    EXPECT_EQ(recordCount, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_001 end");
}

/**
 * @tc.name: UsbRightManager_DelUsbRightExemptApp_002
 * @tc.desc: 精确删除不存在的记录返回 UEC_SERVICE_INVALID_VALUE。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_DelUsbRightExemptApp_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_002 start");
    UsbRightManager rightManager;
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME),
        UEC_SERVICE_INVALID_VALUE);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_002 end");
}

/**
 * @tc.name: UsbRightManager_DelUsbRightExemptApp_003
 * @tc.desc: 精确删除已存在记录成功，删除后计数为 0。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_DelUsbRightExemptApp_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_003 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, "com.example.usbexempttest2"), UEC_OK);
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(TEST_EXEMPT_USER_ID, ""), UEC_OK);
    auto helper = UsbRightExemptDbHelper::GetInstance();
    ASSERT_NE(helper, nullptr);
    uint32_t recordCount = 0;
    EXPECT_EQ(helper->QueryExemptRecord(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME, recordCount), USB_RIGHT_OK);
    EXPECT_EQ(recordCount, 0U);
    EXPECT_EQ(helper->QueryExemptRecord(TEST_EXEMPT_USER_ID, "com.example.usbexempttest2", recordCount),
        USB_RIGHT_OK);
    EXPECT_EQ(recordCount, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_003 end");
}

/**
 * @tc.name: UsbRightManager_DelUsbRightExemptApp_004
 * @tc.desc: bundleName 为空且无记录时幂等成功；userId 为负时防御拒绝。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_DelUsbRightExemptApp_004, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_004 start");
    UsbRightManager rightManager;
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(TEST_EXEMPT_USER_ID, ""), UEC_OK);
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(-1, ""), UEC_SERVICE_INVALID_VALUE);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_004 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptApp_001
 * @tc.desc: 名单命中返回 true，未命中（换包名/换 userId）返回 false，空入参 fail-closed 返回 false。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_IsExemptApp_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_001 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_EXEMPT_USER_ID, "com.example.notinlist"));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_EXEMPT_USER_ID_2, TEST_EXEMPT_BUNDLE_NAME));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_EXEMPT_USER_ID, ""));
    EXPECT_FALSE(rightManager.IsExemptApp(-1, TEST_EXEMPT_BUNDLE_NAME));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_001 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptEdmEnabled_001
 * @tc.desc: EDM 参数切换 true/false 时 IsExemptEdmEnabled 返回对应值（依赖 root 环境可写系统参数）。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_IsExemptEdmEnabled_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptEdmEnabled_001 start");
    UsbRightManager rightManager;
    SetTestEdmEnabled(true);
    EXPECT_TRUE(rightManager.IsExemptEdmEnabled());
    SetTestEdmEnabled(false);
    EXPECT_FALSE(rightManager.IsExemptEdmEnabled());
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptEdmEnabled_001 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ExemptBypass_001
 * @tc.desc: EDM 生效且名单命中时 HasRight 旁路生效授：权表无记录仍返回 true。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_HasRight_ExemptBypass_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_001 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    SetTestEdmEnabled(true);
    EXPECT_TRUE(rightManager.HasRight(TEST_EXEMPT_DEVICE_NAME, TEST_EXEMPT_BUNDLE_NAME, TEST_EXEMPT_TOKEN_ID,
        TEST_EXEMPT_USER_ID));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_001 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ExemptBypass_002
 * @tc.desc: EDM 不生效（参数 false）时名单命中也不走旁路，回退常规判定（授权表无记录返回 false）。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_HasRight_ExemptBypass_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_002 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    SetTestEdmEnabled(false);
    EXPECT_FALSE(rightManager.HasRight(TEST_EXEMPT_DEVICE_NAME, TEST_EXEMPT_BUNDLE_NAME, TEST_EXEMPT_TOKEN_ID,
        TEST_EXEMPT_USER_ID));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_002 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ExemptBypass_003
 * @tc.desc: EDM 生效但名单未命中时回退常规判定（授权表无记录返回 false）。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_HasRight_ExemptBypass_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_003 start");
    UsbRightManager rightManager;
    SetTestEdmEnabled(true);
    EXPECT_FALSE(rightManager.HasRight(TEST_EXEMPT_DEVICE_NAME, "com.example.notinlist", TEST_EXEMPT_TOKEN_ID,
        TEST_EXEMPT_USER_ID));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_003 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ExemptBypass_004
 * @tc.desc: 名单删除后旁路即时失效，HasRight 回退常规判定返回 false。
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbRightManager_HasRight_ExemptBypass_004, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_004 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    SetTestEdmEnabled(true);
    EXPECT_TRUE(rightManager.HasRight(TEST_EXEMPT_DEVICE_NAME, TEST_EXEMPT_BUNDLE_NAME, TEST_EXEMPT_TOKEN_ID,
        TEST_EXEMPT_USER_ID));
    ASSERT_EQ(rightManager.DelUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME), UEC_OK);
    EXPECT_FALSE(rightManager.HasRight(TEST_EXEMPT_DEVICE_NAME, TEST_EXEMPT_BUNDLE_NAME, TEST_EXEMPT_TOKEN_ID,
        TEST_EXEMPT_USER_ID));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_004 end");
}

/**
 * @tc.name: UsbSrvClient_AddDelUsbRightExemptApp_001
 * @tc.desc: client 端到端冒烟：经 IPC 调用 add/delete 不崩溃，返回值为合法错误码
 *           （SA 未运行或调用方非法时返回对应错误码，root+EDM 生效时返回 UEC_OK）
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptTest, UsbSrvClient_AddDelUsbRightExemptApp_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbSrvClient_AddDelUsbRightExemptApp_001 start");
    auto &usbSrvClient = UsbSrvClient::GetInstance();
    int32_t ret = usbSrvClient.AddUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME);
    EXPECT_TRUE(ret == UEC_OK || ret == UEC_SERVICE_INVALID_OPERATION || ret == UEC_SERVICE_EXECUTE_POLICY_FAILED||
        ret == UEC_SERVICE_INNER_ERR || ret == UEC_SERVICE_INVALID_VALUE || ret == UEC_INTERFACE_NO_INIT);
    ret = usbSrvClient.DelUsbRightExemptApp(TEST_EXEMPT_USER_ID, TEST_EXEMPT_BUNDLE_NAME);
    EXPECT_TRUE(ret == UEC_OK || ret == UEC_SERVICE_INVALID_OPERATION || ret == UEC_SERVICE_EXECUTE_POLICY_FAILED||
        ret == UEC_SERVICE_INNER_ERR || ret == UEC_SERVICE_INVALID_VALUE || ret == UEC_INTERFACE_NO_INIT);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbSrvClient_AddDelUsbRightExemptApp_001 end");
}
} // namespace USB
} // namespace OHOS
