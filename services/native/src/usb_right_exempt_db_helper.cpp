/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "usb_right_exempt_db_helper.h"

#include <string>

#include "hilog_wrapper.h"
#include "usb_errors.h"
#include "usb_right_database.h"
#include "usb_right_db_helper.h"

using namespace OHOS::NativeRdb;

namespace OHOS {
namespace USB {
std::shared_ptr<UsbRightExemptDbHelper> UsbRightExemptDbHelper::instance_;

UsbRightExemptDbHelper::UsbRightExemptDbHelper()
{
    rightDatabase_ = UsbRightDataBase::GetInstance();
}

std::shared_ptr<UsbRightExemptDbHelper> UsbRightExemptDbHelper::GetInstance()
{
    static std::mutex instanceMutex;
    std::lock_guard<std::mutex> guard(instanceMutex);
    if (instance_ == nullptr) {
        instance_.reset(new UsbRightExemptDbHelper());
    }
    return instance_;
}

int32_t UsbRightExemptDbHelper::QueryAndGetCount(const RdbPredicates &rdbPredicates, uint32_t &count)
{
    if (rightDatabase_ == nullptr) {
        USB_HILOGE(MODULE_USB_HOST, "rightDatabase_ is null");
        return USB_RIGHT_RDB_EXECUTE_FAILTURE;
    }
    int32_t ret = rightDatabase_->BeginTransaction();
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "BeginTransaction error: %{public}d", ret);
        return ret;
    }
    std::vector<std::string> columns;
    auto resultSet = rightDatabase_->Query(rdbPredicates, columns);
    if (resultSet == nullptr) {
        USB_HILOGE(MODULE_USB_HOST, "Query error");
        (void)rightDatabase_->RollBack();
        return USB_RIGHT_RDB_EXECUTE_FAILTURE;
    }
    ret = rightDatabase_->Commit();
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "Commit error: %{public}d", ret);
        (void)rightDatabase_->RollBack();
        return ret;
    }
    int32_t rowCount = 0;
    if (resultSet->GetRowCount(rowCount) != E_OK) {
        USB_HILOGE(MODULE_USB_HOST, "GetRowCount error");
        return USB_RIGHT_RDB_EXECUTE_FAILTURE;
    }
    count = static_cast<uint32_t>(rowCount);
    return USB_RIGHT_OK;
}

int32_t UsbRightExemptDbHelper::QueryExemptRecordCount(uint32_t &count)
{
    std::lock_guard<std::mutex> guard(databaseMutex_);
    USB_HILOGI(MODULE_USB_HOST, "QueryExemptRecordCount enter");
    RdbPredicates rdbPredicates(USB_RIGHT_EXEMPT_TABLE_NAME);
    return QueryAndGetCount(rdbPredicates, count);
}

int32_t UsbRightExemptDbHelper::QueryExemptRecord(int32_t userId, const std::string &bundleName, uint32_t &count)
{
    std::lock_guard<std::mutex> guard(databaseMutex_);
    USB_HILOGI(MODULE_USB_HOST, "QueryExemptRecord: userId=%{public}d app=%{public}s", userId, bundleName.c_str());
    RdbPredicates rdbPredicates(USB_RIGHT_EXEMPT_TABLE_NAME);
    rdbPredicates.BeginWrap()
        ->EqualTo("uid", std::to_string(userId))
        ->And()
        ->EqualTo("bundleName", bundleName)
        ->EndWrap();
    return QueryAndGetCount(rdbPredicates, count);
}

int32_t UsbRightExemptDbHelper::AddExemptRecord(int32_t userId, const std::string &bundleName)
{
    if (rightDatabase_ == nullptr) {
        USB_HILOGE(MODULE_USB_HOST, "rightDatabase_ is null");
        return USB_RIGHT_RDB_EXECUTE_FAILTURE;
    }
    std::lock_guard<std::mutex> guard(databaseMutex_);
    ValuesBucket values;
    values.Clear();
    values.PutInt("uid", userId);
    values.PutString("bundleName", bundleName);
    int32_t ret = rightDatabase_->BeginTransaction();
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "BeginTransaction error: %{public}d", ret);
        return ret;
    }
    ret = rightDatabase_->Insert(USB_RIGHT_EXEMPT_TABLE_NAME, values);
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "Insert error: %{public}d", ret);
        (void)rightDatabase_->RollBack();
        return ret;
    }
    ret = rightDatabase_->Commit();
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "Commit error: %{public}d", ret);
        (void)rightDatabase_->RollBack();
        return ret;
    }
    USB_HILOGI(MODULE_USB_HOST, "add exempt success: userId=%{public}d app=%{public}s", userId, bundleName.c_str());
    return USB_RIGHT_OK;
}

int32_t UsbRightExemptDbHelper::DeleteExemptRecord(
    int32_t userId, const std::string &bundleName, uint32_t &changedRows)
{
    if (rightDatabase_ == nullptr) {
        USB_HILOGE(MODULE_USB_HOST, "rightDatabase_ is null");
        return USB_RIGHT_RDB_EXECUTE_FAILTURE;
    }
    std::lock_guard<std::mutex> guard(databaseMutex_);
    USB_HILOGI(MODULE_USB_HOST, "DeleteExemptRecord: userId=%{public}d app=%{public}s", userId, bundleName.c_str());
    std::string whereClause = {"uid = ? AND bundleName = ?"};
    std::vector<std::string> whereArgs = {std::to_string(userId), bundleName};
    int32_t ret = rightDatabase_->BeginTransaction();
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "BeginTransaction error: %{public}d", ret);
        return ret;
    }
    int32_t changed = 0;
    ret = rightDatabase_->Delete(changed, USB_RIGHT_EXEMPT_TABLE_NAME, whereClause, whereArgs);
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "Delete error: %{public}d", ret);
        (void)rightDatabase_->RollBack();
        return ret;
    }
    ret = rightDatabase_->Commit();
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "Commit error: %{public}d", ret);
        (void)rightDatabase_->RollBack();
        return ret;
    }
    changedRows = static_cast<uint32_t>(changed);
    if (changedRows == 0) {
        USB_HILOGI(MODULE_USB_HOST, "no row change, target record not exists");
    }
    return USB_RIGHT_OK;
}

int32_t UsbRightExemptDbHelper::DeleteUidExemptRecord(int32_t userId, uint32_t &changedRows)
{
    if (rightDatabase_ == nullptr) {
        USB_HILOGE(MODULE_USB_HOST, "rightDatabase_ is null");
        return USB_RIGHT_RDB_EXECUTE_FAILTURE;
    }
    std::lock_guard<std::mutex> guard(databaseMutex_);
    USB_HILOGI(MODULE_USB_HOST, "DeleteUidExemptRecord: userId=%{public}d", userId);
    std::string whereClause = {"uid = ?"};
    std::vector<std::string> whereArgs = {std::to_string(userId)};
    int32_t ret = rightDatabase_->BeginTransaction();
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "BeginTransaction error: %{public}d", ret);
        return ret;
    }
    int32_t changed = 0;
    ret = rightDatabase_->Delete(changed, USB_RIGHT_EXEMPT_TABLE_NAME, whereClause, whereArgs);
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "Delete error: %{public}d", ret);
        (void)rightDatabase_->RollBack();
        return ret;
    }
    ret = rightDatabase_->Commit();
    if (ret < USB_RIGHT_OK) {
        USB_HILOGE(MODULE_USB_HOST, "Commit error: %{public}d", ret);
        (void)rightDatabase_->RollBack();
        return ret;
    }
    changedRows = static_cast<uint32_t>(changed);
    if (changedRows == 0) {
        USB_HILOGI(MODULE_USB_HOST, "no row change, target record not exists");
    }
    return USB_RIGHT_OK;
}
} // namespace USB
} // namespace OHOS
