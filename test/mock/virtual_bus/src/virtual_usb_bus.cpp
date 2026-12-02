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

#include "virtual_usb_bus.h"

#include "hdi_mock_registry.h"

namespace OHOS {
namespace USB {
namespace Virtual {
VirtualUsbBus::VirtualUsbBus()
{
    store_ = std::make_shared<VirtualDeviceStore>();
    host_ = new FakeUsbHostInterface(store_);
    device_ = new FakeUsbDeviceInterface(store_);
    port_ = new FakeUsbPortInterface(store_);
    serial_ = new FakeSerialInterface();
    store_->SetEventCallback([this](int32_t status, uint8_t busNum, uint8_t devAddr) {
        OnDeviceEvent(status, busNum, devAddr);
    });
}

VirtualUsbBus::~VirtualUsbBus()
{
    Uninstall();
}

void VirtualUsbBus::Install()
{
    if (installed_) {
        return;
    }
    InstallMockHost(host_);
    InstallMockDevice(device_);
    InstallMockPort(port_);
    InstallMockSerial(serial_);
    installed_ = true;
}

void VirtualUsbBus::Uninstall()
{
    if (!installed_) {
        return;
    }
    ResetMockHdi();
    installed_ = false;
}

void VirtualUsbBus::OnDeviceEvent(int32_t status, uint8_t busNum, uint8_t devAddr)
{
    auto subscriber = host_->GetSubscriber();
    if (subscriber != nullptr) {
        OHOS::HDI::Usb::V2_0::USBDeviceInfo info {status, busNum, devAddr};
        subscriber->DeviceEvent(info);
    }
    auto deviceSubscriber = device_->GetSubscriber();
    if (deviceSubscriber != nullptr && status != ACT_DEVUP && status != ACT_DEVDOWN) {
        OHOS::HDI::Usb::V2_0::USBDeviceInfo info {status, busNum, devAddr};
        deviceSubscriber->DeviceEvent(info);
    }
}

bool VirtualUsbBus::Attach(const VirtualDevice &device)
{
    return store_->Attach(device);
}

bool VirtualUsbBus::Detach(uint8_t busNum, uint8_t devAddr)
{
    return store_->Detach(busNum, devAddr);
}

void VirtualUsbBus::Reset()
{
    store_->Reset();
}

size_t VirtualUsbBus::DeviceCount()
{
    return store_->Count();
}

void VirtualUsbBus::FeedIn(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress, const std::vector<uint8_t> &data)
{
    store_->FeedIn(busNum, devAddr, endpointAddress, data);
}

std::vector<uint8_t> VirtualUsbBus::DrainOut(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress)
{
    return store_->DrainOut(busNum, devAddr, endpointAddress);
}

void VirtualUsbBus::SetStall(uint8_t busNum, uint8_t devAddr, bool stalled)
{
    store_->SetStall(busNum, devAddr, stalled);
}

void VirtualUsbBus::SetControlResponse(
    uint8_t busNum, uint8_t devAddr, uint16_t request, const std::vector<uint8_t> &data)
{
    store_->SetControlResponse(busNum, devAddr, request, data);
}

void VirtualUsbBus::AddFault(const std::string &method, int32_t retCode, int32_t times)
{
    FaultRule rule;
    rule.method = method;
    rule.retCode = retCode;
    rule.times = times;
    store_->AddFault(rule);
}

void VirtualUsbBus::ClearFaults()
{
    store_->ClearFaults();
}

void VirtualUsbBus::AddPort(int32_t portId, int32_t supportedModes, int32_t powerRole, int32_t dataRole, int32_t mode)
{
    OHOS::HDI::Usb::V2_0::UsbPort port;
    port.id = portId;
    port.supportedModes = supportedModes;
    port.usbPortStatus.currentPowerRole = powerRole;
    port.usbPortStatus.currentDataRole = dataRole;
    port.usbPortStatus.currentMode = mode;
    port_->AddPort(port);
}

void VirtualUsbBus::AddSerialPort(int32_t portId, uint16_t vid, uint16_t pid, const std::string &serialNumber)
{
    OHOS::HDI::Usb::Serial::V1_0::SerialPort port;
    port.portId = portId;
    port.deviceInfo.vid = vid;
    port.deviceInfo.pid = pid;
    port.deviceInfo.serialNum = serialNumber;
    port.deviceInfo.busNum = 1;
    port.deviceInfo.devAddr = VUSB_VALUE_e2;
    serial_->AddPort(port);
}

void VirtualUsbBus::ClearPorts()
{
    port_->ClearPorts();
    serial_->ClearPorts();
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
