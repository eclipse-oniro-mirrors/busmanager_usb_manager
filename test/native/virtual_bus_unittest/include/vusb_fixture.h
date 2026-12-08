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

#ifndef VUSB_FIXTURE_H
#define VUSB_FIXTURE_H

#include <gtest/gtest.h>

#include <memory>
#include <utility>
#include <vector>

#include "usb_service.h"
#include "virtual_usb_bus.h"
#include "vusb_test_constants.h"

namespace OHOS {
namespace USB {
namespace Virtual {
class VirtualBusTest : public testing::Test {
protected:
    void SetUp() override;
    void TearDown() override;

    bool AttachDevice(const VirtualDevice &device);
    void PrepareDevNode(uint8_t busNum, uint8_t devAddr);
    bool OpenDevice(uint8_t busNum, uint8_t devAddr);
    bool ClaimInterface(uint8_t busNum, uint8_t devAddr, uint8_t interfaceId);
    USBEndpoint MakeEndpoint(uint8_t interfaceId, uint8_t address, uint32_t attributes = VUSB_HEX_02,
        int32_t maxPacketSize = VUSB_VALUE_e512);
    UsbDevice GetDevice(uint8_t busNum, uint8_t devAddr);
    // Local IRemoteObject used where the service registers a death recipient on the caller.
    sptr<IRemoteObject> MakeRemoteObject();

    sptr<UsbService> service_ = nullptr;
    std::shared_ptr<VirtualUsbBus> bus_ = nullptr;

private:
    std::vector<std::pair<uint8_t, uint8_t>> attachedDevices_;
};
} // namespace Virtual
} // namespace USB
} // namespace OHOS

#endif // VUSB_FIXTURE_H
