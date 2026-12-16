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

#ifndef MOCK_RIGHT_MANAGER_H
#define MOCK_RIGHT_MANAGER_H

namespace OHOS {
namespace USB {
/**
 * Test-side replacement of UsbRightManager. The production implementation is
 * excluded from the test source set and this file provides the same class with
 * an in-memory allow/deny policy.
 */
void SetMockRightAllowed(bool allowed);
bool IsMockRightAllowed();
} // namespace USB
} // namespace OHOS

#endif // MOCK_RIGHT_MANAGER_H
