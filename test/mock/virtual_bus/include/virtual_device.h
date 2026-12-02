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

#ifndef VIRTUAL_DEVICE_H
#define VIRTUAL_DEVICE_H

#include "vusb_test_constants.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace OHOS {
namespace USB {
namespace Virtual {
constexpr uint8_t USB_DT_DEVICE = VUSB_HEX_01;
constexpr uint8_t USB_DT_CONFIG = VUSB_HEX_02;
constexpr uint8_t USB_DT_STRING = VUSB_HEX_03;
constexpr uint8_t USB_DT_INTERFACE = VUSB_HEX_04;
constexpr uint8_t USB_DT_ENDPOINT = VUSB_HEX_05;
constexpr uint8_t USB_ENDPOINT_XFER_CONTROL = VUSB_HEX_00;
constexpr uint8_t USB_ENDPOINT_XFER_ISOC = VUSB_HEX_01;
constexpr uint8_t USB_ENDPOINT_XFER_BULK = VUSB_HEX_02;
constexpr uint8_t USB_ENDPOINT_XFER_INT = VUSB_HEX_03;
constexpr uint8_t USB_DIR_IN = VUSB_HEX_80;
constexpr uint8_t USB_DEVICE_CLASS_HUB = VUSB_HEX_09;

struct VirtualEndpoint {
    uint8_t address = VUSB_HEX_81;
    uint8_t attributes = USB_ENDPOINT_XFER_BULK;
    uint16_t maxPacketSize = VUSB_VALUE_e512;
    uint8_t interval = 0;
};

struct VirtualInterface {
    uint8_t id = 0;
    uint8_t altSetting = 0;
    uint8_t deviceClass = 0;
    uint8_t subClass = 0;
    uint8_t protocol = 0;
    uint8_t iInterface = 0;
    std::vector<VirtualEndpoint> endpoints;
};

struct VirtualConfig {
    uint8_t id = 1;
    uint8_t attributes = VUSB_HEX_80;
    uint8_t maxPower = VUSB_VALUE_e50;
    uint8_t iConfiguration = 0;
    std::vector<VirtualInterface> interfaces;
};

struct VirtualDevice {
    uint8_t busNum = 1;
    uint8_t devAddr = VUSB_VALUE_e2;
    uint16_t bcdUSB = VUSB_HEX_0200;
    uint16_t idVendor = VUSB_HEX_1234;
    uint16_t idProduct = VUSB_HEX_5678;
    uint16_t bcdDevice = VUSB_HEX_0100;
    uint8_t deviceClass = 0;
    uint8_t deviceSubClass = 0;
    uint8_t deviceProtocol = 0;
    uint8_t maxPacketSize0 = VUSB_VALUE_e64;
    uint8_t iManufacturer = 0;
    uint8_t iProduct = 0;
    uint8_t iSerialNumber = 0;
    std::vector<VirtualConfig> configs;
    std::map<uint8_t, std::string> strings;
    // When non-empty this raw descriptor set is returned verbatim (malformed cases).
    std::vector<uint8_t> rawDescriptorOverride;

    // Runtime state owned by the virtual bus.
    bool present = false;
    bool opened = false;
    int32_t openCount = 0;
    uint8_t activeConfig = 1;
    std::map<uint16_t, std::vector<uint8_t>> endpointIn;
    std::map<uint16_t, std::vector<uint8_t>> endpointOut;
    uint8_t claimedInterface = VUSB_HEX_FF;
    bool interfaceStalled = false;
    bool controlStalled = false;
    bool failOpen = false;
    bool failClaim = false;
};

std::vector<uint8_t> BuildDeviceDescriptor(const VirtualDevice &device);
std::vector<uint8_t> BuildConfigDescriptor(const VirtualDevice &device, const VirtualConfig &config);
std::vector<uint8_t> BuildRawDescriptor(const VirtualDevice &device);
std::vector<uint8_t> BuildStringDescriptor(const VirtualDevice &device, uint8_t index);
std::string EndpointKey(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress);

VirtualDevice CreateHidKeyboard(uint8_t busNum = 1, uint8_t devAddr = VUSB_VALUE_e2);
VirtualDevice CreateMassStorage(uint8_t busNum = 1, uint8_t devAddr = VUSB_VALUE_e2);
VirtualDevice CreateHub(uint8_t busNum = 1, uint8_t devAddr = VUSB_VALUE_e2);
VirtualDevice CreateCdcAcm(uint8_t busNum = 1, uint8_t devAddr = VUSB_VALUE_e2);
VirtualDevice CreateComposite(uint8_t busNum = 1, uint8_t devAddr = VUSB_VALUE_e2);
VirtualDevice CreateMultiConfig(uint8_t busNum = 1, uint8_t devAddr = VUSB_VALUE_e2);
VirtualDevice CreateVendorSpecific(uint8_t busNum = 1, uint8_t devAddr = VUSB_VALUE_e2);

} // namespace Virtual
} // namespace USB
} // namespace OHOS

#endif // VIRTUAL_DEVICE_H
