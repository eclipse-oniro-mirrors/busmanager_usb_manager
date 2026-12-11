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

#include "usbmgrdevicecontrolcallback_fuzzer.h"

#include "ipc_object_stub.h"
#include "usb_device.h"
#include "usb_errors.h"
#include "usb_service.h"

namespace OHOS {
constexpr size_t THRESHOLD = 4;
constexpr uint32_t OFFSET = 4;
constexpr uint32_t BITS_PER_BYTE = 8;
constexpr size_t PRODUCT_ID_HIGH_OFFSET = 0;
constexpr size_t PRODUCT_ID_LOW_OFFSET = 1;
constexpr size_t VENDOR_ID_HIGH_OFFSET = 2;
constexpr size_t VENDOR_ID_LOW_OFFSET = 3;

namespace USB {
class MockDeviceControlRemote : public IPCObjectStub {
public:
    MockDeviceControlRemote() : IPCObjectStub(u"MockDeviceControlRemote") {}
    bool AddDeathRecipient(const sptr<IRemoteObject::DeathRecipient> &recipient) override
    {
        return true;
    }
    bool RemoveDeathRecipient(const sptr<IRemoteObject::DeathRecipient> &recipient) override
    {
        return true;
    }
    int SendRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) override
    {
        UsbDevice *device = UsbDevice::Unmarshalling(data);
        if (device != nullptr) {
            delete device;
        }
        data.ReadInt32();
        data.ReadBool();
        return sendRet;
    }
    int32_t sendRet = 0;
};

UsbDevice CreateFuzzDevice(const uint8_t *rawData, size_t size)
{
    UsbDevice device;
    if (rawData == nullptr || size < OFFSET) {
        return device;
    }
    device.SetBusNum(rawData[0]);
    device.SetDevAddr(rawData[1]);
    device.SetVendorId(static_cast<int32_t>(rawData[VENDOR_ID_HIGH_OFFSET]) << BITS_PER_BYTE |
        rawData[VENDOR_ID_LOW_OFFSET]);
    device.SetProductId(static_cast<int32_t>(rawData[PRODUCT_ID_HIGH_OFFSET]) << BITS_PER_BYTE |
        rawData[PRODUCT_ID_LOW_OFFSET]);
    device.SetProductName("FuzzDevice");
    device.SetManufacturerName("FuzzManufacturer");
    device.SetmSerial("FUZZ-SN");
    device.SetVersion("1.0.0");
    return device;
}

bool UsbMgrDeviceControlCallbackFuzzTest(const uint8_t *rawData, size_t size)
{
    if (rawData == nullptr || size < THRESHOLD) {
        return false;
    }
    auto service = UsbService::GetGlobalInstance();
    if (service == nullptr) {
        return false;
    }

    UsbService::SetCallerValidForTest(1);

    sptr<MockDeviceControlRemote> remote = new (std::nothrow) MockDeviceControlRemote();
    if (remote == nullptr) {
        UsbService::SetCallerValidForTest(-1);
        return false;
    }

    service->RegDeviceControlCallback(nullptr);
    service->RegDeviceControlCallback(remote);
    service->RegDeviceControlCallback(remote);

    UsbDevice device = CreateFuzzDevice(rawData, size);
    bool attached = (size > OFFSET) ? (rawData[OFFSET] % 2 == 0) : true;
    service->NotifyDeviceControlEvent(device, attached);

    auto subscribers = service->GetDeviceControlSubscribers();

    service->SendDeviceControlEvent(remote, device, attached);

    service->UnRegDeviceControlCallback(nullptr);
    service->UnRegDeviceControlCallback(remote);
    service->UnRegDeviceControlCallback(remote);

    service->NotifyDeviceControlEvent(device, attached);

    service->RemoveDeviceControlSubscriber(remote);

    sptr<UsbService::DeviceControlDeathRecipient> recipient =
        new (std::nothrow) UsbService::DeviceControlDeathRecipient();
    if (recipient != nullptr) {
        wptr<IRemoteObject> remoteWptr = remote;
        recipient->OnRemoteDied(remoteWptr);
        wptr<IRemoteObject> nullWptr = nullptr;
        recipient->OnRemoteDied(nullWptr);
    }

    remote->sendRet = UEC_INTERFACE_INVALID_OPERATION;
    service->RegDeviceControlCallback(remote);
    service->NotifyDeviceControlEvent(device, !attached);
    service->UnRegDeviceControlCallback(remote);

    UsbService::SetCallerValidForTest(0);
    service->RegDeviceControlCallback(remote);
    service->UnRegDeviceControlCallback(remote);
    UsbService::SetCallerValidForTest(-1);
    return true;
}
} // namespace USB
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::THRESHOLD) {
        return 0;
    }
    OHOS::USB::UsbMgrDeviceControlCallbackFuzzTest(data, size);
    return 0;
}
