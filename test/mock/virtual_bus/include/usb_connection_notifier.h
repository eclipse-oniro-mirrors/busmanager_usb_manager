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
 * Test-only shadow of services/native/include/usb_connection_notifier.h.
 *
 * The production header pulls in the notification/UI stack (NotificationRequest,
 * Media::PixelMap), which transitively requires the ArkTS runtime. The USB
 * service unit tests do not assert notification content, so the test build uses
 * this reduced declaration and the no-op implementation in
 * test/mock/virtual_bus/src/usb_connection_notifier_stub.cpp.
 */
#ifndef USB_CONNECTION_NOTIFIER_H
#define USB_CONNECTION_NOTIFIER_H

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "cJSON.h"

namespace OHOS {
namespace USB {
const std::string USB_FUNC_CHARGE = "USB_func_charge_notifier";
const std::string USB_FUNC_MTP = "USB_func_mtp_notifier";
const std::string USB_FUNC_PTP = "USB_func_ptp_notifier";
const std::string USB_FUNC_MORE = "USB_func_more_notifier";
const std::string USB_HDC_NOTIFIER_TITLE = "USB_hdc_notifier_title";
const std::string USB_HDC_NOTIFIER_CONTENT = "USB_hdc_notifier_content";
const std::string USB_FUNC_REVERSE_CHARGE = "USB_func_charge_connected_notifier";

class UsbConnectionNotifier {
public:
    static std::shared_ptr<UsbConnectionNotifier> GetInstance();
    ~UsbConnectionNotifier();
    void SendNotification(std::string func);
    void CancelNotification(bool isHost);
    void SendHdcNotification();
    void CancelHdcNotification();

    std::unordered_map<std::string, std::string> notifierMap = {
        {USB_FUNC_CHARGE,          ""},
        {USB_FUNC_MTP,             ""},
        {USB_FUNC_PTP,             ""},
        {USB_FUNC_MORE,            ""},
        {USB_HDC_NOTIFIER_TITLE,   ""},
        {USB_HDC_NOTIFIER_CONTENT, ""},
        {USB_FUNC_REVERSE_CHARGE,  ""}
    };

private:
    UsbConnectionNotifier();
    static std::mutex insMutex_;
    static std::shared_ptr<UsbConnectionNotifier> instance_;
};
} // namespace USB
} // namespace OHOS
#endif // USB_CONNECTION_NOTIFIER_H
