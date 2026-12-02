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

#include "virtual_device_store.h"

#include <algorithm>
#include <fcntl.h>
#include <unistd.h>

namespace OHOS {
namespace USB {
namespace Virtual {
namespace {
constexpr uint8_t USB_REQUEST_TYPE_STANDARD = VUSB_HEX_00;
constexpr uint8_t USB_REQUEST_TYPE_CLASS = VUSB_HEX_20;
constexpr uint8_t USB_REQUEST_TYPE_VENDOR = VUSB_HEX_40;
constexpr uint8_t USB_REQUEST_GET_STATUS = VUSB_HEX_00;
constexpr uint8_t USB_REQUEST_CLEAR_FEATURE = VUSB_HEX_01;
constexpr uint8_t USB_REQUEST_SET_FEATURE = VUSB_HEX_03;
constexpr uint8_t USB_REQUEST_SET_ADDRESS = VUSB_HEX_05;
constexpr uint8_t USB_REQUEST_GET_DESCRIPTOR = VUSB_HEX_06;
constexpr uint8_t USB_REQUEST_GET_CONFIGURATION = VUSB_HEX_08;
constexpr uint8_t USB_REQUEST_SET_CONFIGURATION = VUSB_HEX_09;
constexpr uint8_t USB_REQUEST_GET_INTERFACE = VUSB_HEX_0A;
constexpr uint8_t USB_REQUEST_SET_INTERFACE = VUSB_HEX_0B;
constexpr size_t MAX_DEVICE_STRING_INDEX = VUSB_VALUE_e255;

std::vector<uint8_t> Truncate(const std::vector<uint8_t> &data, size_t length)
{
    if (data.size() <= length) {
        return data;
    }
    return std::vector<uint8_t>(data.begin(), data.begin() + static_cast<std::ptrdiff_t>(length));
}
} // namespace

std::string VirtualDeviceStore::Key(uint8_t busNum, uint8_t devAddr)
{
    return std::to_string(busNum) + "-" + std::to_string(devAddr);
}

void VirtualDeviceStore::SetEventCallback(EventCallback callback)
{
    std::lock_guard<std::mutex> lock(mutex_);
    eventCallback_ = std::move(callback);
}

bool VirtualDeviceStore::Attach(const VirtualDevice &device)
{
    EventCallback callback;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        VirtualDevice copy = device;
        copy.present = true;
        copy.opened = false;
        copy.activeConfig = copy.configs.empty() ? 0 : copy.configs.front().id;
        devices_[Key(device.busNum, device.devAddr)] = std::move(copy);
        callback = eventCallback_;
    }
    if (callback != nullptr) {
        callback(ACT_DEVUP, device.busNum, device.devAddr);
    }
    return true;
}

bool VirtualDeviceStore::Detach(uint8_t busNum, uint8_t devAddr)
{
    EventCallback callback;
    bool existed = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        existed = devices_.erase(Key(busNum, devAddr)) > 0;
        callback = eventCallback_;
    }
    if (callback != nullptr) {
        callback(ACT_DEVDOWN, busNum, devAddr);
    }
    return existed;
}

void VirtualDeviceStore::Reset()
{
    std::lock_guard<std::mutex> lock(mutex_);
    devices_.clear();
    faults_.clear();
}

size_t VirtualDeviceStore::Count()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return devices_.size();
}

bool VirtualDeviceStore::GetDevice(uint8_t busNum, uint8_t devAddr, VirtualDevice &device)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return false;
    }
    device = iter->second;
    return true;
}

std::vector<VirtualDevice> VirtualDeviceStore::Devices()
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<VirtualDevice> result;
    result.reserve(devices_.size());
    for (auto &item : devices_) {
        result.push_back(item.second);
    }
    return result;
}

int32_t VirtualDeviceStore::Open(uint8_t busNum, uint8_t devAddr)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    if (iter->second.failOpen) {
        return VR_FAIL;
    }
    iter->second.openCount++;
    iter->second.opened = true;
    return VR_OK;
}

int32_t VirtualDeviceStore::Close(uint8_t busNum, uint8_t devAddr)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    if (iter->second.openCount > 0) {
        iter->second.openCount--;
    }
    iter->second.opened = (iter->second.openCount > 0);
    if (!iter->second.opened) {
        iter->second.claimedInterface = VUSB_HEX_FF;
    }
    return VR_OK;
}

int32_t VirtualDeviceStore::ResetDevice(uint8_t busNum, uint8_t devAddr)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    iter->second.interfaceStalled = false;
    iter->second.controlStalled = false;
    return VR_OK;
}

int32_t VirtualDeviceStore::SetConfig(uint8_t busNum, uint8_t devAddr, uint8_t configIndex)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    bool found = false;
    for (const auto &config : iter->second.configs) {
        if (config.id == configIndex) {
            found = true;
            break;
        }
    }
    if (!found) {
        return VR_FAIL;
    }
    iter->second.activeConfig = configIndex;
    return VR_OK;
}

int32_t VirtualDeviceStore::GetConfig(uint8_t busNum, uint8_t devAddr, uint8_t &configIndex)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    configIndex = iter->second.activeConfig;
    return VR_OK;
}

int32_t VirtualDeviceStore::ClaimInterface(uint8_t busNum, uint8_t devAddr, uint8_t interfaceId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    if (iter->second.failClaim) {
        return VR_FAIL;
    }
    iter->second.claimedInterface = interfaceId;
    return VR_OK;
}

int32_t VirtualDeviceStore::ReleaseInterface(uint8_t busNum, uint8_t devAddr, uint8_t interfaceId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    if (iter->second.claimedInterface != interfaceId) {
        return VR_FAIL;
    }
    iter->second.claimedInterface = VUSB_HEX_FF;
    return VR_OK;
}

int32_t VirtualDeviceStore::SetInterface(uint8_t busNum, uint8_t devAddr, uint8_t interfaceId, uint8_t altIndex)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    for (const auto &config : iter->second.configs) {
        for (const auto &interface : config.interfaces) {
            if (interface.id == interfaceId) {
                return altIndex == interface.altSetting ? VR_OK : VR_OK;
            }
        }
    }
    return VR_FAIL;
}

int32_t VirtualDeviceStore::GetSpeed(uint8_t busNum, uint8_t devAddr, uint8_t &speed)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    speed = VUSB_VALUE_e2; // high speed
    return VR_OK;
}

int32_t VirtualDeviceStore::GetInterfaceActiveStatus(
    uint8_t busNum, uint8_t devAddr, uint8_t interfaceId, bool &unactivated)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    unactivated = (iter->second.claimedInterface != interfaceId);
    return VR_OK;
}

int32_t VirtualDeviceStore::GetFileDescriptor(uint8_t busNum, uint8_t devAddr, int &fd)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    if (!iter->second.opened) {
        return VR_FAIL;
    }
    int nullFd = dup(STDOUT_FILENO);
    if (nullFd < 0) {
        nullFd = open("/dev/null", O_RDWR);
    }
    if (nullFd < 0) {
        return VR_FAIL;
    }
    fd = nullFd;
    return VR_OK;
}

int32_t VirtualDeviceStore::ReadLocked(
    VirtualDevice &device, uint8_t endpointAddress, int32_t length, std::vector<uint8_t> &data)
{
    if (!device.present) {
        return VR_NO_DEVICE;
    }
    if (!device.opened) {
        return VR_NO_DEVICE;
    }
    if (device.interfaceStalled) {
        return VR_FAIL;
    }
    auto iter = device.endpointIn.find(endpointAddress);
    if (iter == device.endpointIn.end() || iter->second.empty()) {
        data.clear();
        return VR_TIMEOUT;
    }
    size_t want = length < 0 ? iter->second.size() : static_cast<size_t>(length);
    size_t count = std::min(want, iter->second.size());
    data.assign(iter->second.begin(), iter->second.begin() + static_cast<std::ptrdiff_t>(count));
    iter->second.erase(iter->second.begin(), iter->second.begin() + static_cast<std::ptrdiff_t>(count));
    return VR_OK;
}

int32_t VirtualDeviceStore::ReadEndpoint(
    uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress, int32_t timeout, std::vector<uint8_t> &data)
{
    (void)timeout;
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    return ReadLocked(iter->second, endpointAddress, -1, data);
}

int32_t VirtualDeviceStore::ReadEndpointWithLength(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress,
    int32_t timeout, int32_t length, std::vector<uint8_t> &data)
{
    (void)timeout;
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    return ReadLocked(iter->second, endpointAddress, length, data);
}

int32_t VirtualDeviceStore::WriteEndpoint(
    uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    VirtualDevice &device = iter->second;
    if (!device.opened) {
        return VR_NO_DEVICE;
    }
    if (device.interfaceStalled) {
        return VR_FAIL;
    }
    auto &fifo = device.endpointOut[endpointAddress];
    if (fifo.size() + data.size() > DEFAULT_FIFO_LIMIT) {
        return VR_FAIL;
    }
    fifo.insert(fifo.end(), data.begin(), data.end());
    return VR_OK;
}

int32_t VirtualDeviceStore::ControlTransfer(uint8_t busNum, uint8_t devAddr, uint8_t requestType, uint8_t request,
    uint16_t value, uint16_t index, uint16_t length, std::vector<uint8_t> &data, bool isRead)
{
    (void)index;
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return VR_NO_DEVICE;
    }
    VirtualDevice &device = iter->second;
    if (device.controlStalled) {
        return VR_FAIL;
    }
    const uint8_t type = requestType & VUSB_HEX_60;
    if (type == USB_REQUEST_TYPE_STANDARD) {
        return HandleStandardRequest(device, request, value, length, data);
    }
    if (type == USB_REQUEST_TYPE_CLASS || type == USB_REQUEST_TYPE_VENDOR) {
        return HandleClassRequest(device, isRead, length, data);
    }
    return VR_FAIL;
}

int32_t VirtualDeviceStore::HandleGetDescriptor(VirtualDevice &device, uint16_t value, uint16_t length,
    std::vector<uint8_t> &data)
{
    const uint8_t descType = static_cast<uint8_t>((value >> VUSB_VALUE_e8) & VUSB_HEX_FF);
    if (descType == USB_DT_DEVICE) {
        data = Truncate(BuildDeviceDescriptor(device), length);
        return VR_OK;
    }
    if (descType == USB_DT_CONFIG) {
        std::vector<uint8_t> raw = BuildRawDescriptor(device);
        if (raw.size() > VUSB_VALUE_e18) {
            raw.erase(raw.begin(), raw.begin() + VUSB_VALUE_e18);
        }
        data = Truncate(raw, length);
        return VR_OK;
    }
    if (descType == USB_DT_STRING) {
        const uint8_t strIndex = static_cast<uint8_t>(value & VUSB_HEX_FF);
        if (strIndex > MAX_DEVICE_STRING_INDEX) {
            return VR_FAIL;
        }
        data = Truncate(BuildStringDescriptor(device, strIndex), length);
        return VR_OK;
    }
    return VR_FAIL;
}

int32_t VirtualDeviceStore::HandleStandardRequest(VirtualDevice &device, uint8_t request, uint16_t value,
    uint16_t length, std::vector<uint8_t> &data)
{
    switch (request) {
        case USB_REQUEST_GET_DESCRIPTOR:
            return HandleGetDescriptor(device, value, length, data);
        case USB_REQUEST_GET_CONFIGURATION:
            data.push_back(device.activeConfig);
            return VR_OK;
        case USB_REQUEST_SET_CONFIGURATION:
            device.activeConfig = static_cast<uint8_t>(value & VUSB_HEX_FF);
            return VR_OK;
        case USB_REQUEST_GET_STATUS:
            data.assign(VUSB_VALUE_e2, 0);
            return VR_OK;
        case USB_REQUEST_GET_INTERFACE:
            data.push_back(0);
            return VR_OK;
        case USB_REQUEST_SET_INTERFACE:
            return VR_OK;
        case USB_REQUEST_SET_ADDRESS:
            device.devAddr = static_cast<uint8_t>(value & VUSB_HEX_7F);
            return VR_OK;
        case USB_REQUEST_CLEAR_FEATURE:
            device.interfaceStalled = false;
            device.controlStalled = false;
            return VR_OK;
        case USB_REQUEST_SET_FEATURE:
            device.interfaceStalled = true;
            return VR_OK;
        default:
            return VR_FAIL;
    }
}

int32_t VirtualDeviceStore::HandleClassRequest(VirtualDevice &device, bool isRead, uint16_t length,
    std::vector<uint8_t> &data)
{
    if (!isRead) {
        device.endpointOut[0] = data;
        return VR_OK;
    }
    std::vector<uint8_t> response;
    auto iter = device.endpointIn.find(0);
    if (iter != device.endpointIn.end()) {
        response = iter->second;
    }
    data = Truncate(response, length);
    return VR_OK;
}

void VirtualDeviceStore::FeedIn(
    uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return;
    }
    auto &fifo = iter->second.endpointIn[endpointAddress];
    fifo.insert(fifo.end(), data.begin(), data.end());
}

std::vector<uint8_t> VirtualDeviceStore::DrainOut(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return {};
    }
    auto fifoIter = iter->second.endpointOut.find(endpointAddress);
    if (fifoIter == iter->second.endpointOut.end()) {
        return {};
    }
    std::vector<uint8_t> result = fifoIter->second;
    fifoIter->second.clear();
    return result;
}

void VirtualDeviceStore::SetStall(uint8_t busNum, uint8_t devAddr, bool stalled)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return;
    }
    iter->second.interfaceStalled = stalled;
}

void VirtualDeviceStore::SetControlResponse(
    uint8_t busNum, uint8_t devAddr, uint16_t request, const std::vector<uint8_t> &data)
{
    (void)request;
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = devices_.find(Key(busNum, devAddr));
    if (iter == devices_.end()) {
        return;
    }
    iter->second.endpointIn[0] = data;
}

void VirtualDeviceStore::AddFault(const FaultRule &rule)
{
    std::lock_guard<std::mutex> lock(mutex_);
    faults_.push_back(rule);
}

void VirtualDeviceStore::ClearFaults()
{
    std::lock_guard<std::mutex> lock(mutex_);
    faults_.clear();
}

int32_t VirtualDeviceStore::ConsumeFault(const std::string &method)
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto iter = faults_.begin(); iter != faults_.end();) {
        if (iter->method == method && iter->times != 0) {
            int32_t ret = iter->retCode;
            if (iter->times > 0) {
                iter->times--;
            }
            if (iter->times == 0) {
                faults_.erase(iter);
            }
            return ret;
        }
        ++iter;
    }
    return NO_FAULT;
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
