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

/*
 * Test-only minimal NAPI header.
 *
 * The usb_service sources include "usb_napi_errors.h" only for the shared
 * UsbJsErrCode enum; they never call a NAPI function. Linking the real NAPI
 * (and therefore the whole ArkTS runtime) into the service unit-test binary is
 * unnecessary, so this stub satisfies the declarations while keeping the test
 * build free of the arkcompiler/taihe toolchain.
 */
#ifndef USB_TEST_NAPI_NATIVE_API_H
#define USB_TEST_NAPI_NATIVE_API_H

#include "vusb_test_constants.h"
#include <cstddef>
#include <cstdint>

typedef struct napi_env__ *napi_env;
typedef struct napi_value__ *napi_value;
typedef struct napi_ref__ *napi_ref;
typedef struct napi_callback_info__ *napi_callback_info;
typedef int32_t napi_status;
typedef napi_value (*napi_callback)(napi_env env, napi_callback_info info);

#define napi_ok          0
#define napi_invalid_arg 1
#define NAPI_AUTO_LENGTH (static_cast<size_t>(-1))
#define NAPI_VERSION     VUSB_VALUE_e8

#endif // USB_TEST_NAPI_NATIVE_API_H
