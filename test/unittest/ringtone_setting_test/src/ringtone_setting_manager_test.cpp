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

#include "ringtone_setting_manager_test.h"

#include <memory>

#include "ability_context_impl.h"
#include "ringtone_db_const.h"
#include "ringtone_errno.h"
#include "ringtone_log.h"
#include "ringtone_rdbstore.h"
#include "ringtone_type.h"
#define private public
#include "ringtone_setting_manager.h"
#undef private
#include "rdb_helper.h"
#include "rdb_store.h"
#include "rdb_utils.h"
#include "result_set_utils.h"

using namespace std;
using namespace OHOS;
using namespace testing::ext;

namespace OHOS {
namespace Media {
std::shared_ptr<RingtoneSettingManager> g_ringtoneSettingManager;
shared_ptr<RingtoneUnistore> g_uniStore;

void RingtoneSettingManagerTest::SetUpTestCase()
{
}

void RingtoneSettingManagerTest::TearDownTestCase()
{
}

// SetUp:Execute before each test case
void RingtoneSettingManagerTest::SetUp()
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    g_uniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    auto ret = g_uniStore->Init();
    EXPECT_EQ(ret, E_OK);
    auto rawRdb = g_uniStore->GetRaw();
    g_ringtoneSettingManager = std::make_shared<RingtoneSettingManager>(rawRdb);
    EXPECT_NE(g_ringtoneSettingManager, nullptr);
}

void RingtoneSettingManagerTest::TearDown(void) {}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_CommitSetting_test_001, TestSize.Level0)
{
    std::shared_ptr<RingtoneMetadata> ringtoneMetadata = std::make_shared<RingtoneMetadata>();
    int32_t settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_ALARM);
    int32_t toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_BOTH);
    int32_t sourceType = static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET);
    int32_t toneId = 0;
    string tonePath = "settingMetadata_CommitSetting_test_001";
    auto ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT);
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);
    g_ringtoneSettingManager->FlushSettings();
    settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_RINGTONE);
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);
    toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_NOT);
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT);
    toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1);
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);
    toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_2);
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);
    settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_RINGTONE);
    toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1);
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);
    g_ringtoneSettingManager->FlushSettings();
    toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1);
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);
    toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_2);
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_CommitSettingCompare_test_001, TestSize.Level0)
{
    int32_t settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_ALARM);
    int32_t toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_BOTH);
    int32_t sourceType = static_cast<int32_t>(SourceType::SOURCE_TYPE_MAX);
    auto ret = g_ringtoneSettingManager->CommitSettingCompare(settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    sourceType = static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED);
    settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_INVALID);
    ret = g_ringtoneSettingManager->CommitSettingCompare(settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_MAX);
    ret = g_ringtoneSettingManager->CommitSettingCompare(settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_NOTIFICATION);
    toneType = NOTIFICATION_TONE_TYPE;
    ret = g_ringtoneSettingManager->CommitSettingCompare(settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);
}

/*
 * Feature: Service
 * Function: Test RingtoneSettingManager with CommitSettingCompare
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test CommitSettingCompare for abnormal branches
 */
HWTEST_F(RingtoneSettingManagerTest, settingMetadata_CommitSettingCompare_test_002, TestSize.Level0)
{
    int32_t settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT);
    int32_t toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_NOT);
    int32_t sourceType = static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED);
    auto ret = g_ringtoneSettingManager->CommitSettingCompare(settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);

    toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_MAX);
    ret = g_ringtoneSettingManager->CommitSettingCompare(settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
}

/*
 * Feature: Service
 * Function: Test RingtoneSettingManager with CommitSetting
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test CommitSetting when setting is existing
 */
HWTEST_F(RingtoneSettingManagerTest, settingMetadata_CommitSetting_test_002, TestSize.Level0)
{
    int32_t settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT);
    int32_t toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_BOTH);
    int32_t sourceType = static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET);
    int32_t toneId = 0;
    string tonePath = "settingMetadata_CommitSetting_test_002";
    auto ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);

    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_FAIL);
}

/*
 * Feature: Service
 * Function: Test RingtoneSettingManager with ExtractMetaFromColumn
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test ExtractMetaFromColumn when column name is invalid
 */
HWTEST_F(RingtoneSettingManagerTest, settingMetadata_ExtractMetaFromColumn_test_001, TestSize.Level0)
{
    std::unique_ptr<RingtoneMetadata> ringtoneMetadata = std::make_unique<RingtoneMetadata>();
    std::shared_ptr<NativeRdb::ResultSet> results;
    std::string columnName = "test";
    // Given: metadata 已有已知内容，用于验证无效列名下 SUT 不修改任何字段
    const std::string presetTitle = "preset_title_for_invalid_column";
    ringtoneMetadata->SetTitle(presetTitle);
    g_ringtoneSettingManager->ExtractMetaFromColumn(results, ringtoneMetadata, columnName);
    // Then: 列名无效时 SUT 直接返回，metadata 各字段保持原值未被修改
    EXPECT_EQ(ringtoneMetadata->GetTitle(), presetTitle);
}

/*
 * Feature: Service
 * Function: Test RingtoneSettingManager with Update
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test Update when ringtone rdb_ is nullptr
 */
HWTEST_F(RingtoneSettingManagerTest, settingMetadata_Update_test_001, TestSize.Level0)
{
    int changedRows = 0;
    NativeRdb::ValuesBucket values;
    const string name = "test_name";
    values.PutString(RINGTONE_COLUMN_DISPLAY_NAME, name);
    NativeRdb::AbsRdbPredicates predicates(RINGTONE_TABLE);
    g_ringtoneSettingManager->ringtoneRdb_ = nullptr;
    int32_t ret = g_ringtoneSettingManager->Update(changedRows, values, predicates);
    EXPECT_EQ(ret, E_DB_FAIL);
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_CommitSettingCompare_test_003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("settingMetadata_CommitSettingCompare_test_003 start.");
    int32_t settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_RINGTONE);
    int32_t toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_NOT);
    int32_t sourceType = static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED);
    auto ret = g_ringtoneSettingManager->CommitSettingCompare(settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);

    toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_MAX);
    ret = g_ringtoneSettingManager->CommitSettingCompare(settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    RINGTONE_INFO_LOG("settingMetadata_CommitSettingCompare_test_003 end.");
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_CommitSetting_test_003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("settingMetadata_CommitSetting_test_003 start.");
    int32_t settingType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_RINGTONE);
    int32_t toneType = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1);
    int32_t sourceType = static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED);
    int32_t toneId = 0;
    string tonePath = "settingMetadata_CommitSetting_test_003";
    
    auto ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);

    sourceType = static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET);
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, settingType, toneType, sourceType);
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("settingMetadata_CommitSetting_test_003 end.");
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_GetMetaDataFromResultSet_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("settingMetadata_GetMetaDataFromResultSet_test_001 start.");
    shared_ptr<NativeRdb::ResultSet> resultSet = nullptr;
    vector<shared_ptr<RingtoneMetadata>> metaDatas = {};
    auto ret = g_ringtoneSettingManager->GetMetaDataFromResultSet(resultSet, metaDatas);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    RINGTONE_INFO_LOG("settingMetadata_GetMetaDataFromResultSet_test_001 end.");
}

namespace {
// 测试专用临时库目录。参考 ringtone_restore_test 的 LOCAL_DB_PATH 做法：
// ClearPresetCardBit 等全局 UPDATE 类用例若直接运行在设备真实铃声库 DB 上，
// 会修改设备预置短信铃声的卡位数据，必须挂接测试临时库隔离执行。
const std::string SETTING_TEST_DB_DIR = "/data/local/tmp/ringtone_setting_test/local_rdb";
const std::string SETTING_TEST_DB_PATH = SETTING_TEST_DB_DIR + "/ringtone_library.db";

const std::string CREATE_LOCAL_RINGTONE_TABLE = "CREATE TABLE IF NOT EXISTS " + RINGTONE_TABLE + "(" +
    RINGTONE_COLUMN_TONE_ID                       + " INTEGER  PRIMARY KEY AUTOINCREMENT, " +
    RINGTONE_COLUMN_DATA                          + " TEXT, " +
    RINGTONE_COLUMN_DISPLAY_NAME                  + " TEXT, " +
    RINGTONE_COLUMN_MEDIA_TYPE                    + " INT DEFAULT 0, " +
    RINGTONE_COLUMN_SHOT_TONE_TYPE                + " INT DEFAULT 0, " +
    RINGTONE_COLUMN_SHOT_TONE_SOURCE_TYPE         + " INT DEFAULT 0)";

class SettingTestDbOpenCb : public NativeRdb::RdbOpenCallback {
public:
    int OnCreate(NativeRdb::RdbStore &store) override
    {
        return store.ExecuteSql(CREATE_LOCAL_RINGTONE_TABLE);
    }

    int OnUpgrade(NativeRdb::RdbStore &store, int oldVersion, int newVersion) override
    {
        return 0;
    }
};

int64_t InsertSettingTestRecord(const std::shared_ptr<NativeRdb::RdbStore> &rdb,
    const std::string &displayName, const std::string &dataPath,
    int32_t shotToneType, int32_t shotSourceType)
{
    NativeRdb::ValuesBucket values;
    values.PutString(RINGTONE_COLUMN_DISPLAY_NAME, displayName);
    values.PutString(RINGTONE_COLUMN_DATA, dataPath);
    values.PutInt(RINGTONE_COLUMN_SHOT_TONE_TYPE, shotToneType);
    values.PutInt(RINGTONE_COLUMN_SHOT_TONE_SOURCE_TYPE, shotSourceType);
    values.PutInt(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    int64_t rowId = -1;
    int32_t ret = rdb->Insert(rowId, RINGTONE_TABLE, values);
    return (ret == NativeRdb::E_OK) ? rowId : -1;
}

int32_t QueryIntColumn(const std::shared_ptr<NativeRdb::RdbStore> &rdb,
    const std::string &dataPath, const std::string &column)
{
    std::string sql = "SELECT " + column + " FROM " + RINGTONE_TABLE + " WHERE " +
        RINGTONE_COLUMN_DATA + " = \"" + dataPath + "\"";
    auto resultSet = rdb->QuerySql(sql);
    if (resultSet == nullptr || resultSet->GoToFirstRow() != NativeRdb::E_OK) {
        if (resultSet != nullptr) {
            resultSet->Close();
        }
        return -1;
    }
    int32_t value = -1;
    resultSet->GetInt(0, value);
    resultSet->Close();
    return value;
}

void DeleteSettingTestRecord(const std::shared_ptr<NativeRdb::RdbStore> &rdb, const std::string &dataPath)
{
    // 清理：删除本用例插入的记录，保证重复执行不累积残留数据
    rdb->ExecuteSql("DELETE FROM " + RINGTONE_TABLE + " WHERE " + RINGTONE_COLUMN_DATA +
        " = \"" + dataPath + "\"");
}
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_SetForceFlush_test_001, TestSize.Level0)
{
    // Given/When: 设置强制刷写标志
    g_ringtoneSettingManager->SetForceFlush(true);
    // Then: 成员标志与入参一致
    EXPECT_TRUE(g_ringtoneSettingManager->forceFlush_);
    g_ringtoneSettingManager->SetForceFlush(false);
    EXPECT_FALSE(g_ringtoneSettingManager->forceFlush_);
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_CommitSetting_merge_test_001, TestSize.Level0)
{
    // Given: 同路径先提交卡1的短信铃声
    int32_t shotType = static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT);
    int32_t preset = static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET);
    int32_t toneId = 0;
    string tonePath = "settingMetadata_CommitSetting_merge_test_001";
    auto ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, shotType,
        static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1), preset);
    EXPECT_EQ(ret, E_OK);
    // When: 未合并其他卡位前完全重复提交（settingType+toneType+sourceType 三者相同）
    // Then: 命中完全重复分支返回 E_FAIL
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, shotType,
        static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1), preset);
    EXPECT_EQ(ret, E_FAIL);
    // When: 同路径同类型同来源再提交卡2，应合并卡位图而非新增
    ret = g_ringtoneSettingManager->CommitSetting(toneId, tonePath, shotType,
        static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_2), preset);
    EXPECT_EQ(ret, E_OK);
    // Then: 缓存中仅一条记录且卡位图为两卡合并
    EXPECT_EQ(g_ringtoneSettingManager->settings_.count(tonePath), static_cast<size_t>(1));
    auto it = g_ringtoneSettingManager->settings_.find(tonePath);
    ASSERT_NE(it, g_ringtoneSettingManager->settings_.end());
    EXPECT_EQ(it->second.toneType,
        static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1) |
        static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_2));
    g_ringtoneSettingManager->FlushSettings();
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_ApplyNonCardSetting_test_001, TestSize.Level0)
{
    // Given: 本机存在一条通知铃声记录
    const string path = "settingMetadata_ApplyNonCardSetting_test_001";
    EXPECT_GE(InsertSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, "non_card_test", path, 0,
        static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET)), 0);
    // When: 应用通知铃声设置（无卡位概念）
    auto ret = g_ringtoneSettingManager->ApplyNonCardSetting(path,
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_NOTIFICATION),
        NOTIFICATION_TONE_TYPE, static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED));
    // Then: 数据库通知铃声卡位与来源被更新
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(QueryIntColumn(g_ringtoneSettingManager->ringtoneRdb_, path,
        RINGTONE_COLUMN_NOTIFICATION_TONE_TYPE), NOTIFICATION_TONE_TYPE);
    EXPECT_EQ(QueryIntColumn(g_ringtoneSettingManager->ringtoneRdb_, path,
        RINGTONE_COLUMN_NOTIFICATION_TONE_SOURCE_TYPE),
        static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED));
    // 非法设置类型返回 E_INVALID_ARGUMENTS
    ret = g_ringtoneSettingManager->ApplyNonCardSetting(path,
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT), NOTIFICATION_TONE_TYPE,
        static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED));
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    // 清理：删除本用例插入的记录
    DeleteSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, path);
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_ApplyCardSetting_test_001, TestSize.Level0)
{
    // Given: 本机存在一条短信铃声记录且未设置任何卡位
    const string path = "settingMetadata_ApplyCardSetting_test_001";
    EXPECT_GE(InsertSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, "card_test", path, 0,
        static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET)), 0);
    // When: 为卡1设置自定义来源
    auto ret = g_ringtoneSettingManager->ApplyCardSetting(path,
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT), SIM_CARD_1_MASK,
        static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED));
    // Then: 数据库卡位 bit 与来源被更新
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(QueryIntColumn(g_ringtoneSettingManager->ringtoneRdb_, path,
        RINGTONE_COLUMN_SHOT_TONE_TYPE), SIM_CARD_1_MASK);
    EXPECT_EQ(QueryIntColumn(g_ringtoneSettingManager->ringtoneRdb_, path,
        RINGTONE_COLUMN_SHOT_TONE_SOURCE_TYPE),
        static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED));
    // 非法设置类型返回 E_INVALID_ARGUMENTS
    ret = g_ringtoneSettingManager->ApplyCardSetting(path,
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_ALARM), SIM_CARD_1_MASK,
        static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED));
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    // 清理：删除本用例插入的记录
    DeleteSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, path);
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_ClearPresetCardBit_test_001, TestSize.Level0)
{
    // Given: 测试专用临时库。ClearPresetCardBit 是对 DB 中所有 source_type=PRESET 且含目标卡位
    // 记录的全局 UPDATE（清除后 tone_type 归零还会重置 source_type），本套件运行在设备真实
    // 铃声库 DB 上，直接执行会修改设备预置短信铃声的卡位数据。参考 ringtone_restore_test 的
    // LOCAL_DB_PATH 做法，将被测 SettingManager 挂接测试专用临时库后再执行。
    system(("mkdir -p " + SETTING_TEST_DB_DIR).c_str());
    int32_t errCode = 0;
    NativeRdb::RdbStoreConfig localDbConfig(SETTING_TEST_DB_PATH);
    SettingTestDbOpenCb localDbOpenCb;
    auto localRdb = NativeRdb::RdbHelper::GetRdbStore(localDbConfig, 1, localDbOpenCb, errCode);
    ASSERT_NE(localRdb, nullptr);
    auto settingManager = std::make_shared<RingtoneSettingManager>(localRdb);
    ASSERT_NE(settingManager, nullptr);

    // Given: 预置记录同时承担卡1和卡2
    const string path = "settingMetadata_ClearPresetCardBit_test_001";
    int32_t bothCards = static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1) |
        static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_2);
    EXPECT_GE(InsertSettingTestRecord(localRdb, "clear_preset_test", path, bothCards,
        static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET)), 0);
    // When: 清理预置记录的卡1卡位
    auto ret = settingManager->ClearPresetCardBit(
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT), SIM_CARD_1_MASK);
    // Then: 记录仅保留卡2卡位
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(QueryIntColumn(localRdb, path, RINGTONE_COLUMN_SHOT_TONE_TYPE),
        static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_2));
    // 非法设置类型返回 E_INVALID_ARGUMENTS
    ret = settingManager->ClearPresetCardBit(
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_NOTIFICATION), SIM_CARD_1_MASK);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);

    // 清理：释放句柄并删除测试专用临时库
    settingManager = nullptr;
    localRdb = nullptr;
    NativeRdb::RdbHelper::DeleteRdbStore(SETTING_TEST_DB_PATH);
    system("rm -rf /data/local/tmp/ringtone_setting_test");
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_IsCardAlreadyCustomised_test_001, TestSize.Level0)
{
    // Given: 本机存在一条卡1自定义短信铃声记录
    const string path = "settingMetadata_IsCardAlreadyCustomised_test_001";
    EXPECT_GE(InsertSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, "customised_test", path,
        static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1),
        static_cast<int32_t>(SourceType::SOURCE_TYPE_CUSTOMISED)), 0);
    // Then: 卡1已自定义为 true，卡2未自定义为 false
    EXPECT_TRUE(g_ringtoneSettingManager->IsCardAlreadyCustomised(
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT), SIM_CARD_1_MASK));
    EXPECT_FALSE(g_ringtoneSettingManager->IsCardAlreadyCustomised(
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT), SIM_CARD_2_MASK));
    // 非卡位类型直接返回 false
    EXPECT_FALSE(g_ringtoneSettingManager->IsCardAlreadyCustomised(
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_ALARM), SIM_CARD_1_MASK));
    // 清理：删除本用例插入的记录
    DeleteSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, path);
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_CachePresetCardBits_test_001, TestSize.Level0)
{
    // Given: 本机存在承担卡1的预置短信铃声记录
    const string path = "settingMetadata_CachePresetCardBits_test_001";
    int64_t rowId = InsertSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, "preset_cache_test",
        path, static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1),
        static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET));
    ASSERT_GE(rowId, 0);
    // When: 全量缓存预置记录卡位分布
    g_ringtoneSettingManager->CachePresetCardBits();
    // Then: 卡1缓存命中该记录，且 IsPresetTonePath 判定一致
    auto it = g_ringtoneSettingManager->presetShotCardBitsCache_.find(SIM_CARD_1_MASK);
    ASSERT_NE(it, g_ringtoneSettingManager->presetShotCardBitsCache_.end());
    EXPECT_EQ(it->second.toneId, static_cast<int32_t>(rowId));
    EXPECT_EQ(it->second.tonePath, path);
    EXPECT_TRUE(g_ringtoneSettingManager->IsPresetTonePath(
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT), SIM_CARD_1_MASK, path));
    EXPECT_FALSE(g_ringtoneSettingManager->IsPresetTonePath(
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT), SIM_CARD_2_MASK, path));
    // 清理：删除本用例插入的记录
    DeleteSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, path);
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_FlushSettings_card_test_001, TestSize.Level0)
{
    // Given: 本机存在一条未设卡位的短信铃声记录
    string path = "settingMetadata_FlushSettings_card_test_001";
    EXPECT_GE(InsertSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, "flush_card_test", path, 0,
        static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET)), 0);
    int32_t toneId = 0;
    auto ret = g_ringtoneSettingManager->CommitSetting(toneId, path,
        static_cast<int32_t>(ToneSettingType::TONE_SETTING_TYPE_SHOT),
        static_cast<int32_t>(ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1),
        static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET));
    EXPECT_EQ(ret, E_OK);
    // When: 刷写缓存到数据库（真机 DB 可能已有该卡位自定义记录，
    // 置 forceFlush 跳过"保护本机已设自定义"分支，保证卡位写入可确定复现）
    g_ringtoneSettingManager->SetForceFlush(true);
    g_ringtoneSettingManager->FlushSettings();
    g_ringtoneSettingManager->SetForceFlush(false);
    // Then: 数据库记录获得卡1卡位，缓存被清空
    EXPECT_EQ(QueryIntColumn(g_ringtoneSettingManager->ringtoneRdb_, path,
        RINGTONE_COLUMN_SHOT_TONE_TYPE), SIM_CARD_1_MASK);
    EXPECT_TRUE(g_ringtoneSettingManager->settings_.empty());
    // 清理：删除本用例插入的记录
    DeleteSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, path);
}

HWTEST_F(RingtoneSettingManagerTest, settingMetadata_TravelQueryResultSet_test_001, TestSize.Level0)
{
    // Given: 本机存在一条短信铃声记录
    const string path = "settingMetadata_TravelQueryResultSet_test_001";
    EXPECT_GE(InsertSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, "travel_query_test", path, 0,
        static_cast<int32_t>(SourceType::SOURCE_TYPE_PRESET)), 0);
    // When: 通过查询 SQL 遍历结果集
    int32_t visitedCount = 0;
    string visitedName;
    string sql = "SELECT * FROM " + RINGTONE_TABLE + " WHERE " + RINGTONE_COLUMN_DATA + " = \"" + path + "\"";
    auto ret = g_ringtoneSettingManager->TravelQueryResultSet(sql,
        [&visitedCount, &visitedName](shared_ptr<RingtoneMetadata> &meta) -> bool {
            visitedCount++;
            visitedName = meta->GetDisplayName();
            return false;
        });
    // Then: 回调被调用一次且解析出正确记录
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(visitedCount, 1);
    EXPECT_EQ(visitedName, "travel_query_test");
    // 空结果集不触发回调
    visitedCount = 0;
    ret = g_ringtoneSettingManager->TravelQueryResultSet(
        "SELECT * FROM " + RINGTONE_TABLE + " WHERE 1 = 0",
        [&visitedCount](shared_ptr<RingtoneMetadata> &meta) -> bool {
            visitedCount++;
            return false;
        });
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(visitedCount, 0);
    // 清理：删除本用例插入的记录
    DeleteSettingTestRecord(g_ringtoneSettingManager->ringtoneRdb_, path);
}

} // namespace Media
} // namespace OHOS