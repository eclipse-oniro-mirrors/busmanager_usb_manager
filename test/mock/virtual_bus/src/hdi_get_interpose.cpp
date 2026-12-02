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

#include <string>

#include "hdi_mock_registry.h"

namespace OHOS {
namespace USB {
namespace Virtual {
namespace {
sptr<HDI::Usb::V2_0::IUsbHostInterface> g_mockHost;
sptr<HDI::Usb::V2_0::IUsbDeviceInterface> g_mockDevice;
sptr<HDI::Usb::V2_0::IUsbPortInterface> g_mockPort;
sptr<OHOS::HDI::Usb::Serial::V1_0::ISerialInterface> g_mockSerial;
sptr<HDI::Usb::V1_2::IUsbInterface> g_mockLegacy;
} // namespace

void InstallMockHost(const sptr<HDI::Usb::V2_0::IUsbHostInterface> &host)
{
    g_mockHost = host;
}

void InstallMockDevice(const sptr<HDI::Usb::V2_0::IUsbDeviceInterface> &device)
{
    g_mockDevice = device;
}

void InstallMockPort(const sptr<HDI::Usb::V2_0::IUsbPortInterface> &port)
{
    g_mockPort = port;
}

void InstallMockSerial(const sptr<OHOS::HDI::Usb::Serial::V1_0::ISerialInterface> &serial)
{
    g_mockSerial = serial;
}

void InstallMockLegacy(const sptr<HDI::Usb::V1_2::IUsbInterface> &legacy)
{
    g_mockLegacy = legacy;
}

void ResetMockHdi()
{
    g_mockHost = nullptr;
    g_mockDevice = nullptr;
    g_mockPort = nullptr;
    g_mockSerial = nullptr;
    g_mockLegacy = nullptr;
}

sptr<HDI::Usb::V2_0::IUsbHostInterface> GetMockHost()
{
    return g_mockHost;
}

sptr<HDI::Usb::V2_0::IUsbDeviceInterface> GetMockDevice()
{
    return g_mockDevice;
}

sptr<HDI::Usb::V2_0::IUsbPortInterface> GetMockPort()
{
    return g_mockPort;
}

sptr<OHOS::HDI::Usb::Serial::V1_0::ISerialInterface> GetMockSerial()
{
    return g_mockSerial;
}

sptr<HDI::Usb::V1_2::IUsbInterface> GetMockLegacy()
{
    return g_mockLegacy;
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS

namespace OHOS {
namespace HDI {
namespace Usb {
namespace V2_0 {
sptr<IUsbHostInterface> IUsbHostInterface::Get(bool isStub)
{
    return IUsbHostInterface::Get("usb_host_interface_service", isStub);
}

sptr<IUsbHostInterface> IUsbHostInterface::Get(const std::string &serviceName, bool isStub)
{
    (void)serviceName;
    (void)isStub;
    return OHOS::USB::Virtual::GetMockHost();
}

sptr<IUsbDeviceInterface> IUsbDeviceInterface::Get(bool isStub)
{
    return IUsbDeviceInterface::Get("usb_device_interface_service", isStub);
}

sptr<IUsbDeviceInterface> IUsbDeviceInterface::Get(const std::string &serviceName, bool isStub)
{
    (void)serviceName;
    (void)isStub;
    return OHOS::USB::Virtual::GetMockDevice();
}

sptr<IUsbPortInterface> IUsbPortInterface::Get(bool isStub)
{
    return IUsbPortInterface::Get("usb_port_interface_service", isStub);
}

sptr<IUsbPortInterface> IUsbPortInterface::Get(const std::string &serviceName, bool isStub)
{
    (void)serviceName;
    (void)isStub;
    return OHOS::USB::Virtual::GetMockPort();
}
} // namespace V2_0

namespace V1_2 {
sptr<IUsbInterface> IUsbInterface::Get(bool isStub)
{
    return IUsbInterface::Get("usb_interface_service", isStub);
}

sptr<IUsbInterface> IUsbInterface::Get(const std::string &serviceName, bool isStub)
{
    (void)serviceName;
    (void)isStub;
    return OHOS::USB::Virtual::GetMockLegacy();
}
} // namespace V1_2
} // namespace Usb
} // namespace HDI

namespace HDI {
namespace Usb {
namespace Serial {
namespace V1_0 {
sptr<ISerialInterface> ISerialInterface::Get(bool isStub)
{
    return ISerialInterface::Get("serial_interface_service", isStub);
}

sptr<ISerialInterface> ISerialInterface::Get(const std::string &serviceName, bool isStub)
{
    (void)serviceName;
    (void)isStub;
    return OHOS::USB::Virtual::GetMockSerial();
}
} // namespace V1_0
} // namespace Serial
} // namespace Usb
} // namespace HDI
} // namespace OHOS
