/*
 * Copyright (C) 2024 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "ringtone_subscriber_test.h"

#include "common_event_support.h"
#define private public
#include "ringtone_subscriber.h"
#undef private

using namespace std;
using namespace OHOS;
using namespace testing::ext;

namespace OHOS {
namespace Media {
void RingtonesublUnitTest::SetUpTestCase() {}

void RingtonesublUnitTest::TearDownTestCase() {}

// SetUp:Execute before each test case
void RingtonesublUnitTest::SetUp() {}

void RingtonesublUnitTest::TearDown(void) {}

HWTEST_F(RingtonesublUnitTest, subscriber_Subscribe_test_001, TestSize.Level0)
{
    bool ret = RingtoneSubscriber::Subscribe();
    EXPECT_EQ(ret, true);
}

// OnReceiveEvent 仅打印日志，无返回值与可观测副作用，且本工程编译关闭异常（禁止 try/EXPECT_NO_THROW），
// 无法构造有效断言，故不生成该接口用例（按有效性规范：宁可不生成，也不生成无效用例）。
} // namespace Media
} // namespace OHOS
