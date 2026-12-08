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

#include <gtest/gtest.h>

#include <vector>

#include "usb_errors.h"
#include "usb_service_subscriber.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;
using namespace OHOS::HDI::Usb::V1_0;

namespace OHOS {
namespace USB {
namespace Virtual {
class SubscriberTest : public VirtualBusTest {};

HWTEST_F(SubscriberTest, Subscriber_DeviceUpDown_001, TestSize.Level1)
{
    UsbServiceSubscriber subscriber;
    USBDeviceInfo upInfo {VUSB_BUS_ZERO, VUSB_DEV_ZERO, 0}; // ACT_DEVUP for bus 0 / dev 0
    EXPECT_EQ(subscriber.DeviceEvent(upInfo), UEC_OK);
    USBDeviceInfo downInfo {VUSB_TEST_BUS_NUM, 0, 0}; // ACT_DEVDOWN
    EXPECT_EQ(subscriber.DeviceEvent(downInfo), UEC_OK);
    std::vector<UsbDevice> devices;
    ASSERT_EQ(service_->GetDevices(devices), UEC_OK);
    EXPECT_TRUE(devices.empty());
}

HWTEST_F(SubscriberTest, Subscriber_AccessoryEvent_002, TestSize.Level1)
{
    UsbServiceSubscriber subscriber;
    USBDeviceInfo accessoryInfo {VUSB_ACT_ACCESSORY_UP, 0, 0}; // ACT_ACCESSORYUP
    EXPECT_EQ(subscriber.DeviceEvent(accessoryInfo), UEC_OK);
    std::vector<USBAccessory> accessories;
    EXPECT_EQ(service_->GetAccessoryList(accessories), UEC_OK);
    EXPECT_TRUE(accessories.empty());
}

HWTEST_F(SubscriberTest, Subscriber_PortChanged_003, TestSize.Level1)
{
    UsbServiceSubscriber subscriber;
    bus_->AddPort(VUSB_PORT_ID, VUSB_SUPPORTED_MODES, VUSB_POWER_ROLE, VUSB_DATA_ROLE, VUSB_PORT_MODE);
    std::vector<UsbPort> ports;
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    ASSERT_EQ(ports.size(), 1u);
    EXPECT_EQ(ports[0].usbPortStatus.currentPowerRole, VUSB_VALUE_e2);

    PortInfo info;
    info.portId = 1;
    info.powerRole = 1;
    info.dataRole = 1;
    info.mode = VUSB_VALUE_e2;
    (void)subscriber.PortChangedEvent(info);
    ports.clear();
    ASSERT_EQ(service_->GetPorts(ports), UEC_OK);
    ASSERT_EQ(ports.size(), 1u);
    EXPECT_EQ(ports[0].id, 1);
    EXPECT_EQ(ports[0].usbPortStatus.currentPowerRole, 1);
    EXPECT_EQ(ports[0].usbPortStatus.currentDataRole, 1);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
