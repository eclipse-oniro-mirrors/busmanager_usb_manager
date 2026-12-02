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

#include "vusb_fixture.h"

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cstdio>
#include <new>
#include <string>

#include "hdf_base.h"
#include "fake_remote_object.h"
#include "ipc_object_stub.h"
#include "usb_errors.h"
#include "usb_manager_subscriber.h"

namespace OHOS {
namespace USB {
namespace Virtual {
namespace {
constexpr const char *USB_DEV_FS_PATH = "/dev/bus/usb";
} // namespace

void VirtualBusTest::SetUp()
{
    bus_ = std::make_shared<VirtualUsbBus>();
    bus_->Install();

    service_ = DelayedSpSingleton<UsbService>::GetInstance();
    ASSERT_NE(service_, nullptr);
    service_->usbRightManager_ = std::make_shared<UsbRightManager>();
#ifdef USB_MANAGER_FEATURE_HOST
    ASSERT_NE(service_->usbHostManager_, nullptr);
    ASSERT_TRUE(service_->usbHostManager_->InitUsbHostInterface());
#endif // USB_MANAGER_FEATURE_HOST
#ifdef USB_MANAGER_FEATURE_DEVICE
    ASSERT_NE(service_->usbDeviceManager_, nullptr);
    ASSERT_TRUE(service_->usbDeviceManager_->InitUsbDeviceInterface());
    ASSERT_NE(service_->usbAccessoryManager_, nullptr);
    ASSERT_TRUE(service_->usbAccessoryManager_->InitUsbAccessoryInterface());
#endif // USB_MANAGER_FEATURE_DEVICE
#ifdef USB_MANAGER_FEATURE_PORT
    ASSERT_NE(service_->usbPortManager_, nullptr);
    // Test-only wiring: do NOT call InitUsbPortInterface(). It performs
    // hdi_objcast<IUsbPortInterface>() + AddDeathRecipient() on the HDI object,
    // and the in-process fake is a plain C++ object without the IRemoteObject
    // layout, so that call dereferences a null vtable (SIGSEGV @0x8).
    service_->usbPortManager_->usbPortInterface_ = HDI::Usb::V2_0::IUsbPortInterface::Get();
    ASSERT_NE(service_->usbPortManager_->usbPortInterface_, nullptr);
    service_->usbPortManager_->usbManagerSubscriber_ = new (std::nothrow) UsbManagerSubscriber();
    ASSERT_NE(service_->usbPortManager_->usbManagerSubscriber_, nullptr);
    ASSERT_EQ(service_->usbPortManager_->usbPortInterface_->BindUsbdPortSubscriber(
                  service_->usbPortManager_->usbManagerSubscriber_), HDF_SUCCESS);
#endif // USB_MANAGER_FEATURE_PORT

    auto serialManager = std::make_shared<OHOS::SERIAL::SerialManager>();
    ASSERT_NE(serialManager, nullptr);
    {
        std::lock_guard<std::mutex> lock(service_->serialManagerMutex_);
        service_->usbSerialManager_ = serialManager;
    }
#ifdef USB_MANAGER_FEATURE_HOST
    service_->usbHostManager_->SetSerialManager(serialManager);
#endif // USB_MANAGER_FEATURE_HOST
#ifdef USB_MANAGER_FEATURE_PORT
    {
        std::lock_guard<std::mutex> lock(service_->usbPortManager_->mutex_);
        service_->usbPortManager_->portMap_.clear();
        service_->usbPortManager_->supportedModeMap_.clear();
    }
#endif // USB_MANAGER_FEATURE_PORT
    service_->ready_ = true;
}

void VirtualBusTest::TearDown()
{
    for (const auto &device : attachedDevices_) {
        bus_->Detach(device.first, device.second);
    }
    attachedDevices_.clear();
    bus_->ClearFaults();
    bus_->Reset();
    bus_->Uninstall();
    bus_.reset();
    service_ = nullptr;
}

void VirtualBusTest::PrepareDevNode(uint8_t busNum, uint8_t devAddr)
{
    // GetDeviceInfo checks /dev/bus/usb/<bus>/<dev>; creating the node avoids
    // 10 x 100ms retries when the virtual device is attached.
    (void)mkdir(USB_DEV_FS_PATH, VUSB_DIR_MODE);
    std::string busPath = std::string(USB_DEV_FS_PATH) + "/" +
        std::to_string(static_cast<int>(busNum) + VUSB_PATH_PAD_OFFSET).substr(VUSB_PATH_PAD_START);
    (void)mkdir(busPath.c_str(), VUSB_DIR_MODE);
    std::string devPath =
        busPath + "/" + std::to_string(static_cast<int>(devAddr) + VUSB_PATH_PAD_OFFSET).substr(VUSB_PATH_PAD_START);
    FILE *file = fopen(devPath.c_str(), "wb");
    if (file != nullptr) {
        fclose(file);
        (void)chmod(devPath.c_str(), VUSB_VALUE_e0600);
    }
}

bool VirtualBusTest::AttachDevice(const VirtualDevice &device)
{
    PrepareDevNode(device.busNum, device.devAddr);
    bool ret = bus_->Attach(device);
    if (ret) {
        attachedDevices_.emplace_back(device.busNum, device.devAddr);
    }
    return ret;
}

bool VirtualBusTest::OpenDevice(uint8_t busNum, uint8_t devAddr)
{
    return service_->OpenDevice(busNum, devAddr) == HDF_SUCCESS;
}

bool VirtualBusTest::ClaimInterface(uint8_t busNum, uint8_t devAddr, uint8_t interfaceId)
{
    int32_t ret = service_->ClaimInterface(busNum, devAddr, interfaceId, 0);
    return ret == HDF_SUCCESS;
}

USBEndpoint VirtualBusTest::MakeEndpoint(
    uint8_t interfaceId, uint8_t address, uint32_t attributes, int32_t maxPacketSize)
{
    USBEndpoint endpoint;
    endpoint.SetInterfaceId(interfaceId);
    endpoint.SetAddr(address);
    endpoint.SetAttr(attributes);
    endpoint.SetMaxPacketSize(maxPacketSize);
    endpoint.SetInterval(0);
    return endpoint;
}

UsbDevice VirtualBusTest::GetDevice(uint8_t busNum, uint8_t devAddr)
{
    UsbDevice device;
    service_->GetDeviceInfo(busNum, devAddr, device);
    return device;
}

sptr<IRemoteObject> VirtualBusTest::MakeRemoteObject()
{
    // The serial APIs register a death recipient on the caller object, so they
    // cannot be exercised with a null sptr. A local fake remote is enough here.
    return new (std::nothrow) FakeRemoteObject();
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
