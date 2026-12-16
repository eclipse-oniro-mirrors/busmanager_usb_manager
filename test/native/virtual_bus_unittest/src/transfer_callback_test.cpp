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

#include <ashmem.h>
#include <gtest/gtest.h>

#include <cstring>
#include <vector>

#include "hdf_base.h"
#include "ipc_object_stub.h"
#include "message_option.h"
#include "message_parcel.h"
#include "usb_errors.h"
#include "usb_transfer_callback_impl.h"
// usbd_transfer_callback_impl.h currently reuses the include guard of
// usb_transfer_callback_impl.h, so undefine it before including the second
// header to keep the production headers untouched.
#undef USBMGR_USBD_TRANSFER_CALLBACK_IMPL_H
#include "usbd_callback_stub.h"
#include "usbd_transfer_callback_impl.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
namespace {
class RecordingRemote : public OHOS::IPCObjectStub {
public:
    RecordingRemote() : OHOS::IPCObjectStub(u"UsbdStubCallback.V1_2") {}
    ~RecordingRemote() override = default;

    int32_t OnRemoteRequest(
        uint32_t code, OHOS::MessageParcel &data, OHOS::MessageParcel &reply, OHOS::MessageOption &option) override
    {
        (void)data;
        (void)option;
        code_ = code;
        count_++;
        reply.WriteInt32(0);
        return 0;
    }

    int32_t code_ = -1;
    int32_t count_ = 0;
};
} // namespace

class TransferCallbackTest : public VirtualBusTest {};

HWTEST_F(TransferCallbackTest, Callback_UsbReadCallback_001, TestSize.Level1)
{
    sptr<RecordingRemote> remote = new RecordingRemote();
    UsbTransferCallbackImpl impl(remote);
    std::vector<HDI::Usb::V2_0::UsbIsoPacketDescriptor> isoInfo;
    EXPECT_EQ(impl.OnTransferReadCallback(0, VUSB_VALUE_e4, isoInfo, VUSB_HEX_1234), UEC_OK);
    EXPECT_EQ(remote->count_, 1);
    EXPECT_EQ(remote->code_, UsbdStubCallBack::CMD_USBD_TRANSFER_CALLBACK_READ);
}

HWTEST_F(TransferCallbackTest, Callback_UsbWriteCallback_002, TestSize.Level1)
{
    sptr<RecordingRemote> remote = new RecordingRemote();
    UsbTransferCallbackImpl impl(remote);
    std::vector<HDI::Usb::V2_0::UsbIsoPacketDescriptor> isoInfo;
    EXPECT_EQ(impl.OnTransferWriteCallback(0, VUSB_VALUE_e8, isoInfo, VUSB_HEX_5678), UEC_OK);
    EXPECT_EQ(remote->count_, 1);
    EXPECT_EQ(remote->code_, UsbdStubCallBack::CMD_USBD_TRANSFER_CALLBACK_WRITE);
}

HWTEST_F(TransferCallbackTest, Callback_DeviceSideCallbacks_003, TestSize.Level1)
{
    sptr<RecordingRemote> remote = new RecordingRemote();
    UsbdTransferCallbackImpl impl(remote);
    std::vector<HDI::Usb::V1_2::UsbIsoPacketDescriptor> isoInfo;
    EXPECT_EQ(impl.OnTransferReadCallback(0, VUSB_VALUE_e16, isoInfo, 1), UEC_OK);
    EXPECT_EQ(impl.OnTransferWriteCallback(0, VUSB_VALUE_e32, isoInfo, VUSB_VALUE_e2), UEC_OK);
    EXPECT_EQ(remote->count_, VUSB_VALUE_e2);
}

HWTEST_F(TransferCallbackTest, Callback_NullRemote_004, TestSize.Level1)
{
    UsbTransferCallbackImpl usbImpl;
    std::vector<HDI::Usb::V2_0::UsbIsoPacketDescriptor> usbIso;
    EXPECT_EQ(usbImpl.OnTransferReadCallback(0, 0, usbIso, 0), UEC_SERVICE_INVALID_VALUE);
    EXPECT_EQ(usbImpl.OnTransferWriteCallback(0, 0, usbIso, 0), UEC_SERVICE_INVALID_VALUE);

    UsbdTransferCallbackImpl devImpl;
    std::vector<HDI::Usb::V1_2::UsbIsoPacketDescriptor> devIso;
    EXPECT_EQ(devImpl.OnTransferReadCallback(0, 0, devIso, 0), UEC_SERVICE_INVALID_VALUE);
    EXPECT_EQ(devImpl.OnTransferWriteCallback(0, 0, devIso, 0), UEC_SERVICE_INVALID_VALUE);
}

HWTEST_F(TransferCallbackTest, Callback_SubmitRead_005, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    bus_->FeedIn(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_82, {VUSB_HEX_0A, VUSB_HEX_0B, VUSB_HEX_0C});

    sptr<Ashmem> ashmem = Ashmem::CreateAshmem("vusb_cb", VUSB_MEM_SIZE);
    ASSERT_NE(ashmem, nullptr);
    ASSERT_TRUE(ashmem->MapReadAndWriteAshmem());

    sptr<RecordingRemote> remote = new RecordingRemote();
    sptr<UsbTransferCallbackImpl> callback = new UsbTransferCallbackImpl(remote);

    HDI::Usb::V2_0::USBTransferInfo info;
    info.endpoint = VUSB_HEX_82;
    info.flags = 0;
    info.type = 0;
    info.timeOut = VUSB_VALUE_e100;
    info.length = VUSB_VALUE_e64;
    info.userData = VUSB_HEX_1234;
    info.numIsoPackets = 0;
    HDI::Usb::V2_0::UsbDev dev {VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR};
    EXPECT_EQ(bus_->Host()->UsbSubmitTransfer(dev, info, callback, ashmem), HDF_SUCCESS);
    EXPECT_EQ(remote->count_, 1);
    EXPECT_EQ(remote->code_, UsbdStubCallBack::CMD_USBD_TRANSFER_CALLBACK_READ);

    // The fake maps and unmaps the ashmem while writing, remap before reading.
    ashmem->UnmapAshmem();
    ASSERT_TRUE(ashmem->MapReadAndWriteAshmem());
    const void *ptr = ashmem->ReadFromAshmem(VUSB_VALUE_e3, 0);
    ASSERT_NE(ptr, nullptr);
    const uint8_t *bytes = static_cast<const uint8_t *>(ptr);
    EXPECT_EQ(bytes[0], VUSB_HEX_0A);
    EXPECT_EQ(bytes[1], VUSB_HEX_0B);
    EXPECT_EQ(bytes[VUSB_VALUE_e2], VUSB_HEX_0C);
    ashmem->UnmapAshmem();
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferCallbackTest, Callback_SubmitWrite_006, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));

    sptr<Ashmem> ashmem = Ashmem::CreateAshmem("vusb_cb_w", VUSB_MEM_SIZE);
    ASSERT_NE(ashmem, nullptr);
    ASSERT_TRUE(ashmem->MapReadAndWriteAshmem());
    std::vector<uint8_t> payload = {VUSB_HEX_21, VUSB_HEX_22, VUSB_HEX_23};
    ASSERT_TRUE(ashmem->WriteToAshmem(payload.data(), payload.size(), 0));

    sptr<RecordingRemote> remote = new RecordingRemote();
    sptr<UsbTransferCallbackImpl> callback = new UsbTransferCallbackImpl(remote);

    HDI::Usb::V2_0::USBTransferInfo info;
    info.endpoint = VUSB_HEX_01;
    info.flags = 0;
    info.type = 0;
    info.timeOut = VUSB_VALUE_e100;
    info.length = payload.size();
    info.userData = VUSB_HEX_5678;
    info.numIsoPackets = 0;
    HDI::Usb::V2_0::UsbDev dev {VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR};
    EXPECT_EQ(bus_->Host()->UsbSubmitTransfer(dev, info, callback, ashmem), HDF_SUCCESS);
    EXPECT_EQ(remote->count_, 1);
    EXPECT_EQ(remote->code_, UsbdStubCallBack::CMD_USBD_TRANSFER_CALLBACK_WRITE);
    EXPECT_EQ(bus_->DrainOut(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_01), payload);
    ashmem->UnmapAshmem();
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(TransferCallbackTest, Callback_SubmitNoDevice_007, TestSize.Level1)
{
    sptr<Ashmem> ashmem = Ashmem::CreateAshmem("vusb_cb_n", VUSB_VALUE_e32);
    ASSERT_NE(ashmem, nullptr);
    sptr<RecordingRemote> remote = new RecordingRemote();
    sptr<UsbTransferCallbackImpl> callback = new UsbTransferCallbackImpl(remote);
    HDI::Usb::V2_0::USBTransferInfo info;
    info.endpoint = VUSB_HEX_82;
    info.length = VUSB_VALUE_e32;
    HDI::Usb::V2_0::UsbDev dev {VUSB_VALUE_e5, VUSB_VALUE_e5};
    EXPECT_NE(bus_->Host()->UsbSubmitTransfer(dev, info, callback, ashmem), HDF_SUCCESS);
    // The fake still delivers one (failed) completion callback for an unknown device.
    EXPECT_EQ(remote->count_, 1);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
