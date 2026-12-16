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

#ifndef VIRTUAL_DEVICE_STORE_H
#define VIRTUAL_DEVICE_STORE_H

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "virtual_device.h"
#include "vusb_test_constants.h"

namespace OHOS {
namespace USB {
namespace Virtual {
constexpr int32_t VR_OK = 0;
constexpr int32_t VR_FAIL = -1;
constexpr int32_t VR_NO_DEVICE = -VUSB_VALUE_e2;
constexpr int32_t VR_NOT_SUPPORT = -VUSB_VALUE_e3;
constexpr int32_t VR_TIMEOUT = -VUSB_VALUE_e4;
constexpr int32_t VR_BUSY = -VUSB_VALUE_e5;
constexpr int32_t VR_INVALID = -VUSB_VALUE_e6;
constexpr int32_t NO_FAULT = VUSB_HEX_7FFFFFFF;
constexpr int32_t ACT_DEVUP = 0;
constexpr int32_t ACT_DEVDOWN = 1;
constexpr uint32_t DEFAULT_FIFO_LIMIT = VUSB_VALUE_e1024 * VUSB_VALUE_e1024;

struct FaultRule {
    std::string method;
    int32_t retCode = VR_FAIL;
    int32_t times = -1;
};

class VirtualDeviceStore {
public:
    using EventCallback = std::function<void(int32_t status, uint8_t busNum, uint8_t devAddr)>;

    void SetEventCallback(EventCallback callback);
    bool Attach(const VirtualDevice &device);
    bool Detach(uint8_t busNum, uint8_t devAddr);
    void Reset();
    size_t Count();
    bool GetDevice(uint8_t busNum, uint8_t devAddr, VirtualDevice &device);
    std::vector<VirtualDevice> Devices();

    int32_t Open(uint8_t busNum, uint8_t devAddr);
    int32_t Close(uint8_t busNum, uint8_t devAddr);
    int32_t ResetDevice(uint8_t busNum, uint8_t devAddr);
    int32_t SetConfig(uint8_t busNum, uint8_t devAddr, uint8_t configIndex);
    int32_t GetConfig(uint8_t busNum, uint8_t devAddr, uint8_t &configIndex);
    int32_t ClaimInterface(uint8_t busNum, uint8_t devAddr, uint8_t interfaceId);
    int32_t ReleaseInterface(uint8_t busNum, uint8_t devAddr, uint8_t interfaceId);
    int32_t SetInterface(uint8_t busNum, uint8_t devAddr, uint8_t interfaceId, uint8_t altIndex);
    int32_t GetSpeed(uint8_t busNum, uint8_t devAddr, uint8_t &speed);
    int32_t GetInterfaceActiveStatus(uint8_t busNum, uint8_t devAddr, uint8_t interfaceId, bool &unactivated);
    int32_t GetFileDescriptor(uint8_t busNum, uint8_t devAddr, int &fd);

    int32_t ReadEndpoint(
        uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress, int32_t timeout, std::vector<uint8_t> &data);
    int32_t ReadEndpointWithLength(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress, int32_t timeout,
        int32_t length, std::vector<uint8_t> &data);
    int32_t WriteEndpoint(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress, const std::vector<uint8_t> &data);
    int32_t ControlTransfer(uint8_t busNum, uint8_t devAddr, uint8_t requestType, uint8_t request, uint16_t value,
        uint16_t index, uint16_t length, std::vector<uint8_t> &data, bool isRead);

    void FeedIn(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress, const std::vector<uint8_t> &data);
    std::vector<uint8_t> DrainOut(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress);
    void SetStall(uint8_t busNum, uint8_t devAddr, bool stalled);
    void SetControlResponse(uint8_t busNum, uint8_t devAddr, uint16_t request, const std::vector<uint8_t> &data);

    void AddFault(const FaultRule &rule);
    void ClearFaults();
    // Returns NO_FAULT when no rule applies; otherwise the injected return code.
    int32_t ConsumeFault(const std::string &method);

private:
    static std::string Key(uint8_t busNum, uint8_t devAddr);
    int32_t ReadLocked(VirtualDevice &device, uint8_t endpointAddress, int32_t length, std::vector<uint8_t> &data);
    int32_t HandleStandardRequest(VirtualDevice &device, uint8_t request, uint16_t value, uint16_t length,
        std::vector<uint8_t> &data);
    int32_t HandleGetDescriptor(VirtualDevice &device, uint16_t value, uint16_t length, std::vector<uint8_t> &data);
    int32_t HandleClassRequest(VirtualDevice &device, bool isRead, uint16_t length, std::vector<uint8_t> &data);

    std::mutex mutex_;
    std::map<std::string, VirtualDevice> devices_;
    std::vector<FaultRule> faults_;
    EventCallback eventCallback_;
};
} // namespace Virtual
} // namespace USB
} // namespace OHOS

#endif // VIRTUAL_DEVICE_STORE_H
