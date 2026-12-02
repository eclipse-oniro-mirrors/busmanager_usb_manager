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
 * Test-only replacement for usb_connection_notifier.cpp.
 *
 * The real implementation depends on the notification/UI stack (and on
 * wantagent, which transitively pulls the whole ArkTS runtime). Unit tests for
 * the USB service do not assert notification content, so the notifier is
 * reduced to a no-op while keeping the same symbols for the service code.
 */
#include "usb_connection_notifier.h"

#include "hilog_wrapper.h"

namespace OHOS {
namespace USB {
std::mutex UsbConnectionNotifier::insMutex_;
std::shared_ptr<UsbConnectionNotifier> UsbConnectionNotifier::instance_ = nullptr;

std::shared_ptr<UsbConnectionNotifier> UsbConnectionNotifier::GetInstance()
{
    std::lock_guard<std::mutex> lock(insMutex_);
    if (instance_ == nullptr) {
        instance_.reset(new (std::nothrow) UsbConnectionNotifier());
    }
    return instance_;
}

UsbConnectionNotifier::UsbConnectionNotifier()
{
    USB_HILOGI(MODULE_USB_SERVICE, "UsbConnectionNotifier stub created");
}

UsbConnectionNotifier::~UsbConnectionNotifier() {}

void UsbConnectionNotifier::SendNotification(std::string func)
{
    USB_HILOGD(MODULE_USB_SERVICE, "stub SendNotification: %{public}s", func.c_str());
}

void UsbConnectionNotifier::CancelNotification(bool isHost)
{
    USB_HILOGD(MODULE_USB_SERVICE, "stub CancelNotification: %{public}d", isHost);
}

void UsbConnectionNotifier::SendHdcNotification()
{
    USB_HILOGD(MODULE_USB_SERVICE, "stub SendHdcNotification");
}

void UsbConnectionNotifier::CancelHdcNotification()
{
    USB_HILOGD(MODULE_USB_SERVICE, "stub CancelHdcNotification");
}
} // namespace USB
} // namespace OHOS
