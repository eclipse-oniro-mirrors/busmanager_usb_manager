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
#include <unistd.h>

#include <vector>

#include "hdf_base.h"
#include "ipc_object_stub.h"
#include "message_option.h"
#include "message_parcel.h"
#include "usb_bulkcallback_impl.h"
#include "usb_errors.h"
#include "usbd_bulk_callback.h"
#include "usbd_bulkcallback_impl.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
namespace {
class BulkRecordingRemote : public OHOS::IPCObjectStub {
public:
    BulkRecordingRemote() : OHOS::IPCObjectStub(u"UsbdBulkCallback.V1_2") {}
    ~BulkRecordingRemote() override = default;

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

class BulkCallbackTest : public VirtualBusTest {};

HWTEST_F(BulkCallbackTest, Bulk_UsbCallbacks_001, TestSize.Level1)
{
    sptr<BulkRecordingRemote> remote = new BulkRecordingRemote();
    UsbBulkCallbackImpl impl(remote);
    EXPECT_EQ(impl.OnBulkReadCallback(0, VUSB_VALUE_e4), UEC_OK);
    EXPECT_EQ(remote->count_, 1);
    EXPECT_EQ(remote->code_, UsbdBulkCallBack::CMD_USBD_BULK_CALLBACK_READ);
    EXPECT_EQ(impl.OnBulkWriteCallback(0, VUSB_VALUE_e8), UEC_OK);
    EXPECT_EQ(remote->count_, VUSB_VALUE_e2);
    EXPECT_EQ(remote->code_, UsbdBulkCallBack::CMD_USBD_BULK_CALLBACK_WRITE);
}

HWTEST_F(BulkCallbackTest, Bulk_DeviceCallbacks_002, TestSize.Level1)
{
    sptr<BulkRecordingRemote> remote = new BulkRecordingRemote();
    UsbdBulkCallbackImpl impl(remote);
    EXPECT_EQ(impl.OnBulkReadCallback(0, VUSB_VALUE_e16), UEC_OK);
    EXPECT_EQ(impl.OnBulkWriteCallback(0, VUSB_VALUE_e32), UEC_OK);
    EXPECT_EQ(remote->count_, VUSB_VALUE_e2);
}

HWTEST_F(BulkCallbackTest, Bulk_NullRemote_003, TestSize.Level1)
{
    UsbBulkCallbackImpl usbImpl(nullptr);
    EXPECT_EQ(usbImpl.OnBulkReadCallback(0, 0), UEC_SERVICE_INVALID_VALUE);
    EXPECT_EQ(usbImpl.OnBulkWriteCallback(0, 0), UEC_SERVICE_INVALID_VALUE);
    UsbdBulkCallbackImpl devImpl(nullptr);
    EXPECT_EQ(devImpl.OnBulkReadCallback(0, 0), UEC_SERVICE_INVALID_VALUE);
    EXPECT_EQ(devImpl.OnBulkWriteCallback(0, 0), UEC_SERVICE_INVALID_VALUE);
}

HWTEST_F(BulkCallbackTest, Bulk_ServiceReadWrite_004, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);

    sptr<BulkRecordingRemote> remote = new BulkRecordingRemote();
    ASSERT_EQ(service_->RegBulkCallback(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, remote), HDF_SUCCESS);

    sptr<Ashmem> ashmem = Ashmem::CreateAshmem("vusb_bulk", VUSB_MEM_SIZE);
    ASSERT_NE(ashmem, nullptr);
    // The service takes ownership of the passed fd, keep a dup for verification.
    int32_t dupFd = dup(ashmem->GetAshmemFd());
    ASSERT_GE(dupFd, 0);
    std::vector<uint8_t> feed = {VUSB_HEX_31, VUSB_HEX_32, VUSB_HEX_33};
    bus_->FeedIn(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_HEX_82, feed);
    EXPECT_EQ(service_->BulkRead(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, ashmem->GetAshmemFd(), VUSB_MEM_SIZE),
        HDF_SUCCESS);
    EXPECT_EQ(remote->count_, 1);
    EXPECT_EQ(remote->code_, UsbdBulkCallBack::CMD_USBD_BULK_CALLBACK_READ);

    sptr<Ashmem> reader = new Ashmem(dupFd, VUSB_MEM_SIZE);
    ASSERT_NE(reader, nullptr);
    ASSERT_TRUE(reader->MapReadAndWriteAshmem());
    const void *ptr = reader->ReadFromAshmem(VUSB_VALUE_e3, 0);
    ASSERT_NE(ptr, nullptr);
    const uint8_t *bytes = static_cast<const uint8_t *>(ptr);
    EXPECT_EQ(bytes[0], VUSB_HEX_31);
    EXPECT_EQ(bytes[1], VUSB_HEX_32);
    EXPECT_EQ(bytes[VUSB_VALUE_e2], VUSB_HEX_33);
    reader->UnmapAshmem();

    EXPECT_EQ(service_->UnRegBulkCallback(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BulkCallbackTest, Bulk_ServiceCancel_005, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    ASSERT_TRUE(OpenDevice(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR));
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    sptr<BulkRecordingRemote> remote = new BulkRecordingRemote();
    ASSERT_EQ(service_->RegBulkCallback(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, remote), HDF_SUCCESS);
    EXPECT_EQ(service_->BulkCancel(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint), HDF_SUCCESS);
    EXPECT_EQ(service_->UnRegBulkCallback(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint), HDF_SUCCESS);
    EXPECT_EQ(service_->Close(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR), HDF_SUCCESS);
}

HWTEST_F(BulkCallbackTest, Bulk_NullCallbackRegister_006, TestSize.Level1)
{
    USBEndpoint endpoint = MakeEndpoint(VUSB_INTERFACE_ZERO, VUSB_ENDPOINT_IN);
    EXPECT_NE(service_->RegBulkCallback(VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, endpoint, nullptr), HDF_SUCCESS);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
