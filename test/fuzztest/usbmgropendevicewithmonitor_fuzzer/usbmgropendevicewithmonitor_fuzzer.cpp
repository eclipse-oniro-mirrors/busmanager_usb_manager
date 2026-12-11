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

#include "usbmgropendevicewithmonitor_fuzzer.h"

#include "ipc_object_stub.h"
#include "usb_errors.h"
#include "usb_service.h"

namespace OHOS {
constexpr size_t THRESHOLD = 2;
constexpr uint32_t OFFSET = 2;

namespace USB {
class MockDeviceRemote : public IPCObjectStub {
public:
    MockDeviceRemote() : IPCObjectStub(u"MockDeviceRemote") {}
    bool AddDeathRecipient(const sptr<IRemoteObject::DeathRecipient> &recipient) override
    {
        return true;
    }
    bool RemoveDeathRecipient(const sptr<IRemoteObject::DeathRecipient> &recipient) override
    {
        return true;
    }
};

bool UsbMgrOpenDeviceWithMonitorFuzzTest(const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr || size < OFFSET) {
        return false;
    }
    auto service = UsbService::GetGlobalInstance();
    if (service == nullptr) {
        return false;
    }

    uint8_t busNum = rawData[0];
    uint8_t devAddr = rawData[1];

    service->OpenDeviceWithMonitor(busNum, devAddr, nullptr);

    sptr<MockDeviceRemote> remote = new (std::nothrow) MockDeviceRemote();
    if (remote != nullptr) {
        service->OpenDeviceWithMonitor(busNum, devAddr, remote);
    }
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
    OHOS::USB::UsbMgrOpenDeviceWithMonitorFuzzTest(data, size);
    return 0;
}
