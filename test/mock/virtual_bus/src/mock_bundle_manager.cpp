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

// Test-only replacement for the bundle framework client.
//
// UsbFunctionSwitchWindow::CheckDialogInstallStatus() calls
// BundleMgrClient::GetBundleInfo() to probe whether the system dialog bundle is
// installed. The in-process test process has no Bundle Manager Service, so the real
// implementation dereferences a null BMS proxy and crashes.
//
// The definition below matches the framework declaration exactly
// (std::string const&, BundleFlag, BundleInfo&, int) and is linked into the test
// binary, where it takes precedence over the shared-library implementation.
#include "bundle_mgr_client.h"

namespace OHOS {
namespace AppExecFwk {
bool BundleMgrClient::GetBundleInfo(const std::string &bundleName, BundleFlag flags,
    BundleInfo &bundleInfo, int userId)
{
    (void)bundleName;
    (void)flags;
    (void)bundleInfo;
    (void)userId;
    // Treat the system dialog bundle as installed in the device-free test process.
    return true;
}
} // namespace AppExecFwk
} // namespace OHOS
