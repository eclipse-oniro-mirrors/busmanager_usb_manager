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

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "parameters.h"
#include "usb_errors.h"
#include "usb_right_exempt_db_helper.h"
#include "usb_right_manager.h"
#include "hilog_wrapper.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace ServiceTest {

/* dedicated user id pool for this suite, isolated from other test suites */
constexpr int32_t TEST_UID_1 = 2001;
constexpr int32_t TEST_UID_2 = 2002;
constexpr int32_t TEST_UID_3 = 2003;
constexpr int32_t TEST_UID_4 = 2004;
constexpr int32_t TEST_UID_5 = 2005;
constexpr int32_t TEST_UID_6 = 2006;
constexpr int32_t TEST_UID_INVALID = -1;
constexpr int32_t TEST_UID_CONSOLE = 0;
constexpr int32_t TEST_UID_MAX = 0x7FFFFFFF;

const char *TEST_BUNDLE_A = "com.test.exemptdb.a";
const char *TEST_BUNDLE_B = "com.test.exemptdb.b";
const char *TEST_BUNDLE_C = "com.test.exemptdb.c";
const char *TEST_BUNDLE_EMPTY = "";
const char *TEST_DEVICE_NAME = "/dev/bus/usb/001/002";
const char *TEST_TOKEN_ID = "0";
const char *TEST_EDM_PARAM_NAME = "persist.edm.enterprise_config_enable";
const char *TEST_BUNDLE_PREFIX = "com.test.exemptdb.limit.";

void SetTestEdmEnabled(bool enabled)
{
    std::string value = enabled ? "true" : "false";
    OHOS::system::SetParameter(TEST_EDM_PARAM_NAME, value);
    USB_HILOGI(MODULE_USB_SERVICE, "set edm param to %{public}s", value.c_str());
}

/* remove all exempt records owned by this suite, keep db clean for next case */
void CleanTestUsers(UsbRightExemptDbHelper &helper)
{
    std::vector<int32_t> testUids = {
        TEST_UID_1, TEST_UID_2, TEST_UID_3, TEST_UID_4, TEST_UID_5, TEST_UID_6
    };
    for (auto uid : testUids) {
        uint32_t changedRows = 0;
        (void)helper.DeleteUidExemptRecord(uid, changedRows);
    }
}

class UsbRightExemptDbHelperTest : public testing::Test {
public:
    static void SetUpTestCase() {}
    static void TearDownTestCase() {}

    void SetUp() override
    {
        helper_ = UsbRightExemptDbHelper::GetInstance();
        ASSERT_NE(helper_, nullptr);
        CleanTestUsers(*helper_);
        uint32_t count = 0;
        ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
        baselineCount_ = count;
    }

    void TearDown() override
    {
        if (helper_ != nullptr) {
            CleanTestUsers(*helper_);
        }
        SetTestEdmEnabled(false);
    }

    std::shared_ptr<UsbRightExemptDbHelper> helper_;
    uint32_t baselineCount_ = 0;
};

/**
 * @tc.name: UsbRightExemptDbHelper_GetInstance_NotNull_001
 * @tc.desc: GetInstance 返回非空实例
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_GetInstance_NotNull_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_GetInstance_NotNull_001 start");
    auto instance = UsbRightExemptDbHelper::GetInstance();
    ASSERT_NE(instance, nullptr);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_GetInstance_NotNull_001 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_GetInstance_SameInstance_002
 * @tc.desc: 单例模式：多次 GetInstance 返回同一实例
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_GetInstance_SameInstance_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_GetInstance_SameInstance_002 start");
    auto instance1 = UsbRightExemptDbHelper::GetInstance();
    auto instance2 = UsbRightExemptDbHelper::GetInstance();
    ASSERT_EQ(instance1, instance2);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_GetInstance_SameInstance_002 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_GetInstance_Concurrent_003
 * @tc.desc: 多线程并发 GetInstance 均返回同一实例
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_GetInstance_Concurrent_003, TestSize.Level2)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_GetInstance_Concurrent_003 start");
    constexpr int32_t threadCount = 8;
    std::vector<std::shared_ptr<UsbRightExemptDbHelper>> instances(threadCount, nullptr);
    std::vector<std::thread> threads;
    for (int32_t i = 0; i < threadCount; ++i) {
        threads.emplace_back([&instances, i]() {
            instances[i] = UsbRightExemptDbHelper::GetInstance();
        });
    }
    for (auto &thread : threads) {
        thread.join();
    }
    for (int32_t i = 1; i < threadCount; ++i) {
        EXPECT_EQ(instances[i], instances[0]);
    }
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_GetInstance_Concurrent_003 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_AfterClean_001
 * @tc.desc: 清理本套件测试用户后，全表计数等于基线
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecordCount_AfterClean_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterClean_001 start");
    uint32_t count = 0;
    int32_t ret = helper_->QueryExemptRecordCount(count);
    ASSERT_EQ(ret, USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterClean_001 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_AfterSingleAdd_002
 * @tc.desc: 新增 1 条记录后全表计数 +1
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecordCount_AfterSingleAdd_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterSingleAdd_002 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_ + 1);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterSingleAdd_002 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_AfterMultipleAdd_003
 * @tc.desc: 同用户新增 3 个包后全表计数 +3
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecordCount_AfterMultipleAdd_003,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterMultipleAdd_003 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_B), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_C), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_ + 3);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterMultipleAdd_003 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDuplicateAdd_004
 * @tc.desc: helper 层不查重，同一 (uid, bundle) 插入两次计数 +2
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDuplicateAdd_004,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDuplicateAdd_004 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_ + 2);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDuplicateAdd_004 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDelete_005
 * @tc.desc: 新增 2 条删除 1 条后全表计数 +1
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDelete_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDelete_005 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_B), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_ + 1);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDelete_005 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDeleteAllTestUsers_006
 * @tc.desc: 删除全部测试用户后全表计数恢复基线
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDeleteAllTestUsers_006,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDeleteAllTestUsers_006 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_B), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_3, TEST_BUNDLE_C), USB_RIGHT_OK);
    CleanTestUsers(*helper_);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterDeleteAllTestUsers_006 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_StableRepeatedQuery_007
 * @tc.desc: 只读查询不改变计数，重复查询结果稳定
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecordCount_StableRepeatedQuery_007,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_StableRepeatedQuery_007 start");
    uint32_t count1 = 0;
    uint32_t count2 = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count1), USB_RIGHT_OK);
    ASSERT_EQ(helper_->QueryExemptRecordCount(count2), USB_RIGHT_OK);
    EXPECT_EQ(count1, baselineCount_);
    EXPECT_EQ(count2, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_StableRepeatedQuery_007 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_AfterAddAcrossUsers_008
 * @tc.desc: 跨用户各新增 2 条后全表计数 +4
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecordCount_AfterAddAcrossUsers_008,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterAddAcrossUsers_008 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_B), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_B), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_ + 4);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_AfterAddAcrossUsers_008 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_Empty_001
 * @tc.desc: 无记录时按 (uid, bundle) 查询计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_Empty_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_Empty_001 start");
    uint32_t count = 0;
    int32_t ret = helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count);
    ASSERT_EQ(ret, USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_Empty_001 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_AfterAdd_002
 * @tc.desc: 新增记录后按 (uid, bundle) 精确查询计数为 1
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_AfterAdd_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_AfterAdd_002 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_AfterAdd_002 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_NotMatchBundle_003
 * @tc.desc: 已加 A 包，查询 B 包计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_NotMatchBundle_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_NotMatchBundle_003 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_B, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_NotMatchBundle_003 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_NotMatchUid_004
 * @tc.desc: uid1 加记录后，用 uid2 查询同一包计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_NotMatchUid_004, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_NotMatchUid_004 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_2, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_NotMatchUid_004 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_AfterDuplicateAdd_005
 * @tc.desc: helper 层重复插入同一 (uid, bundle) 后查询计数为 2
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_AfterDuplicateAdd_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_AfterDuplicateAdd_005 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 2U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_AfterDuplicateAdd_005 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_AfterDelete_006
 * @tc.desc: 删除后按 (uid, bundle) 查询计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_AfterDelete_006, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_AfterDelete_006 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_AfterDelete_006 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_InvalidUid_007
 * @tc.desc: 非法 uid(-1) 查询计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_InvalidUid_007, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_InvalidUid_007 start");
    uint32_t count = 0;
    int32_t ret = helper_->QueryExemptRecord(TEST_UID_INVALID, TEST_BUNDLE_A, count);
    ASSERT_EQ(ret, USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_InvalidUid_007 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_EmptyBundle_008
 * @tc.desc: 按空 bundle 查询（无空包记录）计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_EmptyBundle_008, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_EmptyBundle_008 start");
    uint32_t count = 0;
    int32_t ret = helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_EMPTY, count);
    ASSERT_EQ(ret, USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_EmptyBundle_008 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_LongBundle_009
 * @tc.desc: 超长 bundle 名可精确匹配查询
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_LongBundle_009, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_LongBundle_009 start");
    std::string longBundle(512, 'x');
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, longBundle), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, longBundle, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_LongBundle_009 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_MaxUid_010
 * @tc.desc: 最大 uid 可正常入库并被精确查询
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_MaxUid_010, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_MaxUid_010 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_MAX, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_MAX, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteUidExemptRecord(TEST_UID_MAX, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_MaxUid_010 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_SameBundleDifferentUid_011
 * @tc.desc: 同一包名分属两用户，各自查询计数均为 1，互不干扰
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_SameBundleDifferentUid_011,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_SameBundleDifferentUid_011 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count1 = 0;
    uint32_t count2 = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count1), USB_RIGHT_OK);
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_2, TEST_BUNDLE_A, count2), USB_RIGHT_OK);
    EXPECT_EQ(count1, 1U);
    EXPECT_EQ(count2, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_SameBundleDifferentUid_011 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_Valid_001
 * @tc.desc: 合法入参新增成功，记录可查询
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_Valid_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_Valid_001 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_Valid_001 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_MultipleBundlesSameUid_002
 * @tc.desc: 同一用户添加多个包均成功
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_MultipleBundlesSameUid_002,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_MultipleBundlesSameUid_002 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_B), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_C), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_B, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_C, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_MultipleBundlesSameUid_002 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_SameBundleDifferentUid_003
 * @tc.desc: 同一包名添加到不同用户均成功
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_SameBundleDifferentUid_003,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_SameBundleDifferentUid_003 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_2, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_SameBundleDifferentUid_003 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_DuplicateRawInsert_004
 * @tc.desc: helper 层重复插入不查重，记录数 +2
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_DuplicateRawInsert_004, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_DuplicateRawInsert_004 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 2U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_DuplicateRawInsert_004 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_EmptyBundle_005
 * @tc.desc: helper 层允许空 bundle 插入（去重由上层 manager 负责）
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_EmptyBundle_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_EmptyBundle_005 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_EMPTY), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_EMPTY, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_EmptyBundle_005 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_NegativeUid_006
 * @tc.desc: helper 层不校验 uid，负 uid 也可插入（上层 manager 校验）
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_NegativeUid_006, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_NegativeUid_006 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_INVALID, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_INVALID, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteUidExemptRecord(TEST_UID_INVALID, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_NegativeUid_006 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_LongBundle_007
 * @tc.desc: 超长 bundle 名可正常入库
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_LongBundle_007, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_LongBundle_007 start");
    std::string longBundle(512, 'x');
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, longBundle), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, longBundle, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_LongBundle_007 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_UnicodeBundle_008
 * @tc.desc: 中文等 unicode bundle 名可正常入库与查询
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_UnicodeBundle_008, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_UnicodeBundle_008 start");
    std::string unicodeBundle = "com.测试.豁免应用";
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, unicodeBundle), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, unicodeBundle, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_UnicodeBundle_008 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_ThenDelete_009
 * @tc.desc: 新增-删除-再新增的完整生命周期
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_ThenDelete_009, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_ThenDelete_009 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_ThenDelete_009 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteExemptRecord_Existing_001
 * @tc.desc: 删除已存在记录成功，changedRows=1，计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteExemptRecord_Existing_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_Existing_001 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_Existing_001 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteExemptRecord_NotExists_002
 * @tc.desc: 删除不存在的记录返回成功且 changedRows=0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteExemptRecord_NotExists_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_NotExists_002 start");
    uint32_t changedRows = 0;
    int32_t ret = helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows);
    ASSERT_EQ(ret, USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_NotExists_002 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteExemptRecord_MultipleMatches_003
 * @tc.desc: 重复插入的记录一次删除全部匹配行，changedRows=2
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteExemptRecord_MultipleMatches_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_MultipleMatches_003 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 2U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_MultipleMatches_003 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteExemptRecord_OnlyMatchingRemoved_004
 * @tc.desc: 删除 A 包不影响 B 包记录
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteExemptRecord_OnlyMatchingRemoved_004,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_OnlyMatchingRemoved_004 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_B), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_B, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_OnlyMatchingRemoved_004 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteExemptRecord_OnlyMatchingUid_005
 * @tc.desc: 删除 uid1 的记录不影响 uid2 同包记录
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteExemptRecord_OnlyMatchingUid_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_OnlyMatchingUid_005 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_2, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_OnlyMatchingUid_005 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteExemptRecord_EmptyBundle_006
 * @tc.desc: 删除空 bundle 的记录（存在空包记录时）成功
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteExemptRecord_EmptyBundle_006, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_EmptyBundle_006 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_EMPTY), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_EMPTY, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_EMPTY, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_EmptyBundle_006 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteExemptRecord_InvalidUid_007
 * @tc.desc: 负 uid 删除返回成功且 changedRows=0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteExemptRecord_InvalidUid_007, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_InvalidUid_007 start");
    uint32_t changedRows = 0;
    int32_t ret = helper_->DeleteExemptRecord(TEST_UID_INVALID, TEST_BUNDLE_A, changedRows);
    ASSERT_EQ(ret, USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_InvalidUid_007 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteUidExemptRecord_Existing_001
 * @tc.desc: 按 uid 删除全部记录，changedRows=3
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteUidExemptRecord_Existing_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_Existing_001 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_B), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_C), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteUidExemptRecord(TEST_UID_1, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 3U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_Existing_001 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteUidExemptRecord_NotExists_002
 * @tc.desc: 删除无记录 uid 返回成功且 changedRows=0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteUidExemptRecord_NotExists_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_NotExists_002 start");
    uint32_t changedRows = 0;
    int32_t ret = helper_->DeleteUidExemptRecord(TEST_UID_4, changedRows);
    ASSERT_EQ(ret, USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_NotExists_002 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteUidExemptRecord_OnlyThisUid_003
 * @tc.desc: 删除 uid1 不影响 uid2 记录
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteUidExemptRecord_OnlyThisUid_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_OnlyThisUid_003 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_B), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteUidExemptRecord(TEST_UID_1, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_2, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_2, TEST_BUNDLE_B, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_OnlyThisUid_003 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteUidExemptRecord_TwiceIdempotent_004
 * @tc.desc: 重复按 uid 删除幂等，第二次 changedRows=0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteUidExemptRecord_TwiceIdempotent_004,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_TwiceIdempotent_004 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteUidExemptRecord(TEST_UID_1, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    ASSERT_EQ(helper_->DeleteUidExemptRecord(TEST_UID_1, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_TwiceIdempotent_004 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteUidExemptRecord_InvalidUid_005
 * @tc.desc: 负 uid 删除返回成功且 changedRows=0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteUidExemptRecord_InvalidUid_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_InvalidUid_005 start");
    uint32_t changedRows = 0;
    int32_t ret = helper_->DeleteUidExemptRecord(TEST_UID_INVALID, changedRows);
    ASSERT_EQ(ret, USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_InvalidUid_005 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteUidExemptRecord_AllTestUsers_006
 * @tc.desc: 清理全部测试用户后计数恢复基线
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteUidExemptRecord_AllTestUsers_006, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_AllTestUsers_006 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_3, TEST_BUNDLE_A), USB_RIGHT_OK);
    CleanTestUsers(*helper_);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_AllTestUsers_006 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_InvalidEmptyBundle_001
 * @tc.desc: manager 层校验：空 bundle 拒绝，返回 UEC_SERVICE_INVALID_VALUE
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_AddUsbRightExemptApp_InvalidEmptyBundle_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_InvalidEmptyBundle_001 start");
    UsbRightManager rightManager;
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_EMPTY), UEC_SERVICE_INVALID_VALUE);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_InvalidEmptyBundle_001 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_InvalidNegativeUid_002
 * @tc.desc: manager 层校验：负 uid 拒绝，返回 UEC_SERVICE_INVALID_VALUE
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_AddUsbRightExemptApp_InvalidNegativeUid_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_InvalidNegativeUid_002 start");
    UsbRightManager rightManager;
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_INVALID, TEST_BUNDLE_A), UEC_SERVICE_INVALID_VALUE);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_InvalidNegativeUid_002 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_ValidAdd_003
 * @tc.desc: manager 正常添加成功，IsExemptApp 命中
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_AddUsbRightExemptApp_ValidAdd_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_ValidAdd_003 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_A));
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_ValidAdd_003 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_DuplicateRejected_004
 * @tc.desc: manager 层去重：重复添加返回 UEC_SERVICE_INVALID_VALUE，计数不增
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_AddUsbRightExemptApp_DuplicateRejected_004, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_DuplicateRejected_004 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_SERVICE_INVALID_VALUE);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_DuplicateRejected_004 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_SameBundleDifferentUid_005
 * @tc.desc: 同包不同用户均可添加成功
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_AddUsbRightExemptApp_SameBundleDifferentUid_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_SameBundleDifferentUid_005 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_2, TEST_BUNDLE_A), UEC_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_2, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_SameBundleDifferentUid_005 end");
}

/**
 * @tc.name: UsbRightManager_DelUsbRightExemptApp_Valid_001
 * @tc.desc: manager 精确删除成功，IsExemptApp 变为 false
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_DelUsbRightExemptApp_Valid_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_Valid_001 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_A));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_Valid_001 end");
}

/**
 * @tc.name: UsbRightManager_DelUsbRightExemptApp_NotExists_002
 * @tc.desc: manager 删除不存在记录返回 UEC_SERVICE_INVALID_VALUE
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_DelUsbRightExemptApp_NotExists_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_NotExists_002 start");
    UsbRightManager rightManager;
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_SERVICE_INVALID_VALUE);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_NotExists_002 end");
}

/**
 * @tc.name: UsbRightManager_DelUsbRightExemptApp_EmptyBundleDeleteAll_003
 * @tc.desc: bundle 为空时删除该用户全部豁免记录，幂等成功
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_DelUsbRightExemptApp_EmptyBundleDeleteAll_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_EmptyBundleDeleteAll_003 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_B), UEC_OK);
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_EMPTY), UEC_OK);
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_A));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_B));
    /* 无记录时再次删除仍幂等成功 */
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_EMPTY), UEC_OK);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_EmptyBundleDeleteAll_003 end");
}

/**
 * @tc.name: UsbRightManager_DelUsbRightExemptApp_InvalidNegativeUid_004
 * @tc.desc: manager 负 uid 删除拒绝
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_DelUsbRightExemptApp_InvalidNegativeUid_004, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_InvalidNegativeUid_004 start");
    UsbRightManager rightManager;
    EXPECT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_INVALID, TEST_BUNDLE_EMPTY), UEC_SERVICE_INVALID_VALUE);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_InvalidNegativeUid_004 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptApp_Hit_001
 * @tc.desc: 名单命中返回 true
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_IsExemptApp_Hit_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_Hit_001 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_A));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_Hit_001 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptApp_Miss_002
 * @tc.desc: 未命中（换包/换用户）返回 false
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_IsExemptApp_Miss_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_Miss_002 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_B));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_2, TEST_BUNDLE_A));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_Miss_002 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptApp_InvalidInput_003
 * @tc.desc: 空包名/负 uid fail-closed 返回 false
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_IsExemptApp_InvalidInput_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_InvalidInput_003 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_EMPTY));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_INVALID, TEST_BUNDLE_A));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_InvalidInput_003 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptEdmEnabled_True_001
 * @tc.desc: EDM 参数为 true 时返回 true
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_IsExemptEdmEnabled_True_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptEdmEnabled_True_001 start");
    UsbRightManager rightManager;
    SetTestEdmEnabled(true);
    EXPECT_TRUE(rightManager.IsExemptEdmEnabled());
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptEdmEnabled_True_001 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptEdmEnabled_False_002
 * @tc.desc: EDM 参数为 false 时返回 false
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_IsExemptEdmEnabled_False_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptEdmEnabled_False_002 start");
    UsbRightManager rightManager;
    SetTestEdmEnabled(false);
    EXPECT_FALSE(rightManager.IsExemptEdmEnabled());
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptEdmEnabled_False_002 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ExemptBypassOn_001
 * @tc.desc: EDM 生效且名单命中时 HasRight 旁路返回 true
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_HasRight_ExemptBypassOn_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypassOn_001 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    SetTestEdmEnabled(true);
    EXPECT_TRUE(rightManager.HasRight(TEST_DEVICE_NAME, TEST_BUNDLE_A, TEST_TOKEN_ID, TEST_UID_1));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypassOn_001 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ExemptBypassOff_002
 * @tc.desc: EDM 未生效时名单命中也不旁路，回退常规判定
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_HasRight_ExemptBypassOff_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypassOff_002 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    SetTestEdmEnabled(false);
    EXPECT_FALSE(rightManager.HasRight(TEST_DEVICE_NAME, TEST_BUNDLE_A, TEST_TOKEN_ID, TEST_UID_1));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypassOff_002 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ExemptBypassAppRemoved_003
 * @tc.desc: 名单删除后旁路失效，HasRight 回退常规判定
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_HasRight_ExemptBypassAppRemoved_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypassAppRemoved_003 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    SetTestEdmEnabled(true);
    EXPECT_TRUE(rightManager.HasRight(TEST_DEVICE_NAME, TEST_BUNDLE_A, TEST_TOKEN_ID, TEST_UID_1));
    ASSERT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_FALSE(rightManager.HasRight(TEST_DEVICE_NAME, TEST_BUNDLE_A, TEST_TOKEN_ID, TEST_UID_1));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypassAppRemoved_003 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ConsoleUserBypass_004
 * @tc.desc: console 用户 (uid=0) HasRight 恒为 true
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_HasRight_ConsoleUserBypass_004, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ConsoleUserBypass_004 start");
    UsbRightManager rightManager;
    EXPECT_TRUE(rightManager.HasRight(TEST_DEVICE_NAME, TEST_BUNDLE_A, TEST_TOKEN_ID, TEST_UID_CONSOLE));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ConsoleUserBypass_004 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_ReachLimit_001
 * @tc.desc: 全表达到 32 条后第 33 条返回 UEC_SERVICE_EDM_DEVICE_SIZE_EXCEED（依赖干净 db，脏库跳过）
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_AddUsbRightExemptApp_ReachLimit_001, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_ReachLimit_001 start");
    if (baselineCount_ != 0) {
        USB_HILOGW(MODULE_USB_SERVICE, "db not clean: total=%{public}u, skip", baselineCount_);
        return;
    }
    UsbRightManager rightManager;
    for (uint32_t i = 0; i < USB_RIGHT_EXEMPT_COUNT_MAX; i++) {
        std::string bundleName = std::string(TEST_BUNDLE_PREFIX) + std::to_string(i);
        ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, bundleName), UEC_OK);
    }
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A),
        UEC_SERVICE_EDM_DEVICE_SIZE_EXCEED);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, USB_RIGHT_EXEMPT_COUNT_MAX);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_ReachLimit_001 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_CrossUserLimit_002
 * @tc.desc: 32 上限为跨用户全局计数（依赖干净 db，脏库跳过）
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_AddUsbRightExemptApp_CrossUserLimit_002, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_CrossUserLimit_002 start");
    if (baselineCount_ != 0) {
        USB_HILOGW(MODULE_USB_SERVICE, "db not clean: total=%{public}u, skip", baselineCount_);
        return;
    }
    UsbRightManager rightManager;
    for (uint32_t i = 0; i < 10; i++) {
        std::string bundleName = std::string(TEST_BUNDLE_PREFIX) + std::to_string(i);
        ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, bundleName), UEC_OK);
        ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_2, bundleName), UEC_OK);
    }
    for (uint32_t i = 0; i < USB_RIGHT_EXEMPT_COUNT_MAX - 20; i++) {
        std::string bundleName = std::string(TEST_BUNDLE_PREFIX) + std::to_string(i);
        ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_3, bundleName), UEC_OK);
    }
    EXPECT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_3, TEST_BUNDLE_A),
        UEC_SERVICE_EDM_DEVICE_SIZE_EXCEED);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, USB_RIGHT_EXEMPT_COUNT_MAX);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_CrossUserLimit_002 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_Concurrent_AddDistinctBundles_001
 * @tc.desc: 多线程并发添加不同 bundle 全部成功，计数正确
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_Concurrent_AddDistinctBundles_001, TestSize.Level2)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_AddDistinctBundles_001 start");
    constexpr int32_t threadCount = 8;
    std::vector<std::thread> threads;
    std::atomic<bool> allOk {true};
    for (int32_t i = 0; i < threadCount; i++) {
        threads.emplace_back([this, i]() {
            std::string bundleName = std::string(TEST_BUNDLE_PREFIX) + "t" + std::to_string(i);
            if (helper_->AddExemptRecord(TEST_UID_1, bundleName) != USB_RIGHT_OK) {
                allOk = false;
            }
        });
    }
    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_TRUE(allOk);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_PREFIX + std::string("t0"), count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_AddDistinctBundles_001 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_Concurrent_QueryCount_002
 * @tc.desc: 多线程并发只读查询计数均成功且一致
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_Concurrent_QueryCount_002, TestSize.Level2)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_QueryCount_002 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    constexpr int32_t threadCount = 8;
    std::vector<std::thread> threads;
    std::atomic<bool> allOk {true};
    std::atomic<uint32_t> lastCount {0};
    for (int32_t i = 0; i < threadCount; i++) {
        threads.emplace_back([this, &allOk, &lastCount]() {
            uint32_t count = 0;
            if (helper_->QueryExemptRecordCount(count) != USB_RIGHT_OK) {
                allOk = false;
                return;
            }
            lastCount = count;
        });
    }
    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_TRUE(allOk);
    EXPECT_EQ(lastCount.load(), baselineCount_ + 1);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_QueryCount_002 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_Concurrent_AddSameRecord_003
 * @tc.desc: 多线程并发插入同一 (uid, bundle)，helper 层全部落库
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_Concurrent_AddSameRecord_003, TestSize.Level2)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_AddSameRecord_003 start");
    constexpr int32_t threadCount = 8;
    std::vector<std::thread> threads;
    std::atomic<bool> allOk {true};
    for (int32_t i = 0; i < threadCount; i++) {
        threads.emplace_back([this, &allOk]() {
            if (helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_A) != USB_RIGHT_OK) {
                allOk = false;
            }
        });
    }
    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_TRUE(allOk);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_2, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, static_cast<uint32_t>(threadCount));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_AddSameRecord_003 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_Concurrent_DeleteUid_004
 * @tc.desc: 多线程并发按 uid 删除互不影响
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_Concurrent_DeleteUid_004, TestSize.Level2)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_DeleteUid_004 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_3, TEST_BUNDLE_A), USB_RIGHT_OK);
    constexpr int32_t threadCount = 3;
    int32_t uids[threadCount] = {TEST_UID_1, TEST_UID_2, TEST_UID_3};
    std::vector<std::thread> threads;
    std::atomic<bool> allOk {true};
    for (int32_t i = 0; i < threadCount; i++) {
        threads.emplace_back([this, &allOk, uid = uids[i]]() {
            uint32_t changedRows = 0;
            if (helper_->DeleteUidExemptRecord(uid, changedRows) != USB_RIGHT_OK) {
                allOk = false;
            }
        });
    }
    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_TRUE(allOk);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_DeleteUid_004 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_Concurrent_MixedOps_005
 * @tc.desc: 多线程混合读写不崩溃，最终状态一致
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_Concurrent_MixedOps_005, TestSize.Level2)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_MixedOps_005 start");
    constexpr int32_t threadCount = 6;
    std::vector<std::thread> threads;
    std::atomic<bool> allOk {true};
    for (int32_t i = 0; i < threadCount; i++) {
        threads.emplace_back([this, &allOk, i]() {
            uint32_t changedRows = 0;
            uint32_t count = 0;
            int32_t uid = TEST_UID_1 + (i % 3);
            std::string bundleName = std::string(TEST_BUNDLE_PREFIX) + "m" + std::to_string(i);
            if (helper_->AddExemptRecord(uid, bundleName) != USB_RIGHT_OK) {
                allOk = false;
            }
            if (helper_->QueryExemptRecord(uid, bundleName, count) != USB_RIGHT_OK) {
                allOk = false;
            }
            if (helper_->DeleteExemptRecord(uid, bundleName, changedRows) != USB_RIGHT_OK) {
                allOk = false;
            }
        });
    }
    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_TRUE(allOk);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_MixedOps_005 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_RepeatedLifecycle_010
 * @tc.desc: 重复 新增-删除 循环后计数回到基线
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_RepeatedLifecycle_010, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_RepeatedLifecycle_010 start");
    for (int32_t i = 0; i < 5; i++) {
        ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
        uint32_t changedRows = 0;
        ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
        EXPECT_EQ(changedRows, 1U);
    }
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_RepeatedLifecycle_010 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_MultiBundlePerUser_011
 * @tc.desc: 多用户多包后全表计数精确
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecordCount_MultiBundlePerUser_011,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_MultiBundlePerUser_011 start");
    constexpr uint32_t bundlesPerUser = 4;
    for (uint32_t i = 0; i < bundlesPerUser; i++) {
        std::string bundleA = std::string(TEST_BUNDLE_A) + std::to_string(i);
        std::string bundleB = std::string(TEST_BUNDLE_B) + std::to_string(i);
        ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, bundleA), USB_RIGHT_OK);
        ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, bundleB), USB_RIGHT_OK);
    }
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_ + bundlesPerUser * 2);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecordCount_MultiBundlePerUser_011 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteExemptRecord_AfterAllTestUsersClean_008
 * @tc.desc: 删除单条后其余测试用户记录保留，清理后归零
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteExemptRecord_AfterAllTestUsersClean_008,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_AfterAllTestUsersClean_008 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_2, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    CleanTestUsers(*helper_);
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_AfterAllTestUsersClean_008 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_MaxUidCleanup_011
 * @tc.desc: 最大 uid 记录清理后不再可查
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_MaxUidCleanup_011, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_MaxUidCleanup_011 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_MAX, TEST_BUNDLE_B), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteUidExemptRecord(TEST_UID_MAX, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_MAX, TEST_BUNDLE_B, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_MaxUidCleanup_011 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_BundleCaseSensitive_012
 * @tc.desc: bundle 名大小写敏感，不同大小写不算命中
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_BundleCaseSensitive_012, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_BundleCaseSensitive_012 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    std::string upperBundle = std::string(TEST_BUNDLE_A);
    std::transform(upperBundle.begin(), upperBundle.end(), upperBundle.begin(),
        [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, upperBundle, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_BundleCaseSensitive_012 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_SubstringNotMatch_013
 * @tc.desc: bundle 名前缀子串不参与精确匹配，查询计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_SubstringNotMatch_013, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_SubstringNotMatch_013 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    std::string prefix = std::string(TEST_BUNDLE_A) + ".extra";
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, prefix, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, std::string(TEST_BUNDLE_A).substr(0, 8), count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_SubstringNotMatch_013 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_WhitespaceBundle_015
 * @tc.desc: 全空白 bundle 名按精确文本入库与查询
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_WhitespaceBundle_015, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_WhitespaceBundle_015 start");
    std::string spaceBundle = "   ";
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, spaceBundle), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, spaceBundle, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, " ", count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_WhitespaceBundle_015 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecord_AfterCleanAllUsers_017
 * @tc.desc: 清理测试用户后精确查询计数为 0 且全表恢复基线
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_QueryExemptRecord_AfterCleanAllUsers_017, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_AfterCleanAllUsers_017 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_2, TEST_BUNDLE_B), USB_RIGHT_OK);
    CleanTestUsers(*helper_);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 0U);
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_QueryExemptRecord_AfterCleanAllUsers_017 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_AddExemptRecord_MixedBundleTypes_012
 * @tc.desc: 数字/特殊字符/中文 bundle 混合批量入库均可精确查询
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_AddExemptRecord_MixedBundleTypes_012, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_MixedBundleTypes_012 start");
    const char *bundleNum = "12345";
    const char *bundleSpecial = "a-b_c.d";
    const char *bundleCn = "com.测试.豁免";
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, bundleNum), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, bundleSpecial), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, bundleCn), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, bundleNum, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, bundleSpecial, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, bundleCn, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_AddExemptRecord_MixedBundleTypes_012 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteExemptRecord_AfterReAdd_009
 * @tc.desc: 删除-重建-再删除的循环后最终计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteExemptRecord_AfterReAdd_009, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_AfterReAdd_009 start");
    for (int32_t round = 0; round < 3; round++) {
        ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
        uint32_t changedRows = 0;
        ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
        EXPECT_EQ(changedRows, 1U);
        ASSERT_EQ(helper_->DeleteExemptRecord(TEST_UID_1, TEST_BUNDLE_A, changedRows), USB_RIGHT_OK);
        EXPECT_EQ(changedRows, 0U);
    }
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteExemptRecord_AfterReAdd_009 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_DeleteUidExemptRecord_AfterMultipleBundles_007
 * @tc.desc: 同 uid 多包按 uid 一次性清空后计数为 0
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteUidExemptRecord_AfterMultipleBundles_007,
    TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_AfterMultipleBundles_007 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_B), USB_RIGHT_OK);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_C), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteUidExemptRecord(TEST_UID_1, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 3U);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_AfterMultipleBundles_007 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptApp_AfterDelete_004
 * @tc.desc: 名单删除后 IsExemptApp 立即返回 false
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_IsExemptApp_AfterDelete_004, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_AfterDelete_004 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_A));
    ASSERT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_A));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_AfterDelete_004 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptApp_MultiUserMultiBundle_005
 * @tc.desc: 多用户多包名单互不影响，各自独立命中
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_IsExemptApp_MultiUserMultiBundle_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_MultiUserMultiBundle_005 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_B), UEC_OK);
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_2, TEST_BUNDLE_A), UEC_OK);
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_A));
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_B));
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_UID_2, TEST_BUNDLE_A));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_2, TEST_BUNDLE_B));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_3, TEST_BUNDLE_A));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptApp_MultiUserMultiBundle_005 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_ThenDeleteUidAll_006
 * @tc.desc: manager 空 bundle 删除一次性清空该用户全部豁免，计数归零
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_AddUsbRightExemptApp_ThenDeleteUidAll_006, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_ThenDeleteUidAll_006 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_B), UEC_OK);
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_C), UEC_OK);
    ASSERT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_EMPTY), UEC_OK);
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_A));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_B));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_C));
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_ThenDeleteUidAll_006 end");
}

/**
 * @tc.name: UsbRightManager_DelUsbRightExemptApp_OnlyDeletesTarget_005
 * @tc.desc: 精确删除只影响目标 (uid, bundle)，其余记录保留
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_DelUsbRightExemptApp_OnlyDeletesTarget_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_OnlyDeletesTarget_005 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_B), UEC_OK);
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_2, TEST_BUNDLE_A), UEC_OK);
    ASSERT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_B));
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_UID_2, TEST_BUNDLE_A));
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_1, TEST_BUNDLE_A));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_DelUsbRightExemptApp_OnlyDeletesTarget_005 end");
}

/**
 * @tc.name: UsbRightManager_AddUsbRightExemptApp_MaxUid_007
 * @tc.desc: manager 层最大 uid 正常添加与命中
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_AddUsbRightExemptApp_MaxUid_007, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_MaxUid_007 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_MAX, TEST_BUNDLE_A), UEC_OK);
    EXPECT_TRUE(rightManager.IsExemptApp(TEST_UID_MAX, TEST_BUNDLE_A));
    ASSERT_EQ(rightManager.DelUsbRightExemptApp(TEST_UID_MAX, TEST_BUNDLE_A), UEC_OK);
    EXPECT_FALSE(rightManager.IsExemptApp(TEST_UID_MAX, TEST_BUNDLE_A));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_AddUsbRightExemptApp_MaxUid_007 end");
}

/**
 * @tc.name: UsbRightManager_IsExemptEdmEnabled_DefaultOff_003
 * @tc.desc: 未显式设置参数时（默认值 false）返回 false
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_IsExemptEdmEnabled_DefaultOff_003, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptEdmEnabled_DefaultOff_003 start");
    UsbRightManager rightManager;
    OHOS::system::SetParameter(TEST_EDM_PARAM_NAME, "");
    EXPECT_FALSE(rightManager.IsExemptEdmEnabled());
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_IsExemptEdmEnabled_DefaultOff_003 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ExemptBypass_DeviceIndependent_005
 * @tc.desc: 豁免旁路与 deviceName 无关：不同设备名同样返回 true
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_HasRight_ExemptBypass_DeviceIndependent_005, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_DeviceIndependent_005 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    SetTestEdmEnabled(true);
    EXPECT_TRUE(rightManager.HasRight("/dev/bus/usb/001/002", TEST_BUNDLE_A, TEST_TOKEN_ID, TEST_UID_1));
    EXPECT_TRUE(rightManager.HasRight("/dev/bus/usb/002/010", TEST_BUNDLE_A, TEST_TOKEN_ID, TEST_UID_1));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_DeviceIndependent_005 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_ExemptBypass_TokenIndependent_006
 * @tc.desc: 豁免旁路与 tokenId 无关：不同 token 同样返回 true
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_HasRight_ExemptBypass_TokenIndependent_006, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_TokenIndependent_006 start");
    UsbRightManager rightManager;
    ASSERT_EQ(rightManager.AddUsbRightExemptApp(TEST_UID_1, TEST_BUNDLE_A), UEC_OK);
    SetTestEdmEnabled(true);
    EXPECT_TRUE(rightManager.HasRight(TEST_DEVICE_NAME, TEST_BUNDLE_A, "0", TEST_UID_1));
    EXPECT_TRUE(rightManager.HasRight(TEST_DEVICE_NAME, TEST_BUNDLE_A, "12345", TEST_UID_1));
    EXPECT_TRUE(rightManager.HasRight(TEST_DEVICE_NAME, TEST_BUNDLE_A, "", TEST_UID_1));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_ExemptBypass_TokenIndependent_006 end");
}

/**
 * @tc.name: UsbRightManager_HasRight_NoExemptNoRight_007
 * @tc.desc: EDM 关闭且授权表无记录时 HasRight 返回 false
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightManager_HasRight_NoExemptNoRight_007, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_NoExemptNoRight_007 start");
    UsbRightManager rightManager;
    SetTestEdmEnabled(false);
    EXPECT_FALSE(rightManager.HasRight(TEST_DEVICE_NAME, TEST_BUNDLE_A, TEST_TOKEN_ID, TEST_UID_1));
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightManager_HasRight_NoExemptNoRight_007 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_Concurrent_ReadWriteMix_006
 * @tc.desc: 并发读-写-删交错执行不崩溃，最终计数回基线
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_Concurrent_ReadWriteMix_006, TestSize.Level2)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_ReadWriteMix_006 start");
    constexpr int32_t threadCount = 8;
    std::vector<std::thread> threads;
    std::atomic<bool> allOk {true};
    for (int32_t i = 0; i < threadCount; i++) {
        threads.emplace_back([this, &allOk, i]() {
            uint32_t count = 0;
            uint32_t changedRows = 0;
            int32_t uid = TEST_UID_1 + (i % 4);
            std::string bundleName = std::string(TEST_BUNDLE_PREFIX) + "rw" + std::to_string(i);
            if (helper_->QueryExemptRecordCount(count) != USB_RIGHT_OK) {
                allOk = false;
            }
            if (helper_->AddExemptRecord(uid, bundleName) != USB_RIGHT_OK) {
                allOk = false;
            }
            if (helper_->QueryExemptRecord(uid, bundleName, count) != USB_RIGHT_OK) {
                allOk = false;
            }
            if (helper_->DeleteUidExemptRecord(uid, changedRows) != USB_RIGHT_OK) {
                allOk = false;
            }
        });
    }
    for (auto &thread : threads) {
        thread.join();
    }
    EXPECT_TRUE(allOk);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecordCount(count), USB_RIGHT_OK);
    EXPECT_EQ(count, baselineCount_);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_Concurrent_ReadWriteMix_006 end");
}

/**
 * @tc.name: UsbRightExemptDbHelper_QueryExemptRecordCount_BaselineConsistent_014
 * @tc.desc: 按 uid 删除后可重新添加同一包，记录可再次查询
 * @tc.type: FUNC
 */
HWTEST_F(UsbRightExemptDbHelperTest, UsbRightExemptDbHelper_DeleteUidExemptRecord_AfterReAdd_008, TestSize.Level1)
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_AfterReAdd_008 start");
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t changedRows = 0;
    ASSERT_EQ(helper_->DeleteUidExemptRecord(TEST_UID_1, changedRows), USB_RIGHT_OK);
    EXPECT_EQ(changedRows, 1U);
    ASSERT_EQ(helper_->AddExemptRecord(TEST_UID_1, TEST_BUNDLE_A), USB_RIGHT_OK);
    uint32_t count = 0;
    ASSERT_EQ(helper_->QueryExemptRecord(TEST_UID_1, TEST_BUNDLE_A, count), USB_RIGHT_OK);
    EXPECT_EQ(count, 1U);
    USB_HILOGI(MODULE_USB_SERVICE, "UsbRightExemptDbHelper_DeleteUidExemptRecord_AfterReAdd_008 end");
}

} // namespace ServiceTest
} // namespace USB
} // namespace OHOS
