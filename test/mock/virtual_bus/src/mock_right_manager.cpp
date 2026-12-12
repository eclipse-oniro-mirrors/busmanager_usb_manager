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

#include <atomic>
#include <string>
#include <vector>

#include "mock_right_manager.h"
#include "usb_errors.h"
#include "usb_right_manager.h"

namespace OHOS {
namespace USB {
namespace {
std::atomic<bool> g_mockRightAllowed {true};
} // namespace

void SetMockRightAllowed(bool allowed)
{
    g_mockRightAllowed = allowed;
}

bool IsMockRightAllowed()
{
    return g_mockRightAllowed;
}

int32_t UsbRightManager::Init()
{
    return UEC_OK;
}

bool UsbRightManager::HasRight(const std::string &deviceName, const std::string &bundleName,
    const std::string &tokenId, const int32_t &userId)
{
    (void)deviceName;
    (void)bundleName;
    (void)tokenId;
    (void)userId;
    return g_mockRightAllowed;
}

#ifdef USB_MANAGER_FEATURE_HOST
int32_t UsbRightManager::RequestRight(const std::string &busDev, const std::string &deviceName,
    const std::string &bundleName, const std::string &tokenId, const int32_t &userId)
{
    (void)busDev;
    (void)deviceName;
    (void)bundleName;
    (void)tokenId;
    (void)userId;
    return g_mockRightAllowed ? UEC_OK : UEC_SERVICE_PERMISSION_DENIED;
}
#endif // USB_MANAGER_FEATURE_HOST

int32_t UsbRightManager::RequestRight(const USBAccessory &access, const std::string &seriaValue,
    const std::string &bundleName, const std::string &tokenId, const int32_t &userId, bool &result)
{
    (void)access;
    (void)seriaValue;
    (void)bundleName;
    (void)tokenId;
    (void)userId;
    result = g_mockRightAllowed;
    return g_mockRightAllowed ? UEC_OK : UEC_SERVICE_PERMISSION_DENIED;
}

int32_t UsbRightManager::RequestRight(const int32_t portId, const SerialDeviceIdentity &serialDeviceIdentity,
    const std::string &bundleName, const std::string &tokenId, const int32_t &userId)
{
    (void)portId;
    (void)serialDeviceIdentity;
    (void)bundleName;
    (void)tokenId;
    (void)userId;
    return g_mockRightAllowed ? UEC_OK : UEC_SERVICE_PERMISSION_DENIED;
}

bool UsbRightManager::AddDeviceRight(const std::string &deviceName, const std::string &tokenIdStr)
{
    (void)deviceName;
    (void)tokenIdStr;
    return g_mockRightAllowed;
}

bool UsbRightManager::AddDeviceRight(const std::string &deviceName, const std::string &bundleName,
    const std::string &tokenId, const int32_t &userId)
{
    (void)deviceName;
    (void)bundleName;
    (void)tokenId;
    (void)userId;
    return g_mockRightAllowed;
}

bool UsbRightManager::RemoveDeviceRight(const std::string &deviceName, const std::string &bundleName,
    const std::string &tokenId, const int32_t &userId)
{
    (void)deviceName;
    (void)bundleName;
    (void)tokenId;
    (void)userId;
    return true;
}

int32_t UsbRightManager::CancelDeviceRight(const std::string &deviceName, const std::string &bundleName,
    const std::string &tokenId, const int32_t &userId)
{
    (void)deviceName;
    (void)bundleName;
    (void)tokenId;
    (void)userId;
    return g_mockRightAllowed ? UEC_OK : UEC_SERVICE_PERMISSION_DENIED;
}

bool UsbRightManager::RemoveDeviceAllRight(const std::string &deviceName)
{
    (void)deviceName;
    return true;
}

bool UsbRightManager::IsSystemAppOrSa()
{
    // Keep the system-app bypass in sync with the mock permission policy so that
    // SetMockRightAllowed(false) can drive the denial paths.
    return g_mockRightAllowed;
}

bool UsbRightManager::VerifyPermission()
{
    return true;
}

int32_t UsbRightManager::CleanUpRightExpired(std::vector<std::string> &devices)
{
    devices.clear();
    return UEC_OK;
}

int32_t UsbRightManager::CleanUpRightUserDeleted(int32_t &totalUsers, int32_t &deleteUsers)
{
    totalUsers = 0;
    deleteUsers = 0;
    return UEC_OK;
}

int32_t UsbRightManager::CleanUpRightUserStopped(int32_t uid)
{
    (void)uid;
    return UEC_OK;
}

int32_t UsbRightManager::IsOsAccountExists(int32_t id, bool &isAccountExists)
{
    (void)id;
    isAccountExists = true;
    return UEC_OK;
}

int32_t UsbRightManager::CleanUpRightAppUninstalled(int32_t uid, const std::string &bundleName)
{
    (void)uid;
    (void)bundleName;
    return UEC_OK;
}

int32_t UsbRightManager::HasSetFuncRight(int32_t functions)
{
    (void)functions;
    return g_mockRightAllowed ? UEC_OK : UEC_SERVICE_PERMISSION_DENIED;
}

bool UsbRightManager::IsExemptEdmEnabled()
{
    return false;
}

int32_t UsbRightManager::AddUsbRightExemptApp(int32_t userId, const std::string &bundleName)
{
    (void)userId;
    (void)bundleName;
    return g_mockRightAllowed ? UEC_OK : UEC_SERVICE_PERMISSION_DENIED;
}

int32_t UsbRightManager::DelUsbRightExemptApp(int32_t userId, const std::string &bundleName)
{
    (void)userId;
    (void)bundleName;
    return g_mockRightAllowed ? UEC_OK : UEC_SERVICE_PERMISSION_DENIED;
}
} // namespace USB
} // namespace OHOS
