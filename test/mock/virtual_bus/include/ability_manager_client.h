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

/*
 * Test-only shadow of foundation/ability/ability_runtime ability_manager_client.h.
 *
 * The USB service uses AbilityManagerClient exclusively to open the permission
 * dialog / function-switch dialog. Unit tests run with the permission bypass and
 * never display dialogs, so the test build links this stub instead of the real
 * ability manager (which would drag in the ArkUI/ArkTS runtime).
 */
#ifndef USB_TEST_ABILITY_MANAGER_CLIENT_H
#define USB_TEST_ABILITY_MANAGER_CLIENT_H

#include <cstdint>

#include "iremote_object.h"
#include "want.h"

namespace OHOS {
namespace AAFwk {
class AbilityManagerClient {
public:
    static AbilityManagerClient *GetInstance();

    int32_t ConnectAbility(const Want &want, const sptr<IRemoteObject> &connect, int32_t userId);
    int32_t DisconnectAbility(const sptr<IRemoteObject> &connect);
};
} // namespace AAFwk
} // namespace OHOS

#endif // USB_TEST_ABILITY_MANAGER_CLIENT_H
