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

#ifndef VIRTUAL_USB_BUS_H
#define VIRTUAL_USB_BUS_H

#include <memory>
#include <string>
#include <vector>

#include "fake_usb_hdi.h"
#include "virtual_device.h"
#include "virtual_device_store.h"
#include "vusb_test_constants.h"

namespace OHOS {
namespace USB {
namespace Virtual {
/**
 * @brief Aggregates the virtual USB devices and the five HDI fakes used to
 * replace the real HDI proxies in a device-free test process.
 */
class VirtualUsbBus {
public:
    VirtualUsbBus();
    ~VirtualUsbBus();

    void Install();
    void Uninstall();

    bool Attach(const VirtualDevice &device);
    bool Detach(uint8_t busNum, uint8_t devAddr);
    void Reset();
    size_t DeviceCount();

    void FeedIn(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress, const std::vector<uint8_t> &data);
    std::vector<uint8_t> DrainOut(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress);
    void SetStall(uint8_t busNum, uint8_t devAddr, bool stalled);
    void SetControlResponse(uint8_t busNum, uint8_t devAddr, uint16_t request, const std::vector<uint8_t> &data);

    void AddFault(const std::string &method, int32_t retCode, int32_t times = -1);
    void ClearFaults();

    void AddPort(int32_t portId, int32_t supportedModes, int32_t powerRole = VUSB_VALUE_e2,
        int32_t dataRole = VUSB_VALUE_e2, int32_t mode = VUSB_VALUE_e2);
    void AddSerialPort(int32_t portId, uint16_t vid, uint16_t pid, const std::string &serialNumber);
    void ClearPorts();

    std::shared_ptr<VirtualDeviceStore> Store()
    {
        return store_;
    }
    sptr<FakeUsbHostInterface> Host()
    {
        return host_;
    }
    sptr<FakeUsbDeviceInterface> Device()
    {
        return device_;
    }
    sptr<FakeUsbPortInterface> Port()
    {
        return port_;
    }
    sptr<FakeSerialInterface> Serial()
    {
        return serial_;
    }

private:
    void OnDeviceEvent(int32_t status, uint8_t busNum, uint8_t devAddr);

    std::shared_ptr<VirtualDeviceStore> store_;
    sptr<FakeUsbHostInterface> host_;
    sptr<FakeUsbDeviceInterface> device_;
    sptr<FakeUsbPortInterface> port_;
    sptr<FakeSerialInterface> serial_;
    bool installed_ = false;
};
} // namespace Virtual
} // namespace USB
} // namespace OHOS

#endif // VIRTUAL_USB_BUS_H
