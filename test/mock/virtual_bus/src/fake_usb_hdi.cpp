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

#include "fake_usb_hdi.h"

#include <algorithm>
#include <fcntl.h>
#include <unistd.h>

#include "hilog_wrapper.h"

namespace OHOS {
namespace USB {
namespace Virtual {
namespace {
constexpr uint8_t USB_DIR_IN_MASK = VUSB_HEX_80;

std::string RequestKey(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe)
{
    return std::to_string(dev.busNum) + "-" + std::to_string(dev.devAddr) + "-" + std::to_string(pipe.intfId) + "-" +
        std::to_string(pipe.endpointId);
}
} // namespace

int32_t ToHdfCode(int32_t virtualCode)
{
    switch (virtualCode) {
        case VR_OK:
            return HDF_SUCCESS;
        case VR_NO_DEVICE:
            return HDF_DEV_ERR_NO_DEVICE;
        case VR_NOT_SUPPORT:
            return HDF_ERR_NOT_SUPPORT;
        case VR_TIMEOUT:
            return HDF_ERR_TIMEOUT;
        case VR_INVALID:
            return HDF_ERR_INVALID_PARAM;
        default:
            return HDF_FAILURE;
    }
}

// ---------------------------------------------------------------------------
// FakeUsbHostInterface
// ---------------------------------------------------------------------------
FakeUsbHostInterface::FakeUsbHostInterface(std::shared_ptr<VirtualDeviceStore> store) : store_(std::move(store)) {}

sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> FakeUsbHostInterface::GetSubscriber()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return subscriber_;
}

int32_t FakeUsbHostInterface::WriteAshmem(const sptr<Ashmem> &ashmem, const std::vector<uint8_t> &data)
{
    if (ashmem == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    if (!ashmem->MapReadAndWriteAshmem()) {
        return HDF_FAILURE;
    }
    bool ok = ashmem->WriteToAshmem(data.data(), data.size(), 0);
    ashmem->UnmapAshmem();
    return ok ? HDF_SUCCESS : HDF_FAILURE;
}

int32_t FakeUsbHostInterface::ReadAshmem(const sptr<Ashmem> &ashmem, uint32_t length, std::vector<uint8_t> &data)
{
    if (ashmem == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    if (!ashmem->MapReadAndWriteAshmem()) {
        return HDF_FAILURE;
    }
    data.resize(length);
    const void *ptr = ashmem->ReadFromAshmem(static_cast<int32_t>(length), 0);
    bool ok = (ptr != nullptr);
    if (ok && length > 0) {
        std::copy(static_cast<const uint8_t *>(ptr), static_cast<const uint8_t *>(ptr) + length, data.begin());
    }
    ashmem->UnmapAshmem();
    return ok ? HDF_SUCCESS : HDF_FAILURE;
}

int32_t FakeUsbHostInterface::OpenDevice(const OHOS::HDI::Usb::V2_0::UsbDev &dev)
{
    int32_t fault = store_->ConsumeFault("OpenDevice");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    return ToHdfCode(store_->Open(dev.busNum, dev.devAddr));
}

int32_t FakeUsbHostInterface::CloseDevice(const OHOS::HDI::Usb::V2_0::UsbDev &dev)
{
    return ToHdfCode(store_->Close(dev.busNum, dev.devAddr));
}

int32_t FakeUsbHostInterface::ResetDevice(const OHOS::HDI::Usb::V2_0::UsbDev &dev)
{
    int32_t fault = store_->ConsumeFault("ResetDevice");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    return ToHdfCode(store_->ResetDevice(dev.busNum, dev.devAddr));
}

int32_t FakeUsbHostInterface::ClaimInterface(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid, uint8_t force)
{
    (void)force;
    int32_t fault = store_->ConsumeFault("ClaimInterface");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    return ToHdfCode(store_->ClaimInterface(dev.busNum, dev.devAddr, interfaceid));
}

int32_t FakeUsbHostInterface::SetInterface(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid, uint8_t altIndex)
{
    return ToHdfCode(store_->SetInterface(dev.busNum, dev.devAddr, interfaceid, altIndex));
}

int32_t FakeUsbHostInterface::ReleaseInterface(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid)
{
    return ToHdfCode(store_->ReleaseInterface(dev.busNum, dev.devAddr, interfaceid));
}

int32_t FakeUsbHostInterface::SetConfig(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t configIndex)
{
    return ToHdfCode(store_->SetConfig(dev.busNum, dev.devAddr, configIndex));
}

int32_t FakeUsbHostInterface::ManageInterface(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid, bool disable)
{
    (void)interfaceid;
    (void)disable;
    if (store_->Count() == 0) {
        return ToHdfCode(VR_NO_DEVICE);
    }
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::ClearHalt(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe)
{
    (void)pipe;
    store_->SetStall(dev.busNum, dev.devAddr, false);
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::GetDeviceSpeed(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t &speed)
{
    int32_t fault = store_->ConsumeFault("GetDeviceSpeed");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    return ToHdfCode(store_->GetSpeed(dev.busNum, dev.devAddr, speed));
}

int32_t FakeUsbHostInterface::GetDeviceFileDescriptor(const OHOS::HDI::Usb::V2_0::UsbDev &dev, int &fd)
{
    return ToHdfCode(store_->GetFileDescriptor(dev.busNum, dev.devAddr, fd));
}

int32_t FakeUsbHostInterface::GetStringDescriptor(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t descId, std::vector<uint8_t> &descriptor)
{
    VirtualDevice device;
    if (!store_->GetDevice(dev.busNum, dev.devAddr, device)) {
        return ToHdfCode(VR_NO_DEVICE);
    }
    descriptor = BuildStringDescriptor(device, descId);
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::GetRawDescriptor(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, std::vector<uint8_t> &descriptor)
{
    int32_t fault = store_->ConsumeFault("GetRawDescriptor");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    VirtualDevice device;
    if (!store_->GetDevice(dev.busNum, dev.devAddr, device)) {
        return ToHdfCode(VR_NO_DEVICE);
    }
    descriptor = BuildRawDescriptor(device);
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::GetConfig(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t &configIndex)
{
    return ToHdfCode(store_->GetConfig(dev.busNum, dev.devAddr, configIndex));
}

int32_t FakeUsbHostInterface::GetInterfaceActiveStatus(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid, bool &unactivated)
{
    return ToHdfCode(store_->GetInterfaceActiveStatus(dev.busNum, dev.devAddr, interfaceid, unactivated));
}

int32_t FakeUsbHostInterface::GetDeviceDescriptor(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, std::vector<uint8_t> &descriptor)
{
    VirtualDevice device;
    if (!store_->GetDevice(dev.busNum, dev.devAddr, device)) {
        return ToHdfCode(VR_NO_DEVICE);
    }
    descriptor = BuildDeviceDescriptor(device);
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::GetConfigDescriptor(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t descId, std::vector<uint8_t> &descriptor)
{
    VirtualDevice device;
    if (!store_->GetDevice(dev.busNum, dev.devAddr, device)) {
        return ToHdfCode(VR_NO_DEVICE);
    }
    descriptor.clear();
    for (const auto &config : device.configs) {
        if (config.id == descId) {
            descriptor = BuildConfigDescriptor(device, config);
            return HDF_SUCCESS;
        }
    }
    return ToHdfCode(VR_INVALID);
}

int32_t FakeUsbHostInterface::GetFileDescriptor(const OHOS::HDI::Usb::V2_0::UsbDev &dev, int32_t &fd)
{
    int rawFd = -1;
    int32_t ret = store_->GetFileDescriptor(dev.busNum, dev.devAddr, rawFd);
    fd = rawFd;
    return ToHdfCode(ret);
}

int32_t FakeUsbHostInterface::RequestQueue(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, const std::vector<uint8_t> &clientData,
    const std::vector<uint8_t> &buffer)
{
    std::lock_guard<std::mutex> lock(mutex_);
    requestQueue_[RequestKey(dev, pipe)] = {clientData, buffer};
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::RequestWait(const OHOS::HDI::Usb::V2_0::UsbDev &dev, std::vector<uint8_t> &clientData,
    std::vector<uint8_t> &buffer, int32_t timeout)
{
    (void)timeout;
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto iter = requestQueue_.begin(); iter != requestQueue_.end(); ++iter) {
        if (iter->first.rfind(std::to_string(dev.busNum) + "-" + std::to_string(dev.devAddr), 0) == 0) {
            clientData = iter->second.first;
            buffer = iter->second.second;
            requestQueue_.erase(iter);
            return HDF_SUCCESS;
        }
    }
    return ToHdfCode(VR_TIMEOUT);
}

int32_t FakeUsbHostInterface::RequestCancel(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = requestQueue_.find(RequestKey(dev, pipe));
    if (iter == requestQueue_.end()) {
        return ToHdfCode(VR_INVALID);
    }
    requestQueue_.erase(iter);
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::BulkTransferRead(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, int32_t timeout, std::vector<uint8_t> &data)
{
    int32_t fault = store_->ConsumeFault("BulkTransferRead");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    return ToHdfCode(store_->ReadEndpoint(dev.busNum, dev.devAddr, pipe.endpointId, timeout, data));
}

int32_t FakeUsbHostInterface::BulkTransferWrite(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, int32_t timeout, const std::vector<uint8_t> &data)
{
    (void)timeout;
    int32_t fault = store_->ConsumeFault("BulkTransferWrite");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    return ToHdfCode(store_->WriteEndpoint(dev.busNum, dev.devAddr, pipe.endpointId, data));
}

int32_t FakeUsbHostInterface::BulkTransferReadwithLength(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, int32_t timeout, int32_t length, std::vector<uint8_t> &data)
{
    int32_t fault = store_->ConsumeFault("BulkTransferReadwithLength");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    return ToHdfCode(store_->ReadEndpointWithLength(dev.busNum, dev.devAddr, pipe.endpointId, timeout, length, data));
}

int32_t FakeUsbHostInterface::RegBulkCallback(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, const sptr<OHOS::HDI::Usb::V2_0::IUsbdBulkCallback> &cb)
{
    (void)dev;
    (void)pipe;
    if (cb == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    bulkCallback_ = cb;
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::UnRegBulkCallback(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe)
{
    (void)dev;
    (void)pipe;
    std::lock_guard<std::mutex> lock(mutex_);
    bulkCallback_ = nullptr;
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::BulkRead(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, const sptr<Ashmem> &ashmem)
{
    std::vector<uint8_t> data;
    int32_t ret = store_->ReadEndpoint(dev.busNum, dev.devAddr, pipe.endpointId, 0, data);
    if (ret != VR_OK) {
        return ToHdfCode(ret);
    }
    int32_t writeRet = WriteAshmem(ashmem, data);
    sptr<OHOS::HDI::Usb::V2_0::IUsbdBulkCallback> callback;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        callback = bulkCallback_;
    }
    if (callback != nullptr) {
        callback->OnBulkReadCallback(writeRet == HDF_SUCCESS ? 0 : -1, static_cast<int32_t>(data.size()));
    }
    return writeRet;
}

int32_t FakeUsbHostInterface::BulkWrite(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, const sptr<Ashmem> &ashmem)
{
    if (ashmem == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    std::vector<uint8_t> data;
    int32_t ret = ReadAshmem(ashmem, ashmem->GetAshmemSize(), data);
    if (ret != HDF_SUCCESS) {
        return ret;
    }
    int32_t writeRet = ToHdfCode(store_->WriteEndpoint(dev.busNum, dev.devAddr, pipe.endpointId, data));
    sptr<OHOS::HDI::Usb::V2_0::IUsbdBulkCallback> callback;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        callback = bulkCallback_;
    }
    if (callback != nullptr) {
        callback->OnBulkWriteCallback(writeRet == HDF_SUCCESS ? 0 : -1, static_cast<int32_t>(data.size()));
    }
    return writeRet;
}

int32_t FakeUsbHostInterface::BulkCancel(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe)
{
    (void)dev;
    (void)pipe;
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::ControlTransferRead(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbCtrlTransfer &ctrl, std::vector<uint8_t> &data)
{
    int32_t fault = store_->ConsumeFault("ControlTransferRead");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    std::vector<uint8_t> buffer;
    int32_t ret = store_->ControlTransfer(dev.busNum, dev.devAddr, static_cast<uint8_t>(ctrl.requestType),
        static_cast<uint8_t>(ctrl.requestCmd), static_cast<uint16_t>(ctrl.value), static_cast<uint16_t>(ctrl.index),
        VUSB_HEX_FFFF, buffer, true);
    if (ret != VR_OK) {
        return ToHdfCode(ret);
    }
    data = buffer;
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::ControlTransferWrite(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbCtrlTransfer &ctrl, const std::vector<uint8_t> &data)
{
    std::vector<uint8_t> buffer = data;
    int32_t ret = store_->ControlTransfer(dev.busNum, dev.devAddr, static_cast<uint8_t>(ctrl.requestType),
        static_cast<uint8_t>(ctrl.requestCmd), static_cast<uint16_t>(ctrl.value), static_cast<uint16_t>(ctrl.index),
        static_cast<uint16_t>(data.size()), buffer, false);
    return ToHdfCode(ret);
}

int32_t FakeUsbHostInterface::ControlTransferReadwithLength(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbCtrlTransferParams &ctrl, std::vector<uint8_t> &data)
{
    std::vector<uint8_t> buffer;
    int32_t ret = store_->ControlTransfer(dev.busNum, dev.devAddr, static_cast<uint8_t>(ctrl.requestType),
        static_cast<uint8_t>(ctrl.requestCmd), static_cast<uint16_t>(ctrl.value), static_cast<uint16_t>(ctrl.index),
        static_cast<uint16_t>(ctrl.length), buffer, true);
    if (ret != VR_OK) {
        return ToHdfCode(ret);
    }
    data = buffer;
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::InterruptTransferRead(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, int32_t timeout, std::vector<uint8_t> &data)
{
    return ToHdfCode(store_->ReadEndpoint(dev.busNum, dev.devAddr, pipe.endpointId, timeout, data));
}

int32_t FakeUsbHostInterface::InterruptTransferWrite(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, int32_t timeout, const std::vector<uint8_t> &data)
{
    (void)timeout;
    return ToHdfCode(store_->WriteEndpoint(dev.busNum, dev.devAddr, pipe.endpointId, data));
}

int32_t FakeUsbHostInterface::IsoTransferRead(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, int32_t timeout, std::vector<uint8_t> &data)
{
    return ToHdfCode(store_->ReadEndpoint(dev.busNum, dev.devAddr, pipe.endpointId, timeout, data));
}

int32_t FakeUsbHostInterface::IsoTransferWrite(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, int32_t timeout, const std::vector<uint8_t> &data)
{
    (void)timeout;
    return ToHdfCode(store_->WriteEndpoint(dev.busNum, dev.devAddr, pipe.endpointId, data));
}

int32_t FakeUsbHostInterface::BindUsbdHostSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber)
{
    if (subscriber == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    subscriber_ = subscriber;
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::UnbindUsbdHostSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber)
{
    (void)subscriber;
    std::lock_guard<std::mutex> lock(mutex_);
    subscriber_ = nullptr;
    return HDF_SUCCESS;
}

int32_t FakeUsbHostInterface::UsbSubmitTransfer(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
    const OHOS::HDI::Usb::V2_0::USBTransferInfo &info, const sptr<OHOS::HDI::Usb::V2_0::IUsbdTransferCallback> &cb,
    const sptr<Ashmem> &ashmem)
{
    int32_t fault = store_->ConsumeFault("UsbSubmitTransfer");
    if (fault != NO_FAULT) {
        return ToHdfCode(fault);
    }
    if (ashmem == nullptr || cb == nullptr || info.endpoint < 0) {
        return HDF_ERR_INVALID_PARAM;
    }
    if ((info.endpoint & USB_DIR_IN_MASK) != 0) {
        std::vector<uint8_t> data;
        int32_t ret =
            store_->ReadEndpoint(dev.busNum, dev.devAddr, static_cast<uint8_t>(info.endpoint), info.timeOut, data);
        if (ret == VR_OK) {
            WriteAshmem(ashmem, data);
        }
        cb->OnTransferReadCallback(ret == VR_OK ? 0 : -1, static_cast<int32_t>(data.size()), {}, info.userData);
        return ToHdfCode(ret);
    }
    std::vector<uint8_t> data;
    uint32_t length = static_cast<uint32_t>(info.length) > ashmem->GetAshmemSize() ?
        static_cast<uint32_t>(ashmem->GetAshmemSize()) :
        static_cast<uint32_t>(info.length);
    int32_t readRet = ReadAshmem(ashmem, length, data);
    if (readRet != HDF_SUCCESS) {
        return readRet;
    }
    int32_t ret = store_->WriteEndpoint(dev.busNum, dev.devAddr, static_cast<uint8_t>(info.endpoint), data);
    cb->OnTransferWriteCallback(ret == VR_OK ? 0 : -1, static_cast<int32_t>(data.size()), {}, info.userData);
    return ToHdfCode(ret);
}

int32_t FakeUsbHostInterface::UsbCancelTransfer(const OHOS::HDI::Usb::V2_0::UsbDev &dev, int32_t endpoint)
{
    (void)dev;
    (void)endpoint;
    return HDF_SUCCESS;
}

// ---------------------------------------------------------------------------
// FakeUsbDeviceInterface
// ---------------------------------------------------------------------------
FakeUsbDeviceInterface::FakeUsbDeviceInterface(std::shared_ptr<VirtualDeviceStore> store) : store_(std::move(store)) {}

int32_t FakeUsbDeviceInterface::GetCurrentFunctions(int32_t &funcs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    funcs = currentFunctions_;
    return HDF_SUCCESS;
}

int32_t FakeUsbDeviceInterface::SetCurrentFunctions(int32_t funcs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    currentFunctions_ = funcs;
    return HDF_SUCCESS;
}

int32_t FakeUsbDeviceInterface::GetAccessoryInfo(std::vector<std::string> &accessoryInfo)
{
    std::lock_guard<std::mutex> lock(mutex_);
    accessoryInfo = accessoryInfo_;
    return HDF_SUCCESS;
}

int32_t FakeUsbDeviceInterface::OpenAccessory(int &fd)
{
    std::lock_guard<std::mutex> lock(mutex_);
    fd = open("/dev/null", O_RDWR);
    if (fd < 0) {
        return HDF_FAILURE;
    }
    openAccessoryCount_++;
    return HDF_SUCCESS;
}

int32_t FakeUsbDeviceInterface::CloseAccessory(int fd)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (fd >= 0) {
        close(fd);
    }
    if (openAccessoryCount_ > 0) {
        openAccessoryCount_--;
    }
    return HDF_SUCCESS;
}

int32_t FakeUsbDeviceInterface::BindUsbdDeviceSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber)
{
    if (subscriber == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    subscriber_ = subscriber;
    return HDF_SUCCESS;
}

int32_t FakeUsbDeviceInterface::UnbindUsbdDeviceSubscriber(
    const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber)
{
    (void)subscriber;
    std::lock_guard<std::mutex> lock(mutex_);
    subscriber_ = nullptr;
    return HDF_SUCCESS;
}

int32_t FakeUsbDeviceInterface::UsbDeviceAuthorize(uint8_t busNum, uint8_t devAddr, bool authorized)
{
    std::lock_guard<std::mutex> lock(mutex_);
    authorizedDevices_[std::to_string(busNum) + "-" + std::to_string(devAddr)] = authorized;
    return HDF_SUCCESS;
}

int32_t FakeUsbDeviceInterface::UsbInterfaceAuthorize(
    const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t configId, uint8_t interfaceId, bool authorized)
{
    (void)configId;
    (void)interfaceId;
    return UsbDeviceAuthorize(dev.busNum, dev.devAddr, authorized);
}

void FakeUsbDeviceInterface::SetCurrentFunctionsForTest(int32_t funcs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    currentFunctions_ = funcs;
}

void FakeUsbDeviceInterface::SetAccessoryInfo(const std::vector<std::string> &info)
{
    std::lock_guard<std::mutex> lock(mutex_);
    accessoryInfo_ = info;
}

int32_t FakeUsbDeviceInterface::GetOpenAccessoryCount()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return openAccessoryCount_;
}

bool FakeUsbDeviceInterface::IsDeviceAuthorized(uint8_t busNum, uint8_t devAddr)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = authorizedDevices_.find(std::to_string(busNum) + "-" + std::to_string(devAddr));
    return iter != authorizedDevices_.end() && iter->second;
}

sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> FakeUsbDeviceInterface::GetSubscriber()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return subscriber_;
}

// ---------------------------------------------------------------------------
// FakeUsbPortInterface
// ---------------------------------------------------------------------------
FakeUsbPortInterface::FakeUsbPortInterface(std::shared_ptr<VirtualDeviceStore> store) : store_(std::move(store)) {}

int32_t FakeUsbPortInterface::SetPortRole(int32_t portId, int32_t powerRole, int32_t dataRole)
{
    OHOS::HDI::Usb::V2_0::PortInfo info {portId, powerRole, dataRole, 0, 0};
    sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> subscriber;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        bool found = false;
        for (auto &port : ports_) {
            if (port.id == portId) {
                port.usbPortStatus.currentPowerRole = powerRole;
                port.usbPortStatus.currentDataRole = dataRole;
                port.usbPortStatus.currentMode = dataRole == 1 ? 1 : VUSB_VALUE_e2; // 1: host, 2: device
                info.mode = port.usbPortStatus.currentMode;
                info.supportedModes = port.supportedModes;
                found = true;
                break;
            }
        }
        if (!found) {
            return ToHdfCode(VR_INVALID);
        }
        subscriber = subscriber_;
    }
    if (subscriber != nullptr) {
        subscriber->PortChangedEvent(info);
    }
    return HDF_SUCCESS;
}

int32_t FakeUsbPortInterface::QueryPort(int32_t &portId, int32_t &powerRole, int32_t &dataRole, int32_t &mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (ports_.empty()) {
        return ToHdfCode(VR_NO_DEVICE);
    }
    portId = ports_.front().id;
    powerRole = ports_.front().usbPortStatus.currentPowerRole;
    dataRole = ports_.front().usbPortStatus.currentDataRole;
    mode = ports_.front().usbPortStatus.currentMode;
    return HDF_SUCCESS;
}

int32_t FakeUsbPortInterface::QueryPorts(std::vector<OHOS::HDI::Usb::V2_0::UsbPort> &portList)
{
    std::lock_guard<std::mutex> lock(mutex_);
    portList = ports_;
    return HDF_SUCCESS;
}

int32_t FakeUsbPortInterface::BindUsbdPortSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber)
{
    if (subscriber == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    subscriber_ = subscriber;
    return HDF_SUCCESS;
}

int32_t FakeUsbPortInterface::UnbindUsbdPortSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber)
{
    (void)subscriber;
    std::lock_guard<std::mutex> lock(mutex_);
    subscriber_ = nullptr;
    return HDF_SUCCESS;
}

void FakeUsbPortInterface::AddPort(const OHOS::HDI::Usb::V2_0::UsbPort &port)
{
    std::lock_guard<std::mutex> lock(mutex_);
    ports_.push_back(port);
}

void FakeUsbPortInterface::ClearPorts()
{
    std::lock_guard<std::mutex> lock(mutex_);
    ports_.clear();
}

// ---------------------------------------------------------------------------
// FakeSerialInterface
// ---------------------------------------------------------------------------
FakeSerialInterface::FakeSerialInterface() = default;

int32_t FakeSerialInterface::SerialOpen(int32_t portId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    bool exists = false;
    for (const auto &port : ports_) {
        if (port.portId == portId) {
            exists = true;
            break;
        }
    }
    if (!exists) {
        return ToHdfCode(VR_NO_DEVICE);
    }
    opened_[portId] = true;
    return HDF_SUCCESS;
}

int32_t FakeSerialInterface::SerialClose(int32_t portId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    opened_[portId] = false;
    return HDF_SUCCESS;
}

int32_t FakeSerialInterface::SerialRead(int32_t portId, std::vector<uint8_t> &data, uint32_t size, uint32_t timeout)
{
    (void)timeout;
    std::lock_guard<std::mutex> lock(mutex_);
    if (!opened_[portId]) {
        return ToHdfCode(VR_NO_DEVICE);
    }
    auto iter = inData_.find(portId);
    if (iter == inData_.end() || iter->second.empty()) {
        data.clear();
        return ToHdfCode(VR_TIMEOUT);
    }
    size_t count = std::min(static_cast<size_t>(size), iter->second.size());
    data.assign(iter->second.begin(), iter->second.begin() + static_cast<std::ptrdiff_t>(count));
    iter->second.erase(iter->second.begin(), iter->second.begin() + static_cast<std::ptrdiff_t>(count));
    return HDF_SUCCESS;
}

int32_t FakeSerialInterface::SerialWrite(
    int32_t portId, const std::vector<uint8_t> &data, uint32_t size, uint32_t timeout)
{
    (void)timeout;
    std::lock_guard<std::mutex> lock(mutex_);
    if (!opened_[portId]) {
        return ToHdfCode(VR_NO_DEVICE);
    }
    size_t count = std::min(static_cast<size_t>(size), data.size());
    auto &out = outData_[portId];
    out.insert(out.end(), data.begin(), data.begin() + static_cast<std::ptrdiff_t>(count));
    return HDF_SUCCESS;
}

int32_t FakeSerialInterface::SerialSetAttribute(
    int32_t portId, const OHOS::HDI::Usb::Serial::V1_0::SerialAttribute &attribute)
{
    std::lock_guard<std::mutex> lock(mutex_);
    attributes_[portId] = attribute;
    return HDF_SUCCESS;
}

int32_t FakeSerialInterface::SerialGetAttribute(
    int32_t portId, OHOS::HDI::Usb::Serial::V1_0::SerialAttribute &attribute)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = attributes_.find(portId);
    if (iter == attributes_.end()) {
        return ToHdfCode(VR_INVALID);
    }
    attribute = iter->second;
    return HDF_SUCCESS;
}

int32_t FakeSerialInterface::SerialGetPortList(std::vector<OHOS::HDI::Usb::Serial::V1_0::SerialPort> &portList)
{
    std::lock_guard<std::mutex> lock(mutex_);
    portList = ports_;
    return HDF_SUCCESS;
}

void FakeSerialInterface::AddPort(const OHOS::HDI::Usb::Serial::V1_0::SerialPort &port)
{
    std::lock_guard<std::mutex> lock(mutex_);
    ports_.push_back(port);
}

void FakeSerialInterface::ClearPorts()
{
    std::lock_guard<std::mutex> lock(mutex_);
    ports_.clear();
}

void FakeSerialInterface::FeedIn(int32_t portId, const std::vector<uint8_t> &data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto &fifo = inData_[portId];
    fifo.insert(fifo.end(), data.begin(), data.end());
}

std::vector<uint8_t> FakeSerialInterface::DrainOut(int32_t portId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<uint8_t> result = outData_[portId];
    outData_[portId].clear();
    return result;
}

bool FakeSerialInterface::IsOpened(int32_t portId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto iter = opened_.find(portId);
    return iter != opened_.end() && iter->second;
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
