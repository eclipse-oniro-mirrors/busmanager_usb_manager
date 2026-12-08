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

#include <fcntl.h>
#include <gtest/gtest.h>
#include <unistd.h>

#include <string>
#include <vector>

#include "string_ex.h"
#include "usb_errors.h"
#include "usb_service.h"
#include "vusb_fixture.h"

using namespace testing::ext;
using namespace OHOS::USB;

namespace OHOS {
namespace USB {
namespace Virtual {
class DumpTest : public VirtualBusTest {};

namespace {
std::vector<std::u16string> Args(const std::vector<std::string> &args)
{
    std::vector<std::u16string> out;
    for (const auto &arg : args) {
        out.push_back(OHOS::Str8ToStr16(arg));
    }
    return out;
}
} // namespace

HWTEST_F(DumpTest, Dump_HostAllDevices_001, TestSize.Level1)
{
    ASSERT_TRUE(AttachDevice(CreateMassStorage()));
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->Dump(fd, Args({USB_HOST, "-a"})), UEC_OK);
    close(fd);
}

HWTEST_F(DumpTest, Dump_HostMissingArg_002, TestSize.Level1)
{
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->Dump(fd, Args({USB_HOST})), UEC_SERVICE_INVALID_VALUE);
    close(fd);
}

HWTEST_F(DumpTest, Dump_Device_003, TestSize.Level1)
{
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->Dump(fd, Args({USB_DEVICE})), UEC_OK);
    close(fd);
}

HWTEST_F(DumpTest, Dump_Port_004, TestSize.Level1)
{
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->Dump(fd, Args({USB_PORT})), UEC_OK);
    close(fd);
}

HWTEST_F(DumpTest, Dump_Help_005, TestSize.Level1)
{
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->Dump(fd, Args({USB_HELP})), UEC_OK);
    close(fd);
}

HWTEST_F(DumpTest, Dump_SerialList_006, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->Dump(fd, Args({USB_LIST})), UEC_OK);
    close(fd);
}

HWTEST_F(DumpTest, Dump_SerialAttribute_007, TestSize.Level1)
{
    bus_->AddSerialPort(VUSB_PORT_ID_SECOND, VUSB_SERIAL_VENDOR_ID, VUSB_SERIAL_PRODUCT_ID, "SERIAL-001");
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->Dump(fd, Args({USB_GETT})), UEC_OK);
    close(fd);
}

HWTEST_F(DumpTest, Dump_InvalidArgument_008, TestSize.Level1)
{
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->Dump(fd, Args({"not_a_command"})), UEC_OK);
    close(fd);
}

HWTEST_F(DumpTest, Dump_EmptyArgs_009, TestSize.Level1)
{
    int32_t fd = open("/dev/null", O_WRONLY);
    ASSERT_GE(fd, 0);
    EXPECT_EQ(service_->Dump(fd, {}), UEC_SERVICE_INVALID_VALUE);
    close(fd);
}

HWTEST_F(DumpTest, Dump_InvalidFd_010, TestSize.Level1)
{
    EXPECT_EQ(service_->Dump(-1, Args({USB_HELP})), UEC_SERVICE_INVALID_VALUE);
}
} // namespace Virtual
} // namespace USB
} // namespace OHOS
