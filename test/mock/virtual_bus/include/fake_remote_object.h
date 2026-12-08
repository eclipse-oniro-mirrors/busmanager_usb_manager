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

#ifndef FAKE_REMOTE_OBJECT_H
#define FAKE_REMOTE_OBJECT_H

#include <string>

#include "ipc_object_stub.h"

namespace OHOS {
namespace USB {
namespace Virtual {
// Minimal local IRemoteObject for service APIs that register a death recipient on
// the caller. IPCObjectStub reports failure for those operations, so the two
// death-recipient hooks are overridden to behave like a live remote object.
class FakeRemoteObject : public IPCObjectStub {
public:
    FakeRemoteObject() : IPCObjectStub(u"OHOS.USB.Virtual.FakeRemoteObject") {}
    ~FakeRemoteObject() override = default;

    bool AddDeathRecipient(const sptr<DeathRecipient> &recipient) override
    {
        (void)recipient;
        return true;
    }

    bool RemoveDeathRecipient(const sptr<DeathRecipient> &recipient) override
    {
        (void)recipient;
        return true;
    }
};
} // namespace Virtual
} // namespace USB
} // namespace OHOS

#endif // FAKE_REMOTE_OBJECT_H
