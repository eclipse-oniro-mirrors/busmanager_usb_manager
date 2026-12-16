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

#include "parcel.h"
#include "struct_parcel.h"
#include "vusb_test_constants.h"

using namespace testing::ext;
using namespace OHOS;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace {
HDI::Usb::V1_2::UsbIsoPacketDescriptor MakeIso12(int32_t length, int32_t actual, int32_t status)
{
    HDI::Usb::V1_2::UsbIsoPacketDescriptor descriptor {length, actual, status};
    return descriptor;
}
} // namespace

class ParcelTest : public testing::Test {};

HWTEST_F(ParcelTest, Parcel_IsoRoundTrip_001, TestSize.Level1)
{
    UsbIsoParcel parcelIn;
    parcelIn.isoInfo = MakeIso12(VUSB_VALUE_e64, VUSB_VALUE_e32, 1);
    Parcel parcel;
    ASSERT_TRUE(parcelIn.Marshalling(parcel));
    parcel.RewindRead(0);
    sptr<UsbIsoParcel> parcelOut = UsbIsoParcel::Unmarshalling(parcel);
    ASSERT_NE(parcelOut, nullptr);
    EXPECT_EQ(parcelOut->isoInfo.isoLength, VUSB_MEM_SIZE);
    EXPECT_EQ(parcelOut->isoInfo.isoActualLength, VUSB_VALUE_e32);
    EXPECT_EQ(parcelOut->isoInfo.isoStatus, 1);
}

HWTEST_F(ParcelTest, Parcel_IsoTruncated_002, TestSize.Level1)
{
    Parcel parcel;
    ASSERT_TRUE(parcel.WriteInt32(VUSB_VALUE_e64));
    parcel.RewindRead(0);
    EXPECT_EQ(UsbIsoParcel::Unmarshalling(parcel), nullptr);
}

HWTEST_F(ParcelTest, Parcel_IsoVecRoundTrip_003, TestSize.Level1)
{
    UsbIsoVecParcel parcelIn;
    parcelIn.isoInfoVec = {MakeIso12(VUSB_VALUE_e8, VUSB_VALUE_e8, 0), MakeIso12(VUSB_VALUE_e16, VUSB_VALUE_e12, -1),
        MakeIso12(VUSB_VALUE_e32, 0, VUSB_VALUE_e2)};
    Parcel parcel;
    ASSERT_TRUE(parcelIn.Marshalling(parcel));
    parcel.RewindRead(0);
    sptr<UsbIsoVecParcel> parcelOut = UsbIsoVecParcel::Unmarshalling(parcel);
    ASSERT_NE(parcelOut, nullptr);
    ASSERT_EQ(parcelOut->isoInfoVec.size(), 3u);
    EXPECT_EQ(parcelOut->isoInfoVec[0].isoLength, VUSB_VALUE_e8);
    EXPECT_EQ(parcelOut->isoInfoVec[1].isoActualLength, VUSB_VALUE_e12);
    EXPECT_EQ(parcelOut->isoInfoVec[VUSB_VALUE_e2].isoStatus, VUSB_VALUE_e2);
}

HWTEST_F(ParcelTest, Parcel_IsoVecEmpty_004, TestSize.Level1)
{
    UsbIsoVecParcel parcelIn;
    Parcel parcel;
    ASSERT_TRUE(parcelIn.Marshalling(parcel));
    parcel.RewindRead(0);
    sptr<UsbIsoVecParcel> parcelOut = UsbIsoVecParcel::Unmarshalling(parcel);
    ASSERT_NE(parcelOut, nullptr);
    EXPECT_TRUE(parcelOut->isoInfoVec.empty());
}

HWTEST_F(ParcelTest, Parcel_PassIsoRoundTrip_005, TestSize.Level1)
{
    UsbPassIsoParcel parcelIn;
    parcelIn.isoInfo = HDI::Usb::V2_0::UsbIsoPacketDescriptor {VUSB_VALUE_e128, VUSB_MEM_SIZE, VUSB_VALUE_e3};
    Parcel parcel;
    ASSERT_TRUE(parcelIn.Marshalling(parcel));
    parcel.RewindRead(0);
    sptr<UsbPassIsoParcel> parcelOut = UsbPassIsoParcel::Unmarshalling(parcel);
    ASSERT_NE(parcelOut, nullptr);
    EXPECT_EQ(parcelOut->isoInfo.isoLength, VUSB_VALUE_e128);
    EXPECT_EQ(parcelOut->isoInfo.isoActualLength, VUSB_MEM_SIZE);
    EXPECT_EQ(parcelOut->isoInfo.isoStatus, VUSB_VALUE_e3);
}

HWTEST_F(ParcelTest, Parcel_PassIsoVecRoundTrip_006, TestSize.Level1)
{
    UsbPassIsoVecParcel parcelIn;
    parcelIn.isoInfoVec = {
        HDI::Usb::V2_0::UsbIsoPacketDescriptor {VUSB_TEST_BUS_NUM, VUSB_TEST_DEV_ADDR, VUSB_VALUE_e3}
    };
    Parcel parcel;
    ASSERT_TRUE(parcelIn.Marshalling(parcel));
    parcel.RewindRead(0);
    sptr<UsbPassIsoVecParcel> parcelOut = UsbPassIsoVecParcel::Unmarshalling(parcel);
    ASSERT_NE(parcelOut, nullptr);
    ASSERT_EQ(parcelOut->isoInfoVec.size(), 1u);
    EXPECT_EQ(parcelOut->isoInfoVec[0].isoLength, 1);
}
} // namespace USB
} // namespace OHOS
