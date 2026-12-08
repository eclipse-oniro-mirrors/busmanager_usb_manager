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

#include "virtual_device.h"

#include "vusb_test_constants.h"
#include <algorithm>

namespace OHOS {
namespace USB {
namespace Virtual {
namespace {
void PushLe16(std::vector<uint8_t> &buffer, uint16_t value)
{
    buffer.push_back(static_cast<uint8_t>(value & VUSB_HEX_FF));
    buffer.push_back(static_cast<uint8_t>((value >> VUSB_VALUE_e8) & VUSB_HEX_FF));
}

void PushUtf16Le(std::vector<uint8_t> &buffer, const std::string &utf8)
{
    // Minimal UTF-8 -> UTF-16LE conversion supporting ASCII/BMP code points.
    size_t i = 0;
    while (i < utf8.size()) {
        uint32_t code = 0;
        uint8_t c = static_cast<uint8_t>(utf8[i]);
        if (c < VUSB_HEX_80) {
            code = c;
            i += 1;
        } else if ((c & VUSB_HEX_E0) == VUSB_HEX_C0 && i + 1 < utf8.size()) {
            code = ((c & VUSB_HEX_1F) << VUSB_VALUE_e6) | (static_cast<uint8_t>(utf8[i + 1]) & VUSB_HEX_3F);
            i += VUSB_VALUE_e2;
        } else if ((c & VUSB_HEX_F0) == VUSB_HEX_E0 && i + VUSB_VALUE_e2 < utf8.size()) {
            code = ((c & VUSB_HEX_0F) << VUSB_VALUE_e12) |
                ((static_cast<uint8_t>(utf8[i + 1]) & VUSB_HEX_3F) << VUSB_VALUE_e6) |
                (static_cast<uint8_t>(utf8[i + VUSB_VALUE_e2]) & VUSB_HEX_3F);
            i += VUSB_VALUE_e3;
        } else if ((c & VUSB_HEX_F8) == VUSB_HEX_F0 && i + VUSB_VALUE_e3 < utf8.size()) {
            code = ((c & VUSB_HEX_07) << VUSB_VALUE_e18) |
                ((static_cast<uint8_t>(utf8[i + 1]) & VUSB_HEX_3F) << VUSB_VALUE_e12) |
                ((static_cast<uint8_t>(utf8[i + VUSB_VALUE_e2]) & VUSB_HEX_3F) << VUSB_VALUE_e6) |
                (static_cast<uint8_t>(utf8[i + VUSB_VALUE_e3]) & VUSB_HEX_3F);
            i += VUSB_VALUE_e4;
        } else {
            code = VUSB_HEX_FFFD;
            i += 1;
        }
        if (code <= VUSB_HEX_FFFF) {
            buffer.push_back(static_cast<uint8_t>(code & VUSB_HEX_FF));
            buffer.push_back(static_cast<uint8_t>((code >> VUSB_VALUE_e8) & VUSB_HEX_FF));
        } else {
            code -= VUSB_HEX_10000;
            uint16_t high = static_cast<uint16_t>(VUSB_UTF16_SURROGATE_BASE + (code >> VUSB_VALUE_e10));
            uint16_t low = static_cast<uint16_t>(VUSB_HEX_DC00 + (code & VUSB_HEX_3FF));
            buffer.push_back(static_cast<uint8_t>(high & VUSB_HEX_FF));
            buffer.push_back(static_cast<uint8_t>((high >> VUSB_VALUE_e8) & VUSB_HEX_FF));
            buffer.push_back(static_cast<uint8_t>(low & VUSB_HEX_FF));
            buffer.push_back(static_cast<uint8_t>((low >> VUSB_VALUE_e8) & VUSB_HEX_FF));
        }
    }
}

VirtualInterface MakeInterface(uint8_t id, uint8_t deviceClass, uint8_t subClass, uint8_t protocol,
    std::vector<VirtualEndpoint> endpoints, uint8_t iInterface = 0)
{
    VirtualInterface interface;
    interface.id = id;
    interface.deviceClass = deviceClass;
    interface.subClass = subClass;
    interface.protocol = protocol;
    interface.iInterface = iInterface;
    interface.endpoints = std::move(endpoints);
    return interface;
}

VirtualEndpoint MakeEndpoint(uint8_t address, uint8_t attributes, uint16_t maxPacketSize, uint8_t interval = 0)
{
    VirtualEndpoint endpoint;
    endpoint.address = address;
    endpoint.attributes = attributes;
    endpoint.maxPacketSize = maxPacketSize;
    endpoint.interval = interval;
    return endpoint;
}

void SetCommonStrings(VirtualDevice &device, const std::string &product)
{
    device.iManufacturer = 1;
    device.iProduct = VUSB_VALUE_e2;
    device.iSerialNumber = VUSB_VALUE_e3;
    device.strings[1] = "OHOS";
    device.strings[VUSB_VALUE_e2] = product;
    device.strings[VUSB_VALUE_e3] = "SN-VIRTUAL-0001";
}
} // namespace

std::string EndpointKey(uint8_t busNum, uint8_t devAddr, uint8_t endpointAddress)
{
    return std::to_string(busNum) + "-" + std::to_string(devAddr) + "-" + std::to_string(endpointAddress);
}

std::vector<uint8_t> BuildDeviceDescriptor(const VirtualDevice &device)
{
    std::vector<uint8_t> buffer;
    buffer.push_back(VUSB_VALUE_e18);
    buffer.push_back(USB_DT_DEVICE);
    PushLe16(buffer, device.bcdUSB);
    buffer.push_back(device.deviceClass);
    buffer.push_back(device.deviceSubClass);
    buffer.push_back(device.deviceProtocol);
    buffer.push_back(device.maxPacketSize0);
    PushLe16(buffer, device.idVendor);
    PushLe16(buffer, device.idProduct);
    PushLe16(buffer, device.bcdDevice);
    buffer.push_back(device.iManufacturer);
    buffer.push_back(device.iProduct);
    buffer.push_back(device.iSerialNumber);
    buffer.push_back(static_cast<uint8_t>(device.configs.size()));
    return buffer;
}

std::vector<uint8_t> BuildConfigDescriptor(const VirtualDevice &device, const VirtualConfig &config)
{
    (void)device;
    std::vector<uint8_t> body;
    uint8_t totalInterfaces = static_cast<uint8_t>(config.interfaces.size());
    uint16_t totalLength = VUSB_VALUE_e9;
    for (const auto &interface : config.interfaces) {
        totalLength += VUSB_VALUE_e9;
        totalLength += static_cast<uint16_t>(interface.endpoints.size() * VUSB_VALUE_e7);
    }

    body.push_back(VUSB_VALUE_e9);
    body.push_back(USB_DT_CONFIG);
    PushLe16(body, totalLength);
    body.push_back(totalInterfaces);
    body.push_back(config.id);
    body.push_back(config.iConfiguration);
    body.push_back(config.attributes);
    body.push_back(config.maxPower);

    for (const auto &interface : config.interfaces) {
        body.push_back(VUSB_VALUE_e9);
        body.push_back(USB_DT_INTERFACE);
        body.push_back(interface.id);
        body.push_back(interface.altSetting);
        body.push_back(static_cast<uint8_t>(interface.endpoints.size()));
        body.push_back(interface.deviceClass);
        body.push_back(interface.subClass);
        body.push_back(interface.protocol);
        body.push_back(interface.iInterface);
        for (const auto &endpoint : interface.endpoints) {
            body.push_back(VUSB_VALUE_e7);
            body.push_back(USB_DT_ENDPOINT);
            body.push_back(endpoint.address);
            body.push_back(endpoint.attributes);
            PushLe16(body, endpoint.maxPacketSize);
            body.push_back(endpoint.interval);
        }
    }
    return body;
}

std::vector<uint8_t> BuildRawDescriptor(const VirtualDevice &device)
{
    if (!device.rawDescriptorOverride.empty()) {
        return device.rawDescriptorOverride;
    }
    std::vector<uint8_t> buffer = BuildDeviceDescriptor(device);
    for (const auto &config : device.configs) {
        std::vector<uint8_t> configBuffer = BuildConfigDescriptor(device, config);
        buffer.insert(buffer.end(), configBuffer.begin(), configBuffer.end());
    }
    return buffer;
}

std::vector<uint8_t> BuildStringDescriptor(const VirtualDevice &device, uint8_t index)
{
    std::vector<uint8_t> buffer;
    if (index == 0) {
        buffer.push_back(VUSB_VALUE_e4);
        buffer.push_back(USB_DT_STRING);
        PushLe16(buffer, VUSB_HEX_0409);
        return buffer;
    }
    auto iter = device.strings.find(index);
    if (iter == device.strings.end()) {
        buffer.push_back(VUSB_VALUE_e2);
        buffer.push_back(USB_DT_STRING);
        return buffer;
    }
    std::vector<uint8_t> utf16;
    PushUtf16Le(utf16, iter->second);
    size_t total = VUSB_VALUE_e2 + utf16.size();
    if (total > VUSB_VALUE_e255) {
        total = VUSB_VALUE_e255;
        utf16.resize(total - VUSB_VALUE_e2);
    }
    buffer.push_back(static_cast<uint8_t>(total));
    buffer.push_back(USB_DT_STRING);
    buffer.insert(buffer.end(), utf16.begin(), utf16.end());
    return buffer;
}

VirtualDevice CreateHidKeyboard(uint8_t busNum, uint8_t devAddr)
{
    VirtualDevice device;
    device.busNum = busNum;
    device.devAddr = devAddr;
    device.idVendor = VUSB_HEX_046D;
    device.idProduct = VUSB_HEX_C31C;
    device.deviceClass = VUSB_HEX_00;
    SetCommonStrings(device, "Virtual HID Keyboard");

    VirtualConfig config;
    config.id = 1;
    config.interfaces.push_back(MakeInterface(0, VUSB_HEX_03, VUSB_HEX_01, VUSB_HEX_01,
        {MakeEndpoint(VUSB_HID_IN_ENDPOINT, USB_ENDPOINT_XFER_INT, VUSB_VALUE_e8, VUSB_SHORT_TIMEOUT_MS)}));
    device.configs.push_back(config);
    return device;
}

VirtualDevice CreateMassStorage(uint8_t busNum, uint8_t devAddr)
{
    VirtualDevice device;
    device.busNum = busNum;
    device.devAddr = devAddr;
    device.idVendor = VUSB_HEX_0781;
    device.idProduct = VUSB_HEX_5567;
    device.deviceClass = VUSB_HEX_00;
    SetCommonStrings(device, "Virtual Mass Storage");

    VirtualConfig config;
    config.id = 1;
    config.interfaces.push_back(MakeInterface(0, VUSB_HEX_08, VUSB_HEX_06, VUSB_HEX_50,
        {MakeEndpoint(VUSB_HEX_01, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512),
            MakeEndpoint(VUSB_HEX_82, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512)}));
    device.configs.push_back(config);
    return device;
}

VirtualDevice CreateHub(uint8_t busNum, uint8_t devAddr)
{
    VirtualDevice device;
    device.busNum = busNum;
    device.devAddr = devAddr;
    device.idVendor = VUSB_HEX_1D6B;
    device.idProduct = VUSB_HEX_0104;
    device.deviceClass = USB_DEVICE_CLASS_HUB;
    device.maxPacketSize0 = VUSB_VALUE_e64;
    SetCommonStrings(device, "Virtual USB Hub");

    VirtualConfig config;
    config.id = 1;
    config.maxPower = VUSB_VALUE_e100;
    config.interfaces.push_back(MakeInterface(0, VUSB_HEX_09, VUSB_HEX_00, VUSB_HEX_02,
        {MakeEndpoint(VUSB_HID_IN_ENDPOINT, USB_ENDPOINT_XFER_INT, VUSB_VALUE_e4, VUSB_VALUE_e12)}));
    device.configs.push_back(config);
    return device;
}

VirtualDevice CreateCdcAcm(uint8_t busNum, uint8_t devAddr)
{
    VirtualDevice device;
    device.busNum = busNum;
    device.devAddr = devAddr;
    device.idVendor = VUSB_HEX_1A86;
    device.idProduct = VUSB_HEX_7523;
    device.deviceClass = VUSB_HEX_02;
    SetCommonStrings(device, "Virtual CDC ACM");

    VirtualConfig config;
    config.id = 1;
    config.interfaces.push_back(MakeInterface(0, VUSB_HEX_02, VUSB_HEX_02, VUSB_HEX_01,
        {MakeEndpoint(VUSB_HEX_83, USB_ENDPOINT_XFER_INT, VUSB_VALUE_e16, VUSB_VALUE_e5)}));
    config.interfaces.push_back(MakeInterface(1, VUSB_HEX_0A, VUSB_HEX_00, VUSB_HEX_00,
        {MakeEndpoint(VUSB_HEX_02, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512),
            MakeEndpoint(VUSB_HID_IN_ENDPOINT, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512)}));
    device.configs.push_back(config);
    return device;
}

VirtualDevice CreateComposite(uint8_t busNum, uint8_t devAddr)
{
    VirtualDevice device;
    device.busNum = busNum;
    device.devAddr = devAddr;
    device.idVendor = VUSB_HEX_0BDA;
    device.idProduct = VUSB_HEX_8153;
    device.deviceClass = VUSB_HEX_EF;
    device.deviceSubClass = VUSB_HEX_02;
    device.deviceProtocol = VUSB_HEX_01;
    SetCommonStrings(device, "Virtual Composite");

    VirtualConfig config;
    config.id = 1;
    config.interfaces.push_back(MakeInterface(0, VUSB_HEX_02, VUSB_HEX_0D, VUSB_HEX_00, {}, 0));
    config.interfaces.push_back(MakeInterface(1, VUSB_HEX_0A, VUSB_HEX_00, VUSB_HEX_00,
        {MakeEndpoint(VUSB_HEX_02, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512),
            MakeEndpoint(VUSB_HEX_82, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512)}));
    config.interfaces.push_back(MakeInterface(VUSB_VALUE_e2, VUSB_HEX_03, VUSB_HEX_00, VUSB_HEX_00,
        {MakeEndpoint(VUSB_HEX_84, USB_ENDPOINT_XFER_INT, VUSB_VALUE_e8, VUSB_VALUE_e8)}));
    device.configs.push_back(config);
    return device;
}

VirtualDevice CreateMultiConfig(uint8_t busNum, uint8_t devAddr)
{
    VirtualDevice device;
    device.busNum = busNum;
    device.devAddr = devAddr;
    device.idVendor = VUSB_HEX_18D1;
    device.idProduct = VUSB_HEX_4EE7;
    SetCommonStrings(device, "Virtual Multi Config");

    VirtualConfig config1;
    config1.id = 1;
    config1.interfaces.push_back(MakeInterface(0, VUSB_HEX_08, VUSB_HEX_06, VUSB_HEX_50,
        {MakeEndpoint(VUSB_HEX_01, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512),
            MakeEndpoint(VUSB_HEX_82, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512)}));

    VirtualConfig config2;
    config2.id = VUSB_VALUE_e2;
    config2.interfaces.push_back(MakeInterface(0, VUSB_HEX_FF, VUSB_HEX_00, VUSB_HEX_00,
        {MakeEndpoint(VUSB_HEX_03, USB_ENDPOINT_XFER_BULK, VUSB_MEM_SIZE),
            MakeEndpoint(VUSB_HEX_84, USB_ENDPOINT_XFER_BULK, VUSB_MEM_SIZE)}));
    device.configs.push_back(config1);
    device.configs.push_back(config2);
    return device;
}

VirtualDevice CreateVendorSpecific(uint8_t busNum, uint8_t devAddr)
{
    VirtualDevice device;
    device.busNum = busNum;
    device.devAddr = devAddr;
    device.idVendor = VUSB_HEX_2207;
    device.idProduct = VUSB_HEX_0001;
    device.deviceClass = VUSB_HEX_FF;
    device.deviceSubClass = VUSB_HEX_00;
    device.deviceProtocol = VUSB_HEX_00;
    SetCommonStrings(device, "Virtual Vendor Specific");

    VirtualConfig config;
    config.id = 1;
    config.interfaces.push_back(MakeInterface(0, VUSB_HEX_FF, VUSB_HEX_01, VUSB_HEX_02,
        {MakeEndpoint(VUSB_HEX_01, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512),
            MakeEndpoint(VUSB_HID_IN_ENDPOINT, USB_ENDPOINT_XFER_BULK, VUSB_VALUE_e512)}));
    device.configs.push_back(config);
    return device;
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
