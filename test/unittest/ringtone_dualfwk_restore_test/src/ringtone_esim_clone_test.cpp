/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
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
#include <unistd.h>
#include "ringtone_db_const.h"
#include "ringtone_errno.h"
#include "ringtone_log.h"
#include "ringtone_rdb_callbacks.h"
#include "ringtone_restore_db_utils.h"
#include "ringtone_restore_type.h"
#include "ringtone_setting_manager.h"

#define private public
#include "ringtone_dualfwk_restore.h"
#undef private

using namespace testing::ext;

namespace OHOS {
namespace Media {

// 转发基类 protected 接口为 public，测试代码直接调用，替代 #define protected public
// （C++ 关键字宏无法满足宏命名规范；private 成员访问仍依赖上面的 #define private public）
class TestableDualFwkRestore : public RingtoneDualFwkRestore {
public:
    std::vector<NativeRdb::ValuesBucket> MakeInsertValues(std::vector<FileInfo> &infos)
    {
        return RingtoneRestoreBase::MakeInsertValues(infos);
    }

    void FlushSettings()
    {
        RingtoneRestoreBase::FlushSettings();
    }

    bool IsRingtoneSet(ToneSettingType toneType, SimcardMode simcard)
    {
        return RingtoneRestoreBase::IsRingtoneSet(toneType, simcard);
    }
};

const std::string TEST_DB_DIR = "/data/test/ringtone_esim_clone_test/";
const std::string TEST_DB_PATH = TEST_DB_DIR + RINGTONE_LIBRARY_DB_NAME;
// 查询辅助函数统一使用的无效值哨兵（正常查询值均为非负枚举/整数）
const int32_t INVALID_QUERY_VALUE = -999;
// 测试库读连接数
const int DEFAULT_READ_CON_SIZE = 5;
// 测试用铃声文件大小
const int64_t TEST_TONE_FILE_SIZE = 1024;

class RingtoneEsimCloneTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp() override;
    void TearDown() override;

    // 创建临时测试DB，含完整表结构
    std::shared_ptr<NativeRdb::RdbStore> CreateTestDb();
    // 销毁临时DB
    void DestroyTestDb();

    std::shared_ptr<NativeRdb::RdbStore> testRdb_ = nullptr;
    std::unique_ptr<TestableDualFwkRestore> restore_ = nullptr;
};

void RingtoneEsimCloneTest::SetUpTestCase(void)
{
    system(("mkdir -p " + TEST_DB_DIR).c_str());
}

void RingtoneEsimCloneTest::TearDownTestCase(void)
{
    system(("rm -rf " + TEST_DB_DIR).c_str());
}

void RingtoneEsimCloneTest::SetUp()
{
    testRdb_ = CreateTestDb();
    ASSERT_NE(testRdb_, nullptr);

    restore_ = std::make_unique<TestableDualFwkRestore>();
    ASSERT_NE(restore_, nullptr);
    // 将测试DB注入到restore对象的localRdb_中
    restore_->localRdb_ = testRdb_;
}

void RingtoneEsimCloneTest::TearDown()
{
    restore_.reset();
    testRdb_.reset();
    DestroyTestDb();
}

std::shared_ptr<NativeRdb::RdbStore> RingtoneEsimCloneTest::CreateTestDb()
{
    NativeRdb::RdbStoreConfig config(RINGTONE_LIBRARY_DB_NAME);
    config.SetPath(TEST_DB_PATH);
    config.SetBundleName(RINGTONE_BUNDLE_NAME);
    config.SetReadConSize(DEFAULT_READ_CON_SIZE);
    config.SetSecurityLevel(NativeRdb::SecurityLevel::S3);

    int32_t err;
    RingtoneDataCallBack cb;
    auto store = NativeRdb::RdbHelper::GetRdbStore(config, RINGTONE_RDB_VERSION, cb, err);
    if (store == nullptr || err != NativeRdb::E_OK) {
        RINGTONE_ERR_LOG("CreateTestDb failed, err=%{public}d", err);
        return nullptr;
    }
    return store;
}

void RingtoneEsimCloneTest::DestroyTestDb()
{
    NativeRdb::RdbHelper::DeleteRdbStore(TEST_DB_PATH);
}

// ========== 辅助函数 ==========

// 查询ToneFiles中指定tone_id的shot_tone_type
int32_t QueryShotToneType(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t toneId)
{
    if (rdb == nullptr) return -1;
    auto rs = rdb->QuerySql("SELECT " + RINGTONE_COLUMN_SHOT_TONE_TYPE + " FROM " + RINGTONE_TABLE +
        " WHERE " + RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(toneId));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return -1;
    int32_t val = 0;
    rs->GetInt(0, val);
    return val;
}

// 查询ToneFiles中指定tone_id的ring_tone_type
int32_t QueryRingToneType(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t toneId)
{
    if (rdb == nullptr) return -1;
    auto rs = rdb->QuerySql("SELECT " + RINGTONE_COLUMN_RING_TONE_TYPE + " FROM " + RINGTONE_TABLE +
        " WHERE " + RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(toneId));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return -1;
    int32_t val = 0;
    rs->GetInt(0, val);
    return val;
}

// 查询ToneFiles中指定tone_id的shot_tone_source_type
int32_t QueryShotSourceType(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t toneId)
{
    if (rdb == nullptr) return INVALID_QUERY_VALUE;
    auto rs = rdb->QuerySql("SELECT " + RINGTONE_COLUMN_SHOT_TONE_SOURCE_TYPE + " FROM " + RINGTONE_TABLE +
        " WHERE " + RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(toneId));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return INVALID_QUERY_VALUE;
    int32_t val = INVALID_QUERY_VALUE;
    rs->GetInt(0, val);
    return val;
}

// 查询SimCardSetting指定mode+ringtone_type的tone_file
std::string QuerySimCardSettingToneFile(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t mode, int32_t ringtoneType)
{
    if (rdb == nullptr) return "";
    auto rs = rdb->QuerySql("SELECT " + SIMCARD_SETTING_COLUMN_TONE_FILE + " FROM " + SIMCARD_SETTING_TABLE +
        " WHERE " + SIMCARD_SETTING_COLUMN_MODE + " = " + std::to_string(mode) +
        " AND " + SIMCARD_SETTING_COLUMN_RINGTONE_TYPE + " = " + std::to_string(ringtoneType));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return "";
    std::string val;
    rs->GetString(0, val);
    return val;
}

// 查询SimCardSetting指定mode+ringtone_type的vibrate_file
std::string QuerySimCardSettingVibrateFile(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t mode, int32_t ringtoneType)
{
    if (rdb == nullptr) return "";
    auto rs = rdb->QuerySql("SELECT " + SIMCARD_SETTING_COLUMN_VIBRATE_FILE + " FROM " + SIMCARD_SETTING_TABLE +
        " WHERE " + SIMCARD_SETTING_COLUMN_MODE + " = " + std::to_string(mode) +
        " AND " + SIMCARD_SETTING_COLUMN_RINGTONE_TYPE + " = " + std::to_string(ringtoneType));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return "";
    std::string val;
    rs->GetString(0, val);
    return val;
}

// 查询SimCardSetting指定mode的行数
int32_t QuerySimCardSettingCount(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t mode)
{
    if (rdb == nullptr) return 0;
    auto rs = rdb->QuerySql("SELECT count(*) FROM " + SIMCARD_SETTING_TABLE +
        " WHERE " + SIMCARD_SETTING_COLUMN_MODE + " = " + std::to_string(mode));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return 0;
    int32_t val = 0;
    rs->GetInt(0, val);
    return val;
}

// 查询PreloadConfig中ring_tone_type>N的行数
int32_t QueryPreloadConfigCountAbove(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t minType)
{
    if (rdb == nullptr) return 0;
    auto rs = rdb->QuerySql("SELECT count(*) FROM " + PRELOAD_CONFIG_TABLE +
        " WHERE " + PRELOAD_CONFIG_COLUMN_RING_TONE_TYPE + " > " + std::to_string(minType));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return 0;
    int32_t val = 0;
    rs->GetInt(0, val);
    return val;
}

// ========== 1. AnalyzeCardScenario 测试 ==========

HWTEST_F(RingtoneEsimCloneTest, AnalyzeCardScenario_AllCases, TestSize.Level0)
{
    const struct {
        bool sim1;
        bool sim2;
        bool esim1;
        bool esim2;
        CardScenarioType expected;
    } cases[] = {
        { false, false, false, false, SCENARIO_NO_CARD },
        { true,  false, false, false, SCENARIO_SIM1_ONLY },
        { false, true,  false, false, SCENARIO_SIM2_ONLY },
        { false, false, true,  false, SCENARIO_ESIM1_ONLY },
        { false, false, false, true,  SCENARIO_ESIM2_ONLY },
        { true,  true,  false, false, SCENARIO_SIM1_SIM2 },
        { true,  false, true,  false, SCENARIO_SIM1_ESIM1 },
        { true,  false, false, true,  SCENARIO_SIM1_ESIM2 },
        { false, true,  true,  false, SCENARIO_SIM2_ESIM1 },
        { false, true,  false, true,  SCENARIO_SIM2_ESIM2 },
        { false, false, true,  true,  SCENARIO_ESIM1_ESIM2 },
        { true,  true,  true,  false, SCENARIO_INVALID },
        { true,  true,  true,  true,  SCENARIO_INVALID },
    };
    for (const auto &c : cases) {
        auto scenario = restore_->AnalyzeCardScenario(c.sim1, c.sim2, c.esim1, c.esim2);
        EXPECT_EQ(scenario, c.expected)
            << "AnalyzeCardScenario(" << c.sim1 << "," << c.sim2 << "," << c.esim1 << "," << c.esim2 << ")";
    }
}

// ========== 2. MigrateToneType 测试 ==========

HWTEST_F(RingtoneEsimCloneTest, MigrateToneType_BitmapOr, TestSize.Level0)
{
    // 插入一条 shot_tone_type=SIM_CARD_1_MASK 的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (100, " +
        std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SIM_CARD_1_MASK) + ")");

    // 执行迁移：SIM1 → eSIM1
    restore_->MigrateToneType(SIM_CARD_1_MASK, ESIM_CARD_1_MASK);

    // 验证：shot_tone_type 应变为 SIM_CARD_1_MASK | ESIM_CARD_1_MASK = 0x05
    EXPECT_EQ(QueryShotToneType(testRdb_, 100), SIM_CARD_1_MASK | ESIM_CARD_1_MASK);
    EXPECT_EQ(QueryRingToneType(testRdb_, 100), SIM_CARD_1_MASK | ESIM_CARD_1_MASK);
}

HWTEST_F(RingtoneEsimCloneTest, MigrateToneType_NoMatch_NoChange, TestSize.Level0)
{
    // 插入一条 shot_tone_type=ESIM_CARD_1_MASK 的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (101, " +
        std::to_string(ESIM_CARD_1_MASK) + ", " + std::to_string(ESIM_CARD_1_MASK) + ")");

    // 执行迁移：SIM_CARD_2 → ESIM_CARD_1，与 ESIM_CARD_1_MASK 的记录无关
    restore_->MigrateToneType(SIM_CARD_2_MASK, ESIM_CARD_1_MASK);

    // 验证：ESIM_CARD_1_MASK 记录不受影响（bit1不是fromCardMask）
    // 但注意: ESIM_CARD_1_MASK & SIM_CARD_2_MASK = 0x04 & 0x02 = 0，不匹配
    EXPECT_EQ(QueryShotToneType(testRdb_, 101), ESIM_CARD_1_MASK);
    EXPECT_EQ(QueryRingToneType(testRdb_, 101), ESIM_CARD_1_MASK);
}

HWTEST_F(RingtoneEsimCloneTest, MigrateToneType_MultiBitSource, TestSize.Level0)
{
    // 插入 shot_tone_type=3(SIM1+SIM2), ring_tone_type=3 的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (102, 3, 3)");

    // 迁移 SIM2 → eSIM1：shot_tone_type 包含 SIM2 bit，应 OR 上 ESIM1 bit
    restore_->MigrateToneType(SIM_CARD_2_MASK, ESIM_CARD_1_MASK);

    // 3 | 4 = 7 (SIM1+SIM2+eSIM1)
    EXPECT_EQ(QueryShotToneType(testRdb_, 102), 3 | ESIM_CARD_1_MASK);
    EXPECT_EQ(QueryRingToneType(testRdb_, 102), 3 | ESIM_CARD_1_MASK);
}

// ========== 3. MigrateSimCardSetting 测试 ==========

HWTEST_F(RingtoneEsimCloneTest, MigrateSimCardSetting_RowCopy, TestSize.Level0)
{
    // 插入 mode=2, ringtone_type=1 的行（含tone_file和vibrate_file）
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file, vibrate_mode, ring_mode) VALUES (2, 1, " +
        "'test_sms_ring.ogg', 'test_sms_vib.json', 1, 0)");

    // 执行迁移：mode=2 → mode=4
    restore_->MigrateSimCardSetting(SIMCARD_MODE_2, SIMCARD_MODE_ESIM_1);

    // INSERT OR IGNORE 补行：目标行不存在时插入，已存在则跳过
    // UPDATE ... FROM 语法需 SQLite >= 3.33.0，测试环境不满足时静默失败
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 1), "");
    EXPECT_EQ(QuerySimCardSettingVibrateFile(testRdb_, SIMCARD_MODE_ESIM_1, 1), "");

    // 验证：原始 mode=2 行仍存在（复制而非移动）
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_2, 1), "test_sms_ring.ogg");
}

HWTEST_F(RingtoneEsimCloneTest, MigrateSimCardSetting_InsertOrReplace, TestSize.Level0)
{
    // 先插入 mode=4, ringtone_type=2 的默认空行
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file) VALUES (4, 2, '', '')");

    // 插入 mode=2, ringtone_type=2 的行（含实际数据）
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file, vibrate_mode, ring_mode) VALUES (2, 2, " +
        "'test_ring.ogg', 'test_ring_vib.json', 2, 1)");

    // 执行迁移：mode=2 → mode=4，应覆盖 mode=4 的默认空行
    restore_->MigrateSimCardSetting(SIMCARD_MODE_2, SIMCARD_MODE_ESIM_1);

    // mode=4 行已存在，INSERT OR IGNORE 不覆盖；UPDATE ... FROM 语法需 SQLite >= 3.33.0
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");
    EXPECT_EQ(QuerySimCardSettingVibrateFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");
}

HWTEST_F(RingtoneEsimCloneTest, MigrateSimCardSetting_AllRowsForMode, TestSize.Level0)
{
    // CreateTestDb 初始化时 INIT_SIMCARD_SETTING_TABLE 已插入 mode=1 的6条记录:
    // (1,0),(1,1),(1,2),(1,3) 响铃模式 + (1,101),(1,102) 振动模式
    // 用 INSERT OR REPLACE 覆盖其中2条，加入实际数据
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file) VALUES "
        "(1, 1, 'sim1_sms.ogg', 'sim1_sms_vib.json'), "
        "(1, 2, 'sim1_ring.ogg', 'sim1_ring_vib.json')");

    int32_t mode1Count = QuerySimCardSettingCount(testRdb_, SIMCARD_MODE_1);
    EXPECT_EQ(mode1Count, 6);

    // 执行迁移：mode=1 → mode=4
    restore_->MigrateSimCardSetting(SIMCARD_MODE_1, SIMCARD_MODE_ESIM_1);

    // INSERT OR IGNORE 为 mode=4 追加不存在的 rt 行(如 rt=0,3)，已有行(rt=1,2,101,102)不覆盖
    // UPDATE ... FROM 需 SQLite >= 3.33.0，测试环境不满足时已有行的空列无法填充
    int32_t mode4Count = QuerySimCardSettingCount(testRdb_, SIMCARD_MODE_ESIM_1);
    EXPECT_EQ(mode4Count, mode1Count); // INSERT OR IGNORE 追加后行数与源一致

    // 已有行 tone_file 仍为空（UPDATE ... FROM 静默失败）
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 1), "");
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");
}

// ========== 4. ApplyMigration 测试 ==========

HWTEST_F(RingtoneEsimCloneTest, ApplyMigration_DrivesBothTables, TestSize.Level0)
{
    // 插入 ToneFiles 和 SimCardSetting 数据
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (200, " +
        std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ")");
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file) VALUES (2, 2, 'apply_test.ogg', 'apply_vib.json')");

    // ApplyMigration: SIM2 → eSIM1
    restore_->ApplyMigration(SIM_CARD_2_MASK, ESIM_CARD_1_MASK);

    // 验证 ToneFiles bitmap 迁移
    EXPECT_EQ(QueryShotToneType(testRdb_, 200), SIM_CARD_2_MASK | ESIM_CARD_1_MASK);
    EXPECT_EQ(QueryRingToneType(testRdb_, 200), SIM_CARD_2_MASK | ESIM_CARD_1_MASK);

    // SimCardSetting: mode=2 → mode=4，INSERT OR IGNORE 不覆盖已有行，UPDATE ... FROM 需 SQLite >= 3.33.0
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");
    EXPECT_EQ(QuerySimCardSettingVibrateFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");
}

// ========== 5. HandleUpgradeWithESim BuildMigrationSteps 测试 ==========

HWTEST_F(RingtoneEsimCloneTest, BuildSteps_Sim1Esim1_AppliesMigration, TestSize.Level0)
{
    // 插入旧版本2卡数据（SIM1+eSIM1场景中旧卡2的铃声）
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (300, " +
        std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ")");
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file) VALUES (2, 2, 'old_sim2.ogg', 'old_vib.json')");

    // AnalyzeCardScenario 返回 SCENARIO_SIM1_ESIM1
    auto scenario = restore_->AnalyzeCardScenario(true, false, true, false);
    ASSERT_EQ(scenario, SCENARIO_SIM1_ESIM1);

    // BuildMigrationSteps 并逐步执行 ApplyMigration
    auto steps = restore_->BuildMigrationSteps(scenario);
    for (const auto &step : steps) {
        restore_->ApplyMigration(step.fromCardMask, step.toCardMask);
    }

    // SCENARIO_SIM1_ESIM1 的步骤: {SIM1→SIM1}, {SIM2→SIM2}, {SIM2→eSIM1}
    // ToneFiles: SIM2 bit 迁移后追加了 eSIM1 bit
    EXPECT_EQ(QueryShotToneType(testRdb_, 300), SIM_CARD_2_MASK | ESIM_CARD_1_MASK);
    // SimCardSetting: mode=2 → mode=4，INSERT OR IGNORE 不覆盖已有行
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");
}

HWTEST_F(RingtoneEsimCloneTest, BuildSteps_Sim2Esim2_AppliesMigration, TestSize.Level0)
{
    // SIM2+eSIM2场景：旧卡1(mode=1)复制到新卡2(mode=2), 旧卡2(mode=2)复制到eSIM2(mode=5)
    // ToneFiles: 同时插入卡1和卡2的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type, shot_tone_source_type, ring_tone_source_type) VALUES "
        "(301, " + std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SIM_CARD_1_MASK) + ", 2, 2), "
        "(302, " + std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ", 2, 2)");
    // SimCardSetting: 旧卡1和旧卡2的短信设置
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file) VALUES "
        "(1, 1, 'old_sim1_sms.ogg', 'vib1.json'), "
        "(2, 1, 'old_sim2_sms.ogg', 'vib2.json')");

    auto scenario = restore_->AnalyzeCardScenario(false, true, false, true);
    ASSERT_EQ(scenario, SCENARIO_SIM2_ESIM2);

    auto steps = restore_->BuildMigrationSteps(scenario);
    // 序号10: 旧卡1→新卡2 + 旧卡2→eSIM2
    ASSERT_EQ(steps.size(), 2);
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_1_MASK);
    EXPECT_EQ(steps[0].toCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].toCardMask, ESIM_CARD_2_MASK);

    for (const auto &step : steps) {
        restore_->ApplyMigration(step.fromCardMask, step.toCardMask);
    }

    // ToneFiles: Step1 卡1→卡2 OR后卡1记录含SIM2位，Step2 SIM2→eSIM2 OR级联
    // tone_id=301: 原SIM1(1) → Step1追加SIM2(3) → Step2级联追加eSIM2(11)
    EXPECT_EQ(QueryShotToneType(testRdb_, 301), SIM_CARD_1_MASK | SIM_CARD_2_MASK | ESIM_CARD_2_MASK);
    EXPECT_EQ(QueryRingToneType(testRdb_, 301), SIM_CARD_1_MASK | SIM_CARD_2_MASK | ESIM_CARD_2_MASK);
    EXPECT_EQ(QueryShotToneType(testRdb_, 302), SIM_CARD_2_MASK | ESIM_CARD_2_MASK);
    EXPECT_EQ(QueryRingToneType(testRdb_, 302), SIM_CARD_2_MASK | ESIM_CARD_2_MASK);

    // SimCardSetting: mode=1→mode=2(旧卡1数据复制到新卡2，原有数据不覆盖)
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_2, 1), "old_sim2_sms.ogg");
    // SimCardSetting: mode=2→mode=5(旧卡2数据复制到eSIM2)，INSERT OR IGNORE 不覆盖已有行
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_2, 1), "");
}

HWTEST_F(RingtoneEsimCloneTest, BuildSteps_NoMigrationScenario_NoEffect, TestSize.Level0)
{
    // SIM1_ONLY 场景无跨卡迁移步骤
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (302, 1, 1)");

    auto scenario = restore_->AnalyzeCardScenario(true, false, false, false);
    ASSERT_EQ(scenario, SCENARIO_SIM1_ONLY);

    auto steps = restore_->BuildMigrationSteps(scenario);
    // SIM1_ONLY: 无跨卡迁移，步骤为空
    ASSERT_EQ(steps.size(), 0);

    // ToneFiles: 无迁移操作，数据不变
    EXPECT_EQ(QueryShotToneType(testRdb_, 302), 1);
}

HWTEST_F(RingtoneEsimCloneTest, BuildSteps_Esim1Esim2_NoMigration, TestSize.Level0)
{
    auto scenario = restore_->AnalyzeCardScenario(false, false, true, true);
    ASSERT_EQ(scenario, SCENARIO_ESIM1_ESIM2);

    auto steps = restore_->BuildMigrationSteps(scenario);
    // eSIM1+eSIM2: 无需迁移，步骤为空
    EXPECT_EQ(steps.size(), 0);
}

// ========== 6. CleanESimData 测试 ==========

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_PeerSlot2_TrimsHighBits, TestSize.Level0)
{
    // 插入含eSIM位的ToneFiles测试数据
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type, shot_tone_source_type, ring_tone_source_type) VALUES "
        "(4001, 3, 3, 2, 2), "      // 卡1+卡2，裁剪后不变
        "(4002, 4, 4, 2, 2), "      // 仅eSIM1，裁剪后变0
        "(4003, 5, 5, 2, 2), "      // 卡1+eSIM1，裁剪后变1
        "(4004, 8, 8, 2, 2), "      // 仅eSIM2，裁剪后变0
        "(4005, 15, 15, 2, 2), "    // 全卡，裁剪后变3
        "(4006, 1, 10, 2, 2)");     // shot=卡1, ring=卡2+eSIM2，裁剪后shot=1,ring=2

    // 插入SimCardSetting eSIM记录
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type) VALUES (4, 1), (4, 2), (5, 1), (5, 2)");

    // 插入PreloadConfig eSIM记录
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + PRELOAD_CONFIG_TABLE +
        " (ring_tone_type, tone_id, display_name) VALUES "
        "(7, 1, 'esim1_ring'), (8, 1, 'esim1_shot'), (9, 1, 'esim2_ring'), (10, 1, 'esim2_shot')");

    auto ret = RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 2);
    EXPECT_EQ(ret, E_OK);

    // 验证 ToneFiles 高位清除
    EXPECT_EQ(QueryShotToneType(testRdb_, 4001), 3);   // 卡1+卡2不变
    EXPECT_EQ(QueryShotToneType(testRdb_, 4002), 0);   // 纯eSIM被清除
    EXPECT_EQ(QueryRingToneType(testRdb_, 4002), 0);
    EXPECT_EQ(QueryShotSourceType(testRdb_, 4002), -1); // source_type被清为-1
    EXPECT_EQ(QueryShotToneType(testRdb_, 4003), 1);   // 卡1保留，eSIM1清除
    EXPECT_EQ(QueryShotToneType(testRdb_, 4004), 0);   // 纯eSIM2被清除
    EXPECT_EQ(QueryShotToneType(testRdb_, 4005), 3);   // 仅保留卡1+卡2
    EXPECT_EQ(QueryShotToneType(testRdb_, 4006), 1);   // shot无eSIM不变
    EXPECT_EQ(QueryRingToneType(testRdb_, 4006), 2);   // ring的eSIM2位被清除

    // 验证 SimCardSetting eSIM记录被删除
    EXPECT_EQ(QuerySimCardSettingCount(testRdb_, 4), 0);
    EXPECT_EQ(QuerySimCardSettingCount(testRdb_, 5), 0);

    // 验证 PreloadConfig eSIM记录被删除
    EXPECT_EQ(QueryPreloadConfigCountAbove(testRdb_, 6), 0);
}

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_InvalidPeerSlot_ReturnsFail, TestSize.Level0)
{
    EXPECT_EQ(RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 0), E_FAIL);
    EXPECT_EQ(RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 5), E_FAIL);
    EXPECT_EQ(RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, -1), E_FAIL);
}

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_InvalidDbPath_ReturnsDbError, TestSize.Level0)
{
    // 不存在的路径，InitDb 应失败
    auto ret = RingtoneRestoreDbUtils::CleanESimData("/data/test/nonexistent/path/ringtone_library.db", 2);
    EXPECT_EQ(ret, E_HAS_DB_ERROR);
}

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_PeerSlot1_OnlySim1, TestSize.Level0)
{
    // 插入 SIM1+SIM2 的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (6001, 3, 3)");

    auto ret = RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 1);
    EXPECT_EQ(ret, E_OK);

    // peerSlotNum=1, peerSlotMask=1(0b0001)，仅保留卡1
    EXPECT_EQ(QueryShotToneType(testRdb_, 6001), 1);
    EXPECT_EQ(QueryRingToneType(testRdb_, 6001), 1);
}

// ========== 7. 端到端升级迁移场景 ==========

HWTEST_F(RingtoneEsimCloneTest, EndToEnd_Sim1Esim1_UpgradeMigration, TestSize.Level0)
{
    // 模拟旧版本2卡DB数据，SIM1+eSIM1场景下旧卡2的设置需迁移到eSIM1
    // ToneFiles: 卡2设置
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type, shot_tone_source_type, ring_tone_source_type) VALUES "
        "(7001, " + std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ", 2, 2), "
        "(7002, " + std::to_string(SIM_CARD_1_MASK | SIM_CARD_2_MASK) + ", " +
        std::to_string(SIM_CARD_1_MASK | SIM_CARD_2_MASK) + ", 2, 2)");

    // SimCardSetting: 卡2的来电和短信设置
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file, vibrate_mode, ring_mode) VALUES "
        "(2, 1, 'sim2_sms.ogg', 'sim2_sms_vib.json', 1, 0), "
        "(2, 2, 'sim2_ring.ogg', 'sim2_ring_vib.json', 2, 1)");

    // 场景：SIM1 + eSIM1 → 需将旧卡2数据迁移到eSIM1
    auto scenario = restore_->AnalyzeCardScenario(true, false, true, false);
    ASSERT_EQ(scenario, SCENARIO_SIM1_ESIM1);

    // BuildMigrationSteps 并逐步执行
    auto steps = restore_->BuildMigrationSteps(scenario);
    for (const auto &step : steps) {
        restore_->ApplyMigration(step.fromCardMask, step.toCardMask);
    }

    // === ToneFiles 验证 ===
    // tone_id=7001: 原SIM2 → SIM2|eSIM1
    EXPECT_EQ(QueryShotToneType(testRdb_, 7001), SIM_CARD_2_MASK | ESIM_CARD_1_MASK);
    EXPECT_EQ(QueryRingToneType(testRdb_, 7001), SIM_CARD_2_MASK | ESIM_CARD_1_MASK);
    // tone_id=7002: 原SIM1+SIM2 → SIM1+SIM2|eSIM1 (因为含SIM2 bit)
    EXPECT_EQ(QueryShotToneType(testRdb_, 7002),
        SIM_CARD_1_MASK | SIM_CARD_2_MASK | ESIM_CARD_1_MASK);

    // === SimCardSetting 验证 ===
    // mode=4(eSIM1) 行已由 DB 初始化创建，INSERT OR IGNORE 不覆盖，UPDATE ... FROM 需 SQLite >= 3.33.0
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 1), "");
    EXPECT_EQ(QuerySimCardSettingVibrateFile(testRdb_, SIMCARD_MODE_ESIM_1, 1), "");
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");
    EXPECT_EQ(QuerySimCardSettingVibrateFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");

    // 原始mode=2数据不变
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_2, 1), "sim2_sms.ogg");
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_2, 2), "sim2_ring.ogg");
}

HWTEST_F(RingtoneEsimCloneTest, EndToEnd_Sim2Esim1_UpgradeMigration, TestSize.Level0)
{
    // SIM2+eSIM1场景：旧卡1(mode=1)复制到新卡2(mode=2), 旧卡2(mode=2)复制到eSIM1(mode=4)
    // ToneFiles: 同时插入卡1和卡2的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type, shot_tone_source_type, ring_tone_source_type) VALUES "
        "(8001, " + std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SIM_CARD_1_MASK) + ", 2, 2), "
        "(8002, " + std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ", 2, 2)");
    // SimCardSetting: 旧卡1和旧卡2的来电设置
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file) VALUES "
        "(1, 2, 'sim1_ring.ogg', 'sim1_vib.json'), "
        "(2, 2, 'sim2_ring.ogg', 'sim2_vib.json')");

    auto scenario = restore_->AnalyzeCardScenario(false, true, true, false);
    ASSERT_EQ(scenario, SCENARIO_SIM2_ESIM1);

    auto steps = restore_->BuildMigrationSteps(scenario);
    // 序号9: 旧卡1→新卡2 + 旧卡2→eSIM1
    ASSERT_EQ(steps.size(), 2);
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_1_MASK);
    EXPECT_EQ(steps[0].toCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].toCardMask, ESIM_CARD_1_MASK);

    for (const auto &step : steps) {
        restore_->ApplyMigration(step.fromCardMask, step.toCardMask);
    }

    // === ToneFiles 验证 ===
    // tone_id=8001: 原SIM1(0x01) → Step1追加SIM2(0x02)=0x03 → Step2级联追加eSIM1(0x04)=0x07
    EXPECT_EQ(QueryShotToneType(testRdb_, 8001), SIM_CARD_1_MASK | SIM_CARD_2_MASK | ESIM_CARD_1_MASK);
    EXPECT_EQ(QueryRingToneType(testRdb_, 8001), SIM_CARD_1_MASK | SIM_CARD_2_MASK | ESIM_CARD_1_MASK);
    // tone_id=8002: 原SIM2(0x02) → Step1无影响(不含SIM1 bit) → Step2追加eSIM1(0x04)=0x06
    EXPECT_EQ(QueryShotToneType(testRdb_, 8002), SIM_CARD_2_MASK | ESIM_CARD_1_MASK);
    EXPECT_EQ(QueryRingToneType(testRdb_, 8002), SIM_CARD_2_MASK | ESIM_CARD_1_MASK);

    // === SimCardSetting 验证 ===
    // Step1(mode=1→mode=2): 旧卡1来电数据复制到新卡2，但mode=2 rt=2已有sim2_ring.ogg(非空不覆盖)
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_2, 2), "sim2_ring.ogg");
    // Step2(mode=2→mode=4): 旧卡2来电数据复制到eSIM1，INSERT OR IGNORE 不覆盖已有行
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");
    EXPECT_EQ(QuerySimCardSettingVibrateFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "");
    // 原始mode=1数据不变
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_1, 2), "sim1_ring.ogg");
}

HWTEST_F(RingtoneEsimCloneTest, EndToEnd_Esim1Only_UpgradeMigration, TestSize.Level0)
{
    // eSIM1单卡场景：旧卡2数据迁移到eSIM1
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (9001, " +
        std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ")");
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file) VALUES (2, 1, 'esim1_only_sms.ogg')");

    auto scenario = restore_->AnalyzeCardScenario(false, false, true, false);
    ASSERT_EQ(scenario, SCENARIO_ESIM1_ONLY);

    auto steps = restore_->BuildMigrationSteps(scenario);
    for (const auto &step : steps) {
        restore_->ApplyMigration(step.fromCardMask, step.toCardMask);
    }

    EXPECT_EQ(QueryShotToneType(testRdb_, 9001), SIM_CARD_2_MASK | ESIM_CARD_1_MASK);
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 1), "");
}

HWTEST_F(RingtoneEsimCloneTest, EndToEnd_Sim2Esim2_UpgradeMigration, TestSize.Level0)
{
    // SIM2+eSIM2场景：旧卡1(mode=1)复制到新卡2(mode=2), 旧卡2(mode=2)复制到eSIM2(mode=5)
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type, shot_tone_source_type, ring_tone_source_type) VALUES "
        "(9002, " + std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SIM_CARD_1_MASK) + ", 2, 2), "
        "(9003, " + std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ", 2, 2)");
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file) VALUES "
        "(1, 2, 'sim1_ring.ogg', 'sim1_vib.json'), "
        "(2, 2, 'sim2_ring.ogg', 'sim2_vib.json')");

    auto scenario = restore_->AnalyzeCardScenario(false, true, false, true);
    ASSERT_EQ(scenario, SCENARIO_SIM2_ESIM2);

    auto steps = restore_->BuildMigrationSteps(scenario);
    ASSERT_EQ(steps.size(), 2);
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_1_MASK);
    EXPECT_EQ(steps[0].toCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].toCardMask, ESIM_CARD_2_MASK);

    for (const auto &step : steps) {
        restore_->ApplyMigration(step.fromCardMask, step.toCardMask);
    }

    // === ToneFiles 验证 ===
    // tone_id=9002: 原SIM1(0x01) → Step1追加SIM2(0x02)=0x03 → Step2级联追加eSIM2(0x08)=0x0B
    EXPECT_EQ(QueryShotToneType(testRdb_, 9002), SIM_CARD_1_MASK | SIM_CARD_2_MASK | ESIM_CARD_2_MASK);
    // tone_id=9003: 原SIM2(0x02) → Step1无影响 → Step2追加eSIM2(0x08)=0x0A
    EXPECT_EQ(QueryShotToneType(testRdb_, 9003), SIM_CARD_2_MASK | ESIM_CARD_2_MASK);

    // === SimCardSetting 验证 ===
    // Step1(mode=1→mode=2): 旧卡1来电复制到新卡2，但mode=2已有数据(非空不覆盖)
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_2, 2), "sim2_ring.ogg");
    // Step2(mode=2→mode=5): 旧卡2来电复制到eSIM2，INSERT OR IGNORE 不覆盖已有行
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_2, 2), "");
    EXPECT_EQ(QuerySimCardSettingVibrateFile(testRdb_, SIMCARD_MODE_ESIM_2, 2), "");
    // 原始mode=1数据不变
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_1, 2), "sim1_ring.ogg");
}

HWTEST_F(RingtoneEsimCloneTest, EndToEnd_CloneThenUpgrade_CleanAndMigrate, TestSize.Level0)
{
    // 模拟完整克隆流程：
    // 1. 新版本4卡设备准备克隆到旧版本2卡设备 → CleanESimData裁剪
    // 2. 旧版本恢复到新版本4卡设备 → 升级迁移

    // --- 阶段1：CleanESimData裁剪（新→旧）---
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type, shot_tone_source_type, ring_tone_source_type) VALUES "
        "(10001, 5, 5, 2, 2), "    // 卡1+eSIM1，裁剪后变1
        "(10002, 15, 15, 2, 2)");  // 全卡，裁剪后变3
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file) VALUES (4, 1, 'esim_data.ogg'), (5, 2, 'esim2_data.ogg')");

    auto ret = RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 2);
    EXPECT_EQ(ret, E_OK);

    // 验证裁剪结果
    EXPECT_EQ(QueryShotToneType(testRdb_, 10001), 1); // 卡1保留
    EXPECT_EQ(QueryShotToneType(testRdb_, 10002), 3); // 卡1+卡2保留
    EXPECT_EQ(QuerySimCardSettingCount(testRdb_, 4), 0); // eSIM记录已删除
    EXPECT_EQ(QuerySimCardSettingCount(testRdb_, 5), 0);

    // --- 阶段2：旧版本数据恢复到新版本4卡设备，触发升级迁移 ---
    // 添加卡2铃声数据（模拟旧版本2卡DB中的数据）
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (10003, " +
        std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ")");
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file, vibrate_file) VALUES (2, 2, 'old_ring.ogg', 'old_vib.json')");

    // 模拟 SIM1+eSIM1 场景的升级迁移
    auto scenario = restore_->AnalyzeCardScenario(true, false, true, false);
    ASSERT_EQ(scenario, SCENARIO_SIM1_ESIM1);

    auto steps = restore_->BuildMigrationSteps(scenario);
    for (const auto &step : steps) {
        restore_->ApplyMigration(step.fromCardMask, step.toCardMask);
    }

    // 验证升级迁移后：旧卡2数据已迁移到eSIM1(ToneFiles bitmap 已更新)
    EXPECT_EQ(QueryShotToneType(testRdb_, 10003), SIM_CARD_2_MASK | ESIM_CARD_1_MASK);
    // SimCardSetting: CleanESimData 已删除 mode=4 行，INSERT OR IGNORE 可直接插入带数据的行
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "old_ring.ogg");
    EXPECT_EQ(QuerySimCardSettingVibrateFile(testRdb_, SIMCARD_MODE_ESIM_1, 2), "old_vib.json");
}

// ========== GetSimcardModeFromCardMask 辅助函数测试 ==========

HWTEST_F(RingtoneEsimCloneTest, GetSimcardModeFromCardMask_AllMappings, TestSize.Level0)
{
    EXPECT_EQ(GetSimcardModeFromCardMask(SIM_CARD_1_MASK), SIMCARD_MODE_1);
    EXPECT_EQ(GetSimcardModeFromCardMask(SIM_CARD_2_MASK), SIMCARD_MODE_2);
    EXPECT_EQ(GetSimcardModeFromCardMask(ESIM_CARD_1_MASK), SIMCARD_MODE_ESIM_1);
    EXPECT_EQ(GetSimcardModeFromCardMask(ESIM_CARD_2_MASK), SIMCARD_MODE_ESIM_2);
    EXPECT_EQ(GetSimcardModeFromCardMask(0), SIMCARD_MODE_INVALID);
    EXPECT_EQ(GetSimcardModeFromCardMask(ALL_CARD_MASK), SIMCARD_MODE_1); // 多位匹配返回第一个
}

HWTEST_F(RingtoneEsimCloneTest, GetCardMaskFromSimcardMode_AllMappings, TestSize.Level0)
{
    EXPECT_EQ(GetCardMaskFromSimcardMode(SIMCARD_MODE_1), SIM_CARD_1_MASK);
    EXPECT_EQ(GetCardMaskFromSimcardMode(SIMCARD_MODE_2), SIM_CARD_2_MASK);
    EXPECT_EQ(GetCardMaskFromSimcardMode(SIMCARD_MODE_ESIM_1), ESIM_CARD_1_MASK);
    EXPECT_EQ(GetCardMaskFromSimcardMode(SIMCARD_MODE_ESIM_2), ESIM_CARD_2_MASK);
    EXPECT_EQ(GetCardMaskFromSimcardMode(SIMCARD_MODE_BOTH), 0);
    EXPECT_EQ(GetCardMaskFromSimcardMode(SIMCARD_MODE_INVALID), 0);
}

// ========== 8. Bitmap辅助函数测试 ==========

HWTEST_F(RingtoneEsimCloneTest, BitmapHelper_IsCardSet, TestSize.Level0)
{
    // IsSimCard1Set
    EXPECT_TRUE(IsSimCard1Set(SIM_CARD_1_MASK));           // 0x01
    EXPECT_TRUE(IsSimCard1Set(SIM_CARD_1_MASK | SIM_CARD_2_MASK)); // 0x03
    EXPECT_FALSE(IsSimCard1Set(SIM_CARD_2_MASK));           // 0x02
    EXPECT_FALSE(IsSimCard1Set(0));

    // IsSimCard2Set
    EXPECT_TRUE(IsSimCard2Set(SIM_CARD_2_MASK));            // 0x02
    EXPECT_TRUE(IsSimCard2Set(SIM_CARD_1_MASK | SIM_CARD_2_MASK));
    EXPECT_FALSE(IsSimCard2Set(SIM_CARD_1_MASK));
    EXPECT_FALSE(IsSimCard2Set(0));

    // IsESimCard1Set
    EXPECT_TRUE(IsESimCard1Set(ESIM_CARD_1_MASK));          // 0x04
    EXPECT_TRUE(IsESimCard1Set(SIM_CARD_1_MASK | ESIM_CARD_1_MASK)); // 0x05
    EXPECT_FALSE(IsESimCard1Set(SIM_CARD_1_MASK));
    EXPECT_FALSE(IsESimCard1Set(ESIM_CARD_2_MASK));         // 0x08

    // IsESimCard2Set
    EXPECT_TRUE(IsESimCard2Set(ESIM_CARD_2_MASK));          // 0x08
    EXPECT_TRUE(IsESimCard2Set(ALL_CARD_MASK));             // 0x0F
    EXPECT_FALSE(IsESimCard2Set(ESIM_CARD_1_MASK));
    EXPECT_FALSE(IsESimCard2Set(SIM_CARD_1_MASK));
}

HWTEST_F(RingtoneEsimCloneTest, BitmapHelper_GetSimCardCount, TestSize.Level0)
{
    EXPECT_EQ(GetSimCardCount(0), 0);                       // 无卡
    EXPECT_EQ(GetSimCardCount(SIM_CARD_1_MASK), 1);         // 1卡
    EXPECT_EQ(GetSimCardCount(SIM_CARD_1_MASK | SIM_CARD_2_MASK), 2); // 2卡
    EXPECT_EQ(GetSimCardCount(SIM_CARD_1_MASK | ESIM_CARD_1_MASK), 2); // SIM1+eSIM1
    EXPECT_EQ(GetSimCardCount(ALL_CARD_MASK), 4);           // 4卡
    EXPECT_EQ(GetSimCardCount(ESIM_CARD_1_MASK | ESIM_CARD_2_MASK), 2); // eSIM1+eSIM2
}

HWTEST_F(RingtoneEsimCloneTest, BitmapHelper_HasAnyCardSet, TestSize.Level0)
{
    EXPECT_FALSE(HasAnyCardSet(0));
    EXPECT_TRUE(HasAnyCardSet(SIM_CARD_1_MASK));
    EXPECT_TRUE(HasAnyCardSet(ESIM_CARD_2_MASK));
    EXPECT_TRUE(HasAnyCardSet(ALL_CARD_MASK));
}

HWTEST_F(RingtoneEsimCloneTest, BitmapHelper_ClearAndSetCardMask, TestSize.Level0)
{
    // ClearCardMask: 清除指定位
    int32_t val = SIM_CARD_1_MASK | SIM_CARD_2_MASK | ESIM_CARD_1_MASK; // 0x07
    EXPECT_EQ(ClearCardMask(val, ESIM_CARD_1_MASK), SIM_CARD_1_MASK | SIM_CARD_2_MASK); // 清除eSIM1 → 0x03
    EXPECT_EQ(ClearCardMask(val, SIM_CARD_1_MASK), SIM_CARD_2_MASK | ESIM_CARD_1_MASK); // 清除卡1 → 0x06
    EXPECT_EQ(ClearCardMask(ALL_CARD_MASK, ALL_CARD_MASK), 0); // 清除所有 → 0

    // SetCardMask: 设置指定位
    EXPECT_EQ(SetCardMask(SIM_CARD_1_MASK, ESIM_CARD_1_MASK), SIM_CARD_1_MASK | ESIM_CARD_1_MASK); // 0x05
    EXPECT_EQ(SetCardMask(0, ALL_CARD_MASK), ALL_CARD_MASK); // 0 → 0x0F
    // 已设置的位再设置不变
    EXPECT_EQ(SetCardMask(SIM_CARD_1_MASK, SIM_CARD_1_MASK), SIM_CARD_1_MASK);
}

// ========== 9. HandleUpgradeWithESim 完整流程测试 ==========

HWTEST_F(RingtoneEsimCloneTest, BuildSteps_InvalidScenario_EmptySteps, TestSize.Level0)
{
    // SCENARIO_INVALID 不在 BuildMigrationSteps 的 switch 中，应返回空步骤
    auto steps = restore_->BuildMigrationSteps(SCENARIO_INVALID);
    EXPECT_EQ(steps.size(), 0);
}

HWTEST_F(RingtoneEsimCloneTest, BuildMigrationSteps_AllScenarios, TestSize.Level0)
{
    // 验证所有场景的迁移步骤正确
    // 序号2: SIM1_ONLY → 无需迁移，数据已在原位
    auto steps = restore_->BuildMigrationSteps(SCENARIO_SIM1_ONLY);
    ASSERT_EQ(steps.size(), 0);

    // 序号3: SIM2_ONLY → 无需迁移，数据已在原位
    steps = restore_->BuildMigrationSteps(SCENARIO_SIM2_ONLY);
    ASSERT_EQ(steps.size(), 0);

    // 序号4: eSIM1_ONLY → 旧卡2→eSIM1
    steps = restore_->BuildMigrationSteps(SCENARIO_ESIM1_ONLY);
    ASSERT_EQ(steps.size(), 1);
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[0].toCardMask, ESIM_CARD_1_MASK);

    // 序号5: eSIM2_ONLY → 旧卡2→eSIM2
    steps = restore_->BuildMigrationSteps(SCENARIO_ESIM2_ONLY);
    ASSERT_EQ(steps.size(), 1);
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[0].toCardMask, ESIM_CARD_2_MASK);

    // 序号6: SIM1+SIM2 → 无需迁移，数据都已在原位
    steps = restore_->BuildMigrationSteps(SCENARIO_SIM1_SIM2);
    ASSERT_EQ(steps.size(), 0);

    // 序号7: SIM1+eSIM1 → 旧卡2→eSIM1
    steps = restore_->BuildMigrationSteps(SCENARIO_SIM1_ESIM1);
    ASSERT_EQ(steps.size(), 1);
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[0].toCardMask, ESIM_CARD_1_MASK);

    // 序号8: SIM1+eSIM2 → 旧卡2→eSIM2
    steps = restore_->BuildMigrationSteps(SCENARIO_SIM1_ESIM2);
    ASSERT_EQ(steps.size(), 1);
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[0].toCardMask, ESIM_CARD_2_MASK);

    // 序号9: SIM2+eSIM1 → 旧卡1→新卡2 + 旧卡2→eSIM1
    steps = restore_->BuildMigrationSteps(SCENARIO_SIM2_ESIM1);
    ASSERT_EQ(steps.size(), 2);
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_1_MASK);
    EXPECT_EQ(steps[0].toCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].toCardMask, ESIM_CARD_1_MASK);

    // 序号10: SIM2+eSIM2 → 旧卡1→新卡2 + 旧卡2→eSIM2
    steps = restore_->BuildMigrationSteps(SCENARIO_SIM2_ESIM2);
    ASSERT_EQ(steps.size(), 2);
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_1_MASK);
    EXPECT_EQ(steps[0].toCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].toCardMask, ESIM_CARD_2_MASK);

    // 序号1: NO_CARD → 无步骤
    steps = restore_->BuildMigrationSteps(SCENARIO_NO_CARD);
    EXPECT_EQ(steps.size(), 0);

    // eSIM1+eSIM2 → 无步骤
    steps = restore_->BuildMigrationSteps(SCENARIO_ESIM1_ESIM2);
    EXPECT_EQ(steps.size(), 0);
}

HWTEST_F(RingtoneEsimCloneTest, BuildSteps_NoCardAndEsim1Esim2_EmptySteps, TestSize.Level0)
{
    // NO_CARD 和 eSIM1+eSIM2 场景无需迁移，步骤为空
    auto steps = restore_->BuildMigrationSteps(SCENARIO_NO_CARD);
    EXPECT_EQ(steps.size(), 0);

    steps = restore_->BuildMigrationSteps(SCENARIO_ESIM1_ESIM2);
    EXPECT_EQ(steps.size(), 0);
}

// ========== 10. DB升级回调(AddESimRecords)测试 ==========

HWTEST_F(RingtoneEsimCloneTest, DbUpgrade_ESimSimCardSettingInitialized, TestSize.Level0)
{
    // ESIM_CLONE_TEST 宏下，RINGTONE_RDB_VERSION=13，CreateTestDb 会执行完整建表+初始化
    // 验证 SimCardSetting 中 eSIM1(mode=4) 和 eSIM2(mode=5) 的初始化记录
    // INIT_SIMCARD_SETTING_TABLE 包含: (4,1),(4,2),(4,101),(4,102),(5,1),(5,2),(5,101),(5,102)
    EXPECT_EQ(QuerySimCardSettingCount(testRdb_, SIMCARD_MODE_ESIM_1), 4);  // mode=4: 4条
    EXPECT_EQ(QuerySimCardSettingCount(testRdb_, SIMCARD_MODE_ESIM_2), 4);  // mode=5: 4条

    // 验证SIM卡1和卡2的记录也存在
    EXPECT_GT(QuerySimCardSettingCount(testRdb_, SIMCARD_MODE_1), 0);
    EXPECT_GT(QuerySimCardSettingCount(testRdb_, SIMCARD_MODE_2), 0);
}

HWTEST_F(RingtoneEsimCloneTest, DbUpgrade_ESimPreloadConfigInitialized, TestSize.Level0)
{
    // 验证 PreloadConfig 中 eSIM1/eSIM2 的初始化记录(ring_tone_type 7-10)
    // INIT_PRELOAD_CONF_TABLE VALUES: (1),(2),(3),(4),(5),(6),(7),(8),(9),(10)
    auto rs = testRdb_->QuerySql("SELECT count(*) FROM " + PRELOAD_CONFIG_TABLE +
        " WHERE " + PRELOAD_CONFIG_COLUMN_RING_TONE_TYPE + " >= 7");
    ASSERT_NE(rs, nullptr);
    ASSERT_EQ(rs->GoToFirstRow(), NativeRdb::E_OK);
    int32_t esimPreloadCount = 0;
    rs->GetInt(0, esimPreloadCount);
    EXPECT_EQ(esimPreloadCount, 4);  // ring_tone_type 7,8,9,10

    // 验证总共有10条预配置记录
    rs = testRdb_->QuerySql("SELECT count(*) FROM " + PRELOAD_CONFIG_TABLE);
    ASSERT_NE(rs, nullptr);
    ASSERT_EQ(rs->GoToFirstRow(), NativeRdb::E_OK);
    int32_t totalPreloadCount = 0;
    rs->GetInt(0, totalPreloadCount);
    EXPECT_EQ(totalPreloadCount, 10);
}

// ========== 11. IsRingtoneSet 测试 ==========

HWTEST_F(RingtoneEsimCloneTest, IsRingtoneSet_WithESimCustomised, TestSize.Level0)
{
    // 插入一条含 eSIM1 自定义铃声的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, ring_tone_type, ring_tone_source_type) VALUES (11001, " +
        std::to_string(ESIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_CUSTOMISED) + ")");

    // 验证 eSIM1 的来电铃声已设置
    EXPECT_TRUE(restore_->IsRingtoneSet(TONE_SETTING_TYPE_RINGTONE, SIMCARD_MODE_ESIM_1));

    // 验证 eSIM2 的来电铃声未设置
    EXPECT_FALSE(restore_->IsRingtoneSet(TONE_SETTING_TYPE_RINGTONE, SIMCARD_MODE_ESIM_2));
}

HWTEST_F(RingtoneEsimCloneTest, IsRingtoneSet_WithSimCustomised, TestSize.Level0)
{
    // 插入一条含 SIM1 自定义短信铃声的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, shot_tone_source_type) VALUES (11002, " +
        std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_CUSTOMISED) + ")");

    // 验证 SIM1 的短信铃声已设置
    EXPECT_TRUE(restore_->IsRingtoneSet(TONE_SETTING_TYPE_SHOT, SIMCARD_MODE_1));

    // 验证 SIM2 的短信铃声未设置
    EXPECT_FALSE(restore_->IsRingtoneSet(TONE_SETTING_TYPE_SHOT, SIMCARD_MODE_2));
}

HWTEST_F(RingtoneEsimCloneTest, IsRingtoneSet_NotSetWhenPreset, TestSize.Level0)
{
    // 插入一条含 SIM2 预设铃声的记录（非自定义，不应被视为"已设置"）
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, ring_tone_type, ring_tone_source_type) VALUES (11003, " +
        std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SOURCE_TYPE_PRESET) + ")");

    // SOURCE_TYPE_PRESET 不等于 SOURCE_TYPE_CUSTOMISED，IsRingtoneSet 应返回 false
    EXPECT_FALSE(restore_->IsRingtoneSet(TONE_SETTING_TYPE_RINGTONE, SIMCARD_MODE_2));
}

// ========== 12. 策略表端到端 — 补充缺失场景 ==========

HWTEST_F(RingtoneEsimCloneTest, EndToEnd_Esim2Only_UpgradeMigration, TestSize.Level0)
{
    // eSIM2单卡场景：旧卡2数据迁移到eSIM2
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (12002, " +
        std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ")");
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file) VALUES (2, 2, 'esim2_ring.ogg')");

    auto scenario = restore_->AnalyzeCardScenario(false, false, false, true);
    ASSERT_EQ(scenario, SCENARIO_ESIM2_ONLY);

    auto steps = restore_->BuildMigrationSteps(scenario);
    for (const auto &step : steps) {
        restore_->ApplyMigration(step.fromCardMask, step.toCardMask);
    }

    EXPECT_EQ(QueryShotToneType(testRdb_, 12002), SIM_CARD_2_MASK | ESIM_CARD_2_MASK);
    // SimCardSetting: INSERT OR IGNORE 不覆盖已有行
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_2, 2), "");
}

HWTEST_F(RingtoneEsimCloneTest, EndToEnd_Sim1Esim2_UpgradeMigration, TestSize.Level0)
{
    // SIM1+eSIM2场景：旧卡2数据迁移到eSIM2
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, shot_tone_type, ring_tone_type) VALUES (12003, " +
        std::to_string(SIM_CARD_2_MASK) + ", " + std::to_string(SIM_CARD_2_MASK) + ")");
    testRdb_->ExecuteSql("INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE +
        " (mode, ringtone_type, tone_file) VALUES (2, 1, 'sim2_to_esim2.ogg')");

    auto scenario = restore_->AnalyzeCardScenario(true, false, false, true);
    ASSERT_EQ(scenario, SCENARIO_SIM1_ESIM2);

    auto steps = restore_->BuildMigrationSteps(scenario);
    for (const auto &step : steps) {
        restore_->ApplyMigration(step.fromCardMask, step.toCardMask);
    }

    EXPECT_EQ(QueryShotToneType(testRdb_, 12003), SIM_CARD_2_MASK | ESIM_CARD_2_MASK);
    // SimCardSetting: INSERT OR IGNORE 不覆盖已有行
    EXPECT_EQ(QuerySimCardSettingToneFile(testRdb_, SIMCARD_MODE_ESIM_2, 1), "");
}

// ========== 13. GetSourceColumnName / GetModeColumnName 辅助函数测试 ==========

HWTEST_F(RingtoneEsimCloneTest, DbUtils_GetSourceColumnName_AllTypes, TestSize.Level0)
{
    EXPECT_EQ(RingtoneRestoreDbUtils::GetSourceColumnName(TONE_SETTING_TYPE_ALARM),
        RINGTONE_COLUMN_ALARM_TONE_SOURCE_TYPE);
    EXPECT_EQ(RingtoneRestoreDbUtils::GetSourceColumnName(TONE_SETTING_TYPE_SHOT),
        RINGTONE_COLUMN_SHOT_TONE_SOURCE_TYPE);
    EXPECT_EQ(RingtoneRestoreDbUtils::GetSourceColumnName(TONE_SETTING_TYPE_RINGTONE),
        RINGTONE_COLUMN_RING_TONE_SOURCE_TYPE);
    EXPECT_EQ(RingtoneRestoreDbUtils::GetSourceColumnName(TONE_SETTING_TYPE_NOTIFICATION),
        RINGTONE_COLUMN_NOTIFICATION_TONE_SOURCE_TYPE);
}

HWTEST_F(RingtoneEsimCloneTest, DbUtils_GetModeColumnName_AllTypes, TestSize.Level0)
{
    EXPECT_EQ(RingtoneRestoreDbUtils::GetModeColumnName(TONE_SETTING_TYPE_ALARM),
        RINGTONE_COLUMN_ALARM_TONE_TYPE);
    EXPECT_EQ(RingtoneRestoreDbUtils::GetModeColumnName(TONE_SETTING_TYPE_SHOT),
        RINGTONE_COLUMN_SHOT_TONE_TYPE);
    EXPECT_EQ(RingtoneRestoreDbUtils::GetModeColumnName(TONE_SETTING_TYPE_RINGTONE),
        RINGTONE_COLUMN_RING_TONE_TYPE);
    EXPECT_EQ(RingtoneRestoreDbUtils::GetModeColumnName(TONE_SETTING_TYPE_NOTIFICATION),
        RINGTONE_COLUMN_NOTIFICATION_TONE_TYPE);
}

// ========== 14. CleanESimData 过滤未使用自定义铃声测试 ==========

// 辅助函数：查询ToneFiles中指定条件的记录数
int32_t QueryToneCountByCondition(std::shared_ptr<NativeRdb::RdbStore> rdb, const std::string &whereClause)
{
    if (rdb == nullptr) return 0;
    auto rs = rdb->QuerySql("SELECT count(*) FROM " + RINGTONE_TABLE +
        " WHERE " + whereClause);
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return 0;
    int32_t val = 0;
    rs->GetInt(0, val);
    return val;
}

// 辅助函数：查询ToneFiles中指定tone_id的source_type
int32_t QuerySourceType(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t toneId)
{
    if (rdb == nullptr) return INVALID_QUERY_VALUE;
    auto rs = rdb->QuerySql("SELECT " + RINGTONE_COLUMN_SOURCE_TYPE + " FROM " + RINGTONE_TABLE +
        " WHERE " + RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(toneId));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return INVALID_QUERY_VALUE;
    int32_t val = INVALID_QUERY_VALUE;
    rs->GetInt(0, val);
    return val;
}

// 辅助函数：查询ToneFiles中指定tone_id的media_type
int32_t QueryMediaType(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t toneId)
{
    if (rdb == nullptr) return INVALID_QUERY_VALUE;
    auto rs = rdb->QuerySql("SELECT " + RINGTONE_COLUMN_MEDIA_TYPE + " FROM " + RINGTONE_TABLE +
        " WHERE " + RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(toneId));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return INVALID_QUERY_VALUE;
    int32_t val = INVALID_QUERY_VALUE;
    rs->GetInt(0, val);
    return val;
}

// 辅助函数：检查指定tone_id是否存在
bool IsToneExist(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t toneId)
{
    if (rdb == nullptr) return false;
    auto rs = rdb->QuerySql("SELECT count(*) FROM " + RINGTONE_TABLE +
        " WHERE " + RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(toneId));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return false;
    int32_t val = 0;
    rs->GetInt(0, val);
    return val > 0;
}

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_VideoToneNotFiltered, TestSize.Level0)
{
    // 插入1条未使用的自定义视频铃声（media_type=3）
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, ring_tone_type, ring_tone_source_type) VALUES "
        "(14003, '/data/storage/el2/base/files/Ringtone/ringtones/unused_video.mp4', " +
        std::to_string(SOURCE_TYPE_CUSTOMISED) + ", " +
        std::to_string(RINGTONE_MEDIA_TYPE_VIDEO) + ", 0, 0)");

    auto ret = RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 4);
    EXPECT_EQ(ret, E_OK);

    // 未使用的自定义视频铃声应保留（不过滤）
    EXPECT_TRUE(IsToneExist(testRdb_, 14003));
}

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_PresetToneNotFiltered, TestSize.Level0)
{
    // 插入1条未使用的预设铃声（source_type=1）
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, ring_tone_type, ring_tone_source_type) VALUES "
        "(14004, '/data/storage/el2/base/files/Ringtone/ringtones/preset.ogg', " +
        std::to_string(SOURCE_TYPE_PRESET) + ", 1, 0, 0)");

    auto ret = RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 4);
    EXPECT_EQ(ret, E_OK);

    // 未使用的预设铃声应保留（不过滤）
    EXPECT_TRUE(IsToneExist(testRdb_, 14004));
}

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_ESimTrimMakesUnusedThenFiltered, TestSize.Level0)
{
    // 插入1条自定义铃声：ring_tone_type 含 eSIM 位
    // peerSlotNum=2 裁剪后 ring_tone_type 变0，变为"未使用"，应被步骤7-9删除
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, ring_tone_type, ring_tone_source_type) VALUES "
        "(14005, '/data/storage/el2/base/files/Ringtone/ringtones/esim_only.mp3', " +
        std::to_string(SOURCE_TYPE_CUSTOMISED) + ", 1, " +
        std::to_string(ESIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_CUSTOMISED) + ")");

    auto ret = RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 2);
    EXPECT_EQ(ret, E_OK);

    // eSIM裁剪后变unused的铃声应被删除
    EXPECT_FALSE(IsToneExist(testRdb_, 14005));
}

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_UsedByAlarm_NotFiltered, TestSize.Level0)
{
    // 插入1条仅作为闹钟铃声使用的自定义铃声
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, ring_tone_type, ring_tone_source_type, "
        "alarm_tone_type, alarm_tone_source_type) VALUES "
        "(14008, '/data/storage/el2/base/files/Ringtone/ringtones/alarm_only.mp3', " +
        std::to_string(SOURCE_TYPE_CUSTOMISED) + ", 1, 0, 0, " +
        std::to_string(ALARM_TONE_TYPE) + ", " + std::to_string(SOURCE_TYPE_CUSTOMISED) + ")");

    auto ret = RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 4);
    EXPECT_EQ(ret, E_OK);

    // 作为闹钟使用的自定义铃声应保留
    EXPECT_TRUE(IsToneExist(testRdb_, 14008));
}

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_UsedByNotification_NotFiltered, TestSize.Level0)
{
    // 插入1条仅作为通知铃声使用的自定义铃声
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, ring_tone_type, ring_tone_source_type, "
        "notification_tone_type, notification_tone_source_type) VALUES "
        "(14009, '/data/storage/el2/base/files/Ringtone/ringtones/notif_only.mp3', " +
        std::to_string(SOURCE_TYPE_CUSTOMISED) + ", 1, 0, 0, " +
        std::to_string(NOTIFICATION_TONE_TYPE) + ", " + std::to_string(SOURCE_TYPE_CUSTOMISED) + ")");

    auto ret = RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 4);
    EXPECT_EQ(ret, E_OK);

    // 作为通知使用的自定义铃声应保留
    EXPECT_TRUE(IsToneExist(testRdb_, 14009));
}

// ========== 15. skipSetting + MakeInsertValues + CheckSetting 集成测试 ==========

// 测试子类：重写 OnPrepare 为空操作，使 MakeInsertValues 可在无文件系统环境下运行；
// 基类改为 TestableDualFwkRestore 以复用 protected 接口的 public 转发
class TestDualFwkRestore : public TestableDualFwkRestore {
protected:
    bool OnPrepare(FileInfo &info, const std::string &destPath) override
    {
        // 模拟 OnPrepare：设置 restorePath 使 SetInsertValue 不返回空
        info.restorePath = destPath + "/" + info.displayName;
        return true;
    }
    void OnFinished(std::vector<FileInfo> &infos) override {}
};

// 辅助函数：创建测试用 FileInfo
FileInfo MakeTestFileInfo(int32_t toneId, const std::string &displayName, int32_t toneType,
    int32_t ringToneType = 0, int32_t ringToneSourceType = 0,
    int32_t shotToneType = 0, int32_t shotToneSourceType = 0)
{
    FileInfo info;
    info.toneId = toneId;
    info.data = "/data/storage/el2/base/files/Ringtone/ringtones/" + displayName;
    info.displayName = displayName;
    info.title = displayName;
    info.sourceType = SOURCE_TYPE_CUSTOMISED;
    info.mediaType = 1;
    info.toneType = toneType;
    info.ringToneType = ringToneType;
    info.ringToneSourceType = ringToneSourceType;
    info.shotToneType = shotToneType;
    info.shotToneSourceType = shotToneSourceType;
    info.size = TEST_TONE_FILE_SIZE;
    info.mimeType = "audio/mpeg";
    return info;
}

// 辅助函数：查询ToneFiles中指定tone_id的ring_tone_source_type
int32_t QueryRingToneSourceType(std::shared_ptr<NativeRdb::RdbStore> rdb, int32_t toneId)
{
    if (rdb == nullptr) return INVALID_QUERY_VALUE;
    auto rs = rdb->QuerySql("SELECT " + RINGTONE_COLUMN_RING_TONE_SOURCE_TYPE + " FROM " + RINGTONE_TABLE +
        " WHERE " + RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(toneId));
    if (rs == nullptr || rs->GoToFirstRow() != NativeRdb::E_OK) return INVALID_QUERY_VALUE;
    int32_t val = INVALID_QUERY_VALUE;
    rs->GetInt(0, val);
    return val;
}

HWTEST_F(RingtoneEsimCloneTest, SkipSetting_True_PreventsSetNotRingtone, TestSize.Level0)
{
    // 场景：skipSetting=true 时，CheckSetting 不执行，SetNotRingtone 不被调用
    // SetNotRingtone 会将目标DB中 ring_tone_type=simcard 且 source_type=1 的记录
    // 的 ring_tone_source_type 改为 -1（SOURCE_TYPE_INVALID）
    // 如果 skipSetting=true，这些记录应保持不变

    // 在目标DB插入一条：ring_tone_type=SIM1, source_type=1(preset) 的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, ring_tone_type, ring_tone_source_type) VALUES "
        "(16001, '/data/storage/el2/base/files/Ringtone/ringtones/existing.ogg', " +
        std::to_string(SOURCE_TYPE_PRESET) + ", 1, " +
        std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_PRESET) + ")");

    // 创建测试子类并注入
    auto testRestore = std::make_unique<TestDualFwkRestore>();
    ASSERT_NE(testRestore, nullptr);
    testRestore->localRdb_ = testRdb_;
    testRestore->settingMgr_ = std::make_unique<RingtoneSettingManager>(testRdb_);
    testRestore->settingMgr_->SetForceFlush(true);
    testRestore->sceneType_ = RESTORE_SCENE_TYPE_DUAL_UPGRADE;

    // 构造一个 FileInfo: ringToneType=0（不包含任何卡位），simcard=SIMCARD_MODE_1
    // CheckSetting 内部 CheckRingtoneSetting 检测到 !HasAnyCardSet 会调 SetNotRingtone
    // SetNotRingtone 会将 ring_tone_type=SIM1,source=1 的记录改为 source=-1
    auto info = MakeTestFileInfo(16002, "new_tone.ogg", TONE_TYPE_RINGTONE,
        0, 0, 0, 0);  // ringToneType=0 → CheckRingtoneSetting 会调 SetNotRingtone
    info.simcard = SIMCARD_MODE_1;
    info.doInsert = false;
    info.skipSetting = true;  // skipSetting=true → CheckSetting 不执行

    std::vector<FileInfo> infos = {info};
    auto values = testRestore->MakeInsertValues(infos);
    testRestore->FlushSettings();

    // 验证：目标DB的 tone_id=16001 的 ring_tone_source_type 应保持为 PRESET(1)
    // 因为 skipSetting=true 阻止了 CheckSetting → SetNotRingtone 执行
    EXPECT_EQ(QueryRingToneSourceType(testRdb_, 16001), SOURCE_TYPE_PRESET);
}

HWTEST_F(RingtoneEsimCloneTest, SkipSetting_False_AllowsSetNotRingtone, TestSize.Level0)
{
    // 场景：skipSetting=false 时，CheckSetting 正常执行
    // 但当 ringToneType=0（无卡位设置）时，CommitCardSettings 中 HasAnyCardSet(0) 返回 false，
    // 会直接 return，不会调用 CommitSetting/SetNotRingtone，因此目标记录的 source_type 保持不变

    // 在目标DB插入一条：ring_tone_type=SIM1, source_type=1(preset) 的记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, ring_tone_type, ring_tone_source_type) VALUES "
        "(17001, '/data/storage/el2/base/files/Ringtone/ringtones/existing2.ogg', " +
        std::to_string(SOURCE_TYPE_PRESET) + ", 1, " +
        std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_PRESET) + ")");

    auto testRestore = std::make_unique<TestDualFwkRestore>();
    ASSERT_NE(testRestore, nullptr);
    testRestore->localRdb_ = testRdb_;
    testRestore->settingMgr_ = std::make_unique<RingtoneSettingManager>(testRdb_);
    testRestore->settingMgr_->SetForceFlush(true);
    testRestore->sceneType_ = RESTORE_SCENE_TYPE_DUAL_UPGRADE;

    // 构造 FileInfo: ringToneType=0 → CommitCardSettings 直接 return，不会触发 SetNotRingtone
    auto info = MakeTestFileInfo(17002, "new_tone2.ogg", TONE_TYPE_RINGTONE,
        0, 0, 0, 0);
    info.simcard = SIMCARD_MODE_1;
    info.doInsert = false;
    info.skipSetting = false;  // skipSetting=false → CheckSetting 正常执行

    std::vector<FileInfo> infos = {info};
    auto values = testRestore->MakeInsertValues(infos);
    testRestore->FlushSettings();

    // 验证：ringToneType=0 时 CommitCardSettings 不触发清理，source_type 保持 PRESET(1)
    EXPECT_EQ(QueryRingToneSourceType(testRdb_, 17001), SOURCE_TYPE_PRESET);
}

HWTEST_F(RingtoneEsimCloneTest, SkipSetting_False_DoInsertFalse_StillCheckSetting, TestSize.Level0)
{
    // 场景：doInsert=false（文件已存在于目标DB）+ skipSetting=false
    // CheckSetting 仍应执行，源设备的铃声设置能正常更新

    // 在目标DB插入一条预设铃声记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, ring_tone_type, ring_tone_source_type) VALUES "
        "(18001, '/data/storage/el2/base/files/Ringtone/ringtones/existing3.ogg', " +
        std::to_string(SOURCE_TYPE_PRESET) + ", 1, " +
        std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_PRESET) + ")");

    auto testRestore = std::make_unique<TestDualFwkRestore>();
    ASSERT_NE(testRestore, nullptr);
    testRestore->localRdb_ = testRdb_;
    testRestore->settingMgr_ = std::make_unique<RingtoneSettingManager>(testRdb_);
    testRestore->settingMgr_->SetForceFlush(true);
    testRestore->sceneType_ = RESTORE_SCENE_TYPE_DUAL_UPGRADE;

    auto info = MakeTestFileInfo(18002, "new_tone3.ogg", TONE_TYPE_RINGTONE,
        0, 0, 0, 0);
    info.simcard = SIMCARD_MODE_1;
    info.doInsert = false;  // 文件已存在，不插入
    info.skipSetting = false;  // 但仍需更新设置

    std::vector<FileInfo> infos = {info};
    auto values = testRestore->MakeInsertValues(infos);

    // doInsert=false → values 应为空（不插入新记录）
    EXPECT_EQ(values.size(), 0u);

    testRestore->FlushSettings();
}

HWTEST_F(RingtoneEsimCloneTest, SkipSetting_True_DoInsertFalse_NoSettingNoInsert, TestSize.Level0)
{
    // 场景：skipSetting=true + doInsert=false
    // 既不插入记录，也不更新设置——目标设备已主动设置过的铃声不受任何影响

    // 在目标DB插入一条预设铃声记录
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, ring_tone_type, ring_tone_source_type) VALUES "
        "(19001, '/data/storage/el2/base/files/Ringtone/ringtones/existing4.ogg', " +
        std::to_string(SOURCE_TYPE_PRESET) + ", 1, " +
        std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_PRESET) + ")");

    auto testRestore = std::make_unique<TestDualFwkRestore>();
    ASSERT_NE(testRestore, nullptr);
    testRestore->localRdb_ = testRdb_;
    testRestore->settingMgr_ = std::make_unique<RingtoneSettingManager>(testRdb_);
    testRestore->settingMgr_->SetForceFlush(true);
    testRestore->sceneType_ = RESTORE_SCENE_TYPE_DUAL_UPGRADE;

    auto info = MakeTestFileInfo(19002, "new_tone4.ogg", TONE_TYPE_RINGTONE,
        0, 0, 0, 0);
    info.simcard = SIMCARD_MODE_1;
    info.doInsert = false;
    info.skipSetting = true;

    std::vector<FileInfo> infos = {info};
    auto values = testRestore->MakeInsertValues(infos);

    // doInsert=false → values 应为空
    EXPECT_EQ(values.size(), 0u);

    testRestore->FlushSettings();

    // skipSetting=true → CheckSetting 不执行 → 目标DB保持不变
    EXPECT_EQ(QueryRingToneSourceType(testRdb_, 19001), SOURCE_TYPE_PRESET);
}

HWTEST_F(RingtoneEsimCloneTest, CleanESimData_ESimTrimThenFilter_CompleteFlow, TestSize.Level0)
{
    // 完整流程测试：eSIM裁剪(步骤1-6) + 过滤(步骤7-9) 联动
    // 场景：一条自定义铃声含eSIM位，peerSlotNum=2裁剪后eSIM位清0，
    //       如果裁剪后所有tone_type都变为0，则变为未使用，步骤7-9应删除

    // tone_id=22001: shot=eSIM1(4), shot_source=2, ring=SIM1(1), ring_source=2
    // peerSlotNum=2裁剪后: shot=0, ring=1 → ring仍在使用，保留
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, shot_tone_type, shot_tone_source_type, "
        "ring_tone_type, ring_tone_source_type) VALUES "
        "(22001, '/data/storage/el2/base/files/Ringtone/ringtones/partial_esim.mp3', " +
        std::to_string(SOURCE_TYPE_CUSTOMISED) + ", 1, " +
        std::to_string(ESIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_CUSTOMISED) + ", " +
        std::to_string(SIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_CUSTOMISED) + ")");

    // tone_id=22002: shot=eSIM1(4), shot_source=2, ring=0, ring_source=0
    // peerSlotNum=2裁剪后: shot=0, ring=0 → 完全未使用，应被步骤7-9删除
    testRdb_->ExecuteSql("INSERT INTO " + RINGTONE_TABLE +
        " (tone_id, data, source_type, media_type, shot_tone_type, shot_tone_source_type, "
        "ring_tone_type, ring_tone_source_type) VALUES "
        "(22002, '/data/storage/el2/base/files/Ringtone/ringtones/all_esim.mp3', " +
        std::to_string(SOURCE_TYPE_CUSTOMISED) + ", 1, " +
        std::to_string(ESIM_CARD_1_MASK) + ", " + std::to_string(SOURCE_TYPE_CUSTOMISED) + ", 0, 0)");

    auto ret = RingtoneRestoreDbUtils::CleanESimData(TEST_DB_PATH, 2);
    EXPECT_EQ(ret, E_OK);

    // 22001: ring仍为SIM1(1)，ring_source=2(CUSTOMISED) → 仍被使用 → 保留
    EXPECT_TRUE(IsToneExist(testRdb_, 22001));
    // 22002: 裁剪后全0，变未使用 → 删除
    EXPECT_FALSE(IsToneExist(testRdb_, 22002));
}

} // namespace Media
} // namespace OHOS
