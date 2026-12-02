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

#include "accesstoken_kit.h"
#include "ipc_skeleton.h"

namespace {
constexpr char TEST_BUNDLE_NAME[] = "ohos.test.usb";
constexpr int32_t TEST_USER_ID = 100;
} // namespace

namespace OHOS {
uint32_t IPCSkeleton::GetCallingTokenID()
{
    return 1;
}

pid_t IPCSkeleton::GetCallingUid()
{
    return 0;
}

namespace Security {
namespace AccessToken {
int AccessTokenKit::GetHapTokenInfo(AccessTokenID tokenID, HapTokenInfo &hapTokenInfoRes)
{
    (void)tokenID;
    hapTokenInfoRes.bundleName = TEST_BUNDLE_NAME;
    hapTokenInfoRes.userID = TEST_USER_ID;
    return 0;
}

ATokenTypeEnum AccessTokenKit::GetTokenType(AccessTokenID tokenID)
{
    (void)tokenID;
    return TOKEN_NATIVE;
}
} // namespace AccessToken
} // namespace Security
} // namespace OHOS
