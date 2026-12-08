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

#ifndef FAKE_USB_HDI_H
#define FAKE_USB_HDI_H

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "ashmem.h"
#include "hdf_base.h"
#include "v1_0/iserial_interface.h"
#include "v2_0/iusb_device_interface.h"
#include "v2_0/iusb_host_interface.h"
#include "v2_0/iusb_port_interface.h"

#include "virtual_device_store.h"

namespace OHOS {
namespace USB {
namespace Virtual {
int32_t ToHdfCode(int32_t virtualCode);

class FakeUsbHostInterface : public OHOS::HDI::Usb::V2_0::IUsbHostInterface {
public:
    explicit FakeUsbHostInterface(std::shared_ptr<VirtualDeviceStore> store);
    ~FakeUsbHostInterface() override = default;

    int32_t OpenDevice(const OHOS::HDI::Usb::V2_0::UsbDev &dev) override;
    int32_t CloseDevice(const OHOS::HDI::Usb::V2_0::UsbDev &dev) override;
    int32_t ResetDevice(const OHOS::HDI::Usb::V2_0::UsbDev &dev) override;
    int32_t ClaimInterface(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid, uint8_t force) override;
    int32_t SetInterface(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid, uint8_t altIndex) override;
    int32_t ReleaseInterface(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid) override;
    int32_t SetConfig(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t configIndex) override;
    int32_t ManageInterface(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid, bool disable) override;
    int32_t ClearHalt(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe) override;
    int32_t GetDeviceSpeed(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t &speed) override;
    int32_t GetDeviceFileDescriptor(const OHOS::HDI::Usb::V2_0::UsbDev &dev, int &fd) override;
    int32_t GetStringDescriptor(
        const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t descId, std::vector<uint8_t> &descriptor) override;
    int32_t GetRawDescriptor(const OHOS::HDI::Usb::V2_0::UsbDev &dev, std::vector<uint8_t> &descriptor) override;
    int32_t GetConfig(const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t &configIndex) override;
    int32_t GetInterfaceActiveStatus(
        const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t interfaceid, bool &unactivated) override;
    int32_t GetDeviceDescriptor(const OHOS::HDI::Usb::V2_0::UsbDev &dev, std::vector<uint8_t> &descriptor) override;
    int32_t GetConfigDescriptor(
        const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t descId, std::vector<uint8_t> &descriptor) override;
    int32_t GetFileDescriptor(const OHOS::HDI::Usb::V2_0::UsbDev &dev, int32_t &fd) override;
    int32_t RequestQueue(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        const std::vector<uint8_t> &clientData, const std::vector<uint8_t> &buffer) override;
    int32_t RequestWait(const OHOS::HDI::Usb::V2_0::UsbDev &dev, std::vector<uint8_t> &clientData,
        std::vector<uint8_t> &buffer, int32_t timeout) override;
    int32_t RequestCancel(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe) override;
    int32_t BulkTransferRead(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        int32_t timeout, std::vector<uint8_t> &data) override;
    int32_t BulkTransferWrite(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        int32_t timeout, const std::vector<uint8_t> &data) override;
    int32_t BulkTransferReadwithLength(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
        const OHOS::HDI::Usb::V2_0::UsbPipe &pipe, int32_t timeout, int32_t length,
        std::vector<uint8_t> &data) override;
    int32_t RegBulkCallback(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        const sptr<OHOS::HDI::Usb::V2_0::IUsbdBulkCallback> &cb) override;
    int32_t UnRegBulkCallback(
        const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe) override;
    int32_t BulkRead(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        const sptr<Ashmem> &ashmem) override;
    int32_t BulkWrite(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        const sptr<Ashmem> &ashmem) override;
    int32_t BulkCancel(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe) override;
    int32_t ControlTransferRead(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
        const OHOS::HDI::Usb::V2_0::UsbCtrlTransfer &ctrl, std::vector<uint8_t> &data) override;
    int32_t ControlTransferWrite(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
        const OHOS::HDI::Usb::V2_0::UsbCtrlTransfer &ctrl, const std::vector<uint8_t> &data) override;
    int32_t ControlTransferReadwithLength(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
        const OHOS::HDI::Usb::V2_0::UsbCtrlTransferParams &ctrl, std::vector<uint8_t> &data) override;
    int32_t InterruptTransferRead(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        int32_t timeout, std::vector<uint8_t> &data) override;
    int32_t InterruptTransferWrite(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        int32_t timeout, const std::vector<uint8_t> &data) override;
    int32_t IsoTransferRead(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        int32_t timeout, std::vector<uint8_t> &data) override;
    int32_t IsoTransferWrite(const OHOS::HDI::Usb::V2_0::UsbDev &dev, const OHOS::HDI::Usb::V2_0::UsbPipe &pipe,
        int32_t timeout, const std::vector<uint8_t> &data) override;
    int32_t BindUsbdHostSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber) override;
    int32_t UnbindUsbdHostSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber) override;
    int32_t UsbSubmitTransfer(const OHOS::HDI::Usb::V2_0::UsbDev &dev,
        const OHOS::HDI::Usb::V2_0::USBTransferInfo &info, const sptr<OHOS::HDI::Usb::V2_0::IUsbdTransferCallback> &cb,
        const sptr<Ashmem> &ashmem) override;
    int32_t UsbCancelTransfer(const OHOS::HDI::Usb::V2_0::UsbDev &dev, int32_t endpoint) override;

    sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> GetSubscriber();

private:
    int32_t ReadAshmem(const sptr<Ashmem> &ashmem, uint32_t length, std::vector<uint8_t> &data);
    int32_t WriteAshmem(const sptr<Ashmem> &ashmem, const std::vector<uint8_t> &data);

    std::shared_ptr<VirtualDeviceStore> store_;
    std::mutex mutex_;
    sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> subscriber_ = nullptr;
    sptr<OHOS::HDI::Usb::V2_0::IUsbdBulkCallback> bulkCallback_ = nullptr;
    std::map<std::string, std::pair<std::vector<uint8_t>, std::vector<uint8_t>>> requestQueue_;
};

class FakeUsbDeviceInterface : public OHOS::HDI::Usb::V2_0::IUsbDeviceInterface {
public:
    explicit FakeUsbDeviceInterface(std::shared_ptr<VirtualDeviceStore> store);
    ~FakeUsbDeviceInterface() override = default;

    int32_t GetCurrentFunctions(int32_t &funcs) override;
    int32_t SetCurrentFunctions(int32_t funcs) override;
    int32_t GetAccessoryInfo(std::vector<std::string> &accessoryInfo) override;
    int32_t OpenAccessory(int &fd) override;
    int32_t CloseAccessory(int fd) override;
    int32_t BindUsbdDeviceSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber) override;
    int32_t UnbindUsbdDeviceSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber) override;
    int32_t UsbDeviceAuthorize(uint8_t busNum, uint8_t devAddr, bool authorized) override;
    int32_t UsbInterfaceAuthorize(
        const OHOS::HDI::Usb::V2_0::UsbDev &dev, uint8_t configId, uint8_t interfaceId, bool authorized) override;

    void SetCurrentFunctionsForTest(int32_t funcs);
    void SetAccessoryInfo(const std::vector<std::string> &info);
    int32_t GetOpenAccessoryCount();
    bool IsDeviceAuthorized(uint8_t busNum, uint8_t devAddr);
    sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> GetSubscriber();

private:
    std::shared_ptr<VirtualDeviceStore> store_;
    std::mutex mutex_;
    int32_t currentFunctions_ = VUSB_HEX_04; // HDC
    std::vector<std::string> accessoryInfo_;
    int openAccessoryCount_ = 0;
    std::map<std::string, bool> authorizedDevices_;
    sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> subscriber_ = nullptr;
};

class FakeUsbPortInterface : public OHOS::HDI::Usb::V2_0::IUsbPortInterface {
public:
    explicit FakeUsbPortInterface(std::shared_ptr<VirtualDeviceStore> store);
    ~FakeUsbPortInterface() override = default;

    int32_t SetPortRole(int32_t portId, int32_t powerRole, int32_t dataRole) override;
    int32_t QueryPort(int32_t &portId, int32_t &powerRole, int32_t &dataRole, int32_t &mode) override;
    int32_t QueryPorts(std::vector<OHOS::HDI::Usb::V2_0::UsbPort> &portList) override;
    int32_t BindUsbdPortSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber) override;
    int32_t UnbindUsbdPortSubscriber(const sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> &subscriber) override;

    void AddPort(const OHOS::HDI::Usb::V2_0::UsbPort &port);
    void ClearPorts();

private:
    std::shared_ptr<VirtualDeviceStore> store_;
    std::mutex mutex_;
    std::vector<OHOS::HDI::Usb::V2_0::UsbPort> ports_;
    sptr<OHOS::HDI::Usb::V2_0::IUsbdSubscriber> subscriber_ = nullptr;
};

class FakeSerialInterface : public OHOS::HDI::Usb::Serial::V1_0::ISerialInterface {
public:
    FakeSerialInterface();
    ~FakeSerialInterface() override = default;

    int32_t SerialOpen(int32_t portId) override;
    int32_t SerialClose(int32_t portId) override;
    int32_t SerialRead(int32_t portId, std::vector<uint8_t> &data, uint32_t size, uint32_t timeout) override;
    int32_t SerialWrite(int32_t portId, const std::vector<uint8_t> &data, uint32_t size, uint32_t timeout) override;
    int32_t SerialSetAttribute(int32_t portId, const OHOS::HDI::Usb::Serial::V1_0::SerialAttribute &attribute) override;
    int32_t SerialGetAttribute(int32_t portId, OHOS::HDI::Usb::Serial::V1_0::SerialAttribute &attribute) override;
    int32_t SerialGetPortList(std::vector<OHOS::HDI::Usb::Serial::V1_0::SerialPort> &portList) override;

    void AddPort(const OHOS::HDI::Usb::Serial::V1_0::SerialPort &port);
    void ClearPorts();
    void FeedIn(int32_t portId, const std::vector<uint8_t> &data);
    std::vector<uint8_t> DrainOut(int32_t portId);
    bool IsOpened(int32_t portId);

private:
    std::mutex mutex_;
    std::vector<OHOS::HDI::Usb::Serial::V1_0::SerialPort> ports_;
    std::map<int32_t, bool> opened_;
    std::map<int32_t, OHOS::HDI::Usb::Serial::V1_0::SerialAttribute> attributes_;
    std::map<int32_t, std::vector<uint8_t>> inData_;
    std::map<int32_t, std::vector<uint8_t>> outData_;
};
} // namespace Virtual
} // namespace USB
} // namespace OHOS

#endif // FAKE_USB_HDI_H
