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

#ifndef HDI_MOCK_REGISTRY_H
#define HDI_MOCK_REGISTRY_H

#include "v1_0/iserial_interface.h"
#include "v1_2/iusb_interface.h"
#include "v2_0/iusb_device_interface.h"
#include "v2_0/iusb_host_interface.h"
#include "v2_0/iusb_port_interface.h"

namespace OHOS {
namespace USB {
namespace Virtual {
/**
 * Fakes installed by the virtual bus. The test binary also defines the HDI
 * static Get() functions, so the production service code obtains these fakes
 * without any production-side injection hook.
 */
void InstallMockHost(const sptr<HDI::Usb::V2_0::IUsbHostInterface> &host);
void InstallMockDevice(const sptr<HDI::Usb::V2_0::IUsbDeviceInterface> &device);
void InstallMockPort(const sptr<HDI::Usb::V2_0::IUsbPortInterface> &port);
void InstallMockSerial(const sptr<OHOS::HDI::Usb::Serial::V1_0::ISerialInterface> &serial);
void InstallMockLegacy(const sptr<HDI::Usb::V1_2::IUsbInterface> &legacy);
void ResetMockHdi();

sptr<HDI::Usb::V2_0::IUsbHostInterface> GetMockHost();
sptr<HDI::Usb::V2_0::IUsbDeviceInterface> GetMockDevice();
sptr<HDI::Usb::V2_0::IUsbPortInterface> GetMockPort();
sptr<OHOS::HDI::Usb::Serial::V1_0::ISerialInterface> GetMockSerial();
sptr<HDI::Usb::V1_2::IUsbInterface> GetMockLegacy();
} // namespace Virtual
} // namespace USB
} // namespace OHOS

#endif // HDI_MOCK_REGISTRY_H
