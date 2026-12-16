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

#include "usbmgrdynamiccontrolparam_fuzzer.h"

#include "usb_service.h"

namespace OHOS {
constexpr size_t THRESHOLD = 2;
constexpr size_t VALUE_MAX_LEN = 16;

namespace USB {
bool UsbMgrDynamicControlParamFuzzTest(const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr || size < THRESHOLD) {
        return false;
    }
    auto service = UsbService::GetGlobalInstance();
    if (service == nullptr) {
        return false;
    }

    service->OnDynamicControlParamChanged(nullptr, nullptr);
    service->OnDynamicControlParamChanged(nullptr, "true");
    service->OnDynamicControlParamChanged("fuzz", nullptr);

    auto hostManager = service->usbHostManager_;
    service->usbHostManager_ = nullptr;
    service->OnDynamicControlParamChanged("fuzz", "true");
    service->usbHostManager_ = hostManager;
    if (service->usbHostManager_ == nullptr) {
        return false;
    }

    service->OnDynamicControlParamChanged("fuzz", "true");
    service->OnDynamicControlParamChanged("fuzz", "true");
    service->OnDynamicControlParamChanged("fuzz", "false");

    size_t valueLen = size < VALUE_MAX_LEN ? size : VALUE_MAX_LEN;
    std::string value(reinterpret_cast<const char *>(rawData), valueLen);
    service->OnDynamicControlParamChanged("fuzz", value.c_str());
    return true;
}
} // namespace USB
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::THRESHOLD) {
        return 0;
    }
    OHOS::USB::UsbMgrDynamicControlParamFuzzTest(data, size);
    return 0;
}
