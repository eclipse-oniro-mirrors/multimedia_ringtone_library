/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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
#define MLOG_TAG "FileExtUnitTest"

#include "ringtone_scan_executor_test.h"

#include "ringtone_db_const.h"
#include "ringtone_errno.h"
#include "ringtone_log.h"
#include "ringtone_mimetype_utils.h"
#include "ringtone_scan_executor.h"
#include "ringtone_unittest_utils.h"
#include "ringtone_type.h"
#include <thread>

using namespace std;
using namespace OHOS;
using namespace testing::ext;

namespace OHOS {
namespace Media {
void RingtoneScanExecutorTest::SetUpTestCase() {}

void RingtoneScanExecutorTest::TearDownTestCase() {}

void RingtoneScanExecutorTest::SetUp() {}

void RingtoneScanExecutorTest::TearDown(void) {}


HWTEST_F(RingtoneScanExecutorTest, ringtonelib_Commit_test_001, TestSize.Level0)
{
    shared_ptr<RingtoneScanExecutor> ringtonescanexecutor = make_shared<RingtoneScanExecutor>();
    EXPECT_NE(ringtonescanexecutor, nullptr);
    // Given: 真实扫描对象（不将 activeThread_ 人为固定为不触发线程创建的值）
    std::shared_ptr<RingtoneScannerObj> scanner =
        make_shared<RingtoneScannerObj>("/sys_prod/resource/media", nullptr, RingtoneScannerObj::FILE);
    ringtonescanexecutor->Start();
    // When: 提交扫描任务
    int32_t ret = ringtonescanexecutor->Commit(scanner);
    EXPECT_EQ(ret, 0);
    // Then: activeThread_ == 0 时 Commit 应创建 worker 线程消费任务。
    // 注意：Commit 返回后与 worker 抢锁 pop 的先后顺序不确定（worker pop 时即做 activeThread_--），
    // 不能在 Commit 后立刻断言 activeThread_ 的精确值（存在读到 0 的竞态）。
    // 改为有界轮询等待"队列被消费且活动线程归零"：若 Commit 未创建 worker，队列永远不会被消费，
    // 轮询必然超时失败——线程创建的副作用由此可确定性验证，且判定本身对竞态鲁棒。
    bool drained = false;
    for (int i = 0; i < 100; i++) {
        {
            std::lock_guard<std::mutex> lock(ringtonescanexecutor->queueMtx_);
            drained = ringtonescanexecutor->queue_.empty() && (ringtonescanexecutor->activeThread_ == 0);
        }
        if (drained) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    EXPECT_TRUE(drained);
    // Then: worker 扫描结束后会在锁内置位 isScanFinished 并 notify，Stop 的谓词 wait 必然返回，
    // 直接同步调用即可（不需要人为干预谓词变量，避免与 worker 的时序耦合）。
    ringtonescanexecutor->Stop();
    EXPECT_TRUE(*ringtonescanexecutor->stopFlag_);
}

HWTEST_F(RingtoneScanExecutorTest, ringtonelib_Commit_MaxThread_test_001, TestSize.Level0)
{
    shared_ptr<RingtoneScanExecutor> ringtonescanexecutor = make_shared<RingtoneScanExecutor>();
    ASSERT_NE(ringtonescanexecutor, nullptr);
    // Given: 活动线程数已达到上限（MAX_THREAD == 4）
    const size_t maxThread = 4;
    ringtonescanexecutor->activeThread_ = maxThread;
    std::shared_ptr<RingtoneScannerObj> scanner =
        make_shared<RingtoneScannerObj>("/sys_prod/resource/media", nullptr, RingtoneScannerObj::FILE);
    // When: 达到上限时提交任务
    int32_t ret = ringtonescanexecutor->Commit(scanner);
    EXPECT_EQ(ret, 0);
    // Then: 任务入队但不再创建新线程，活动线程数不变
    {
        std::lock_guard<std::mutex> lock(ringtonescanexecutor->queueMtx_);
        EXPECT_EQ(ringtonescanexecutor->queue_.size(), static_cast<size_t>(1));
        EXPECT_EQ(ringtonescanexecutor->activeThread_, maxThread);
        // 清理：无 worker 消费，手动清空队列并置完成标志
        while (!ringtonescanexecutor->queue_.empty()) {
            ringtonescanexecutor->queue_.pop();
        }
        ringtonescanexecutor->isScanFinished = true;
    }
}

HWTEST_F(RingtoneScanExecutorTest, ringtonelib_Commit_MultiTask_test_001, TestSize.Level0)
{
    shared_ptr<RingtoneScanExecutor> ringtonescanexecutor = make_shared<RingtoneScanExecutor>();
    ASSERT_NE(ringtonescanexecutor, nullptr);
    ringtonescanexecutor->Start();
    // Given: 连续提交两个扫描任务
    std::shared_ptr<RingtoneScannerObj> scannerOne =
        make_shared<RingtoneScannerObj>("/sys_prod/resource/media", nullptr, RingtoneScannerObj::FILE);
    std::shared_ptr<RingtoneScannerObj> scannerTwo =
        make_shared<RingtoneScannerObj>("/sys_prod/resource/media", nullptr, RingtoneScannerObj::FILE);
    EXPECT_EQ(ringtonescanexecutor->Commit(scannerOne), 0);
    EXPECT_EQ(ringtonescanexecutor->Commit(scannerTwo), 0);
    // Then: worker 逐一消费后队列清空、活动线程数归零
    bool drained = false;
    for (int i = 0; i < 20; i++) {
        {
            std::lock_guard<std::mutex> lock(ringtonescanexecutor->queueMtx_);
            drained = ringtonescanexecutor->queue_.empty() && (ringtonescanexecutor->activeThread_ == 0);
        }
        if (drained) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    EXPECT_TRUE(drained);
    ringtonescanexecutor->Stop();
}

HWTEST_F(RingtoneScanExecutorTest, ringtonelib_Stop_NoTask_test_001, TestSize.Level0)
{
    shared_ptr<RingtoneScanExecutor> ringtonescanexecutor = make_shared<RingtoneScanExecutor>();
    ASSERT_NE(ringtonescanexecutor, nullptr);
    // Given: 未启动、无任务、初始 isScanFinished 为 true
    EXPECT_TRUE(ringtonescanexecutor->isScanFinished);
    // When: 直接调用 Stop()，谓词已满足应立即返回而非阻塞
    ringtonescanexecutor->Stop();
    // Then: 停止标志置位且队列为空
    EXPECT_TRUE(*ringtonescanexecutor->stopFlag_);
    EXPECT_TRUE(ringtonescanexecutor->queue_.empty());
}
} // namespace Media
} // namespace OHOS
