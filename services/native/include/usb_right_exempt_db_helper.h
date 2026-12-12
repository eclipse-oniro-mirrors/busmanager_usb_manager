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

#ifndef USB_RIGHT_EXEMPT_DB_HELPER_H
#define USB_RIGHT_EXEMPT_DB_HELPER_H

#include <mutex>
#include <string>

#include "data_ability_predicates.h"
#include "rdb_errno.h"
#include "rdb_helper.h"
#include "rdb_open_callback.h"
#include "rdb_predicates.h"
#include "rdb_store.h"
#include "result_set.h"
#include "usb_right_database.h"
#include "value_object.h"

namespace OHOS {
namespace USB {

constexpr uint32_t USB_RIGHT_EXEMPT_COUNT_MAX = 32;

class UsbRightExemptDbHelper {
public:
    static std::shared_ptr<UsbRightExemptDbHelper> GetInstance();

    /* query total record count of exempt table */
    int32_t QueryExemptRecordCount(uint32_t &count);
    /* query (user, app) record count of exempt table */
    int32_t QueryExemptRecord(int32_t userId, const std::string &bundleName, uint32_t &count);
    /* add (user, app) exempt record */
    int32_t AddExemptRecord(int32_t userId, const std::string &bundleName);
    /* delete (user, app) exempt record, changedRows is 0 when target record not exists */
    int32_t DeleteExemptRecord(int32_t userId, const std::string &bundleName, uint32_t &changedRows);
    /* delete (user) exempt record, changedRows is 0 when target record not exists */
    int32_t DeleteUidExemptRecord(int32_t userId, uint32_t &changedRows);

private:
    UsbRightExemptDbHelper();
    DISALLOW_COPY_AND_MOVE(UsbRightExemptDbHelper);

    int32_t QueryAndGetCount(const OHOS::NativeRdb::RdbPredicates &rdbPredicates, uint32_t &count);

    static std::shared_ptr<UsbRightExemptDbHelper> instance_;
    std::mutex databaseMutex_;
    std::shared_ptr<UsbRightDataBase> rightDatabase_;
};

} // namespace USB
} // namespace OHOS

#endif // USB_RIGHT_EXEMPT_DB_HELPER_H
