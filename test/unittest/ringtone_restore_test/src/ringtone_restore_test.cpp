/*
 * Copyright (C) 2024 Huawei Device Co., Ltd.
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

#define MLOG_TAG "RingtoneRestoreTest"

#include "ringtone_restore_test.h"

#define private public
#define protected public
#include "ringtone_restore.h"
#include "ringtone_restore_base.h"
#include "ringtone_restore_napi.h"
#include "ringtone_dualfwk_restore.h"
#undef protected
#undef private
#include "ringtone_file_utils.h"
#include "ringtone_source.h"
#include "ringtone_restore_factory.h"
#include "ringtone_unittest_utils.h"
#include "ringtone_rdbstore.h"
#include "ringtone_restore_db_utils.h"
#include "ringtone_errno.h"
#include "ringtone_log.h"
#include "ability_context_impl.h"
#include "datashare_helper.h"
#include "iservice_registry.h"
#include "ringtone_restore_type.h"

using namespace std;
using namespace testing::ext;

namespace OHOS {
namespace Media {
constexpr int STORAGE_MANAGER_MANAGER_ID = 5003;
static const int32_t INVALID_QUERY_OFFSET = -1;
const string TEST_BACKUP_PATH = "/data/test/backup";
const string TEST_BACKUP_DATA = "/data/local/tmp/test/Adara.ogg";
const string TEST_BACKUP_DB_PATH = TEST_BACKUP_PATH + "/data/storage/el2/database/rdb/ringtone_library.db";
// 使用测试专用临时库：原路径 /data/app/el1/100/database/com.ohos.ringtonelibrary.ringtonelibrarydata/...
// 是设备上真实铃声库的数据库，ClearData 的无条件 DELETE 会清空用户铃声列表
const string LOCAL_DB_PATH =
    "/data/local/tmp/ringtone_restore_test/local_rdb/ringtone_library.db";

unique_ptr<RingtoneRestore> g_restoreService = nullptr;
RingtoneSource g_ringtoneSource;
shared_ptr<RingtoneUnistore> g_rdbStore;
shared_ptr<DataShare::DataShareHelper> g_ringtoneshare;

const vector<string> CLEAR_SQLS = {
    "DELETE FROM " + RINGTONE_TABLE,
};

void ExecuteSqls(shared_ptr<NativeRdb::RdbStore> store, const vector<string> &sqls)
{
    for (const auto &sql : sqls) {
        int32_t errCode = store->ExecuteSql(sql);
        if (errCode == E_OK) {
            continue;
        }
        RINGTONE_ERR_LOG("Execute %{public}s failed: %{public}d", sql.c_str(), errCode);
    }
}

void ClearData()
{
    RINGTONE_INFO_LOG("Start clear data");
    // 只清理测试专用临时库，禁止触碰真实铃声库及其实体铃声文件
    ExecuteSqls(g_restoreService->localRdb_, CLEAR_SQLS);
    RINGTONE_INFO_LOG("End clear data");
}

void ClearCloneSource(RingtoneSource &source, const string &dbPath)
{
    source.restoreRdbPtr_ = nullptr;
    NativeRdb::RdbHelper::DeleteRdbStore(dbPath);
}

void Init(RingtoneSource &source, const string &path)
{
    RINGTONE_INFO_LOG("Start init clone source database");
    source.Init(path, LOCAL_DB_PATH);
}

shared_ptr<NativeRdb::ResultSet> GetResultSet(shared_ptr<NativeRdb::RdbStore> rdbStore, const string &querySql)
{
    if (rdbStore == nullptr) {
        RINGTONE_ERR_LOG("rdbStore is nullptr");
        return nullptr;
    }
    return rdbStore->QuerySql(querySql);
}

void QueryInt(shared_ptr<NativeRdb::RdbStore> rdbStore, const string &querySql, const string &columnName,
    int32_t &result)
{
    ASSERT_NE(rdbStore, nullptr);
    auto resultSet = rdbStore->QuerySql(querySql);
    ASSERT_NE(resultSet, nullptr);
    ASSERT_EQ(resultSet->GoToFirstRow(), E_OK);
    result = GetInt32Val(columnName, resultSet);
    RINGTONE_INFO_LOG("Query %{public}s result: %{public}d", querySql.c_str(), result);
}

void RingtoneRestoreTest::SetUpTestCase(void)
{
    // 测试专用临时库目录，确保不打开设备真实铃声库
    system("mkdir -p /data/local/tmp/ringtone_restore_test/local_rdb");
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> rUniStore  = RingtoneRdbStore::GetInstance(abilityContextImpl);
    int32_t ret = rUniStore->Init();
    EXPECT_EQ(ret, E_OK);

    auto sam = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    auto remoteObj = sam->GetSystemAbility(STORAGE_MANAGER_MANAGER_ID);
    g_ringtoneshare = DataShare::DataShareHelper::Creator(remoteObj, "datashare:///ringtone");
    Init(g_ringtoneSource, TEST_BACKUP_DB_PATH);
    g_restoreService = make_unique<RingtoneRestore>();
    g_restoreService->localRdb_ = g_ringtoneSource.localRdbPtr_; // local database
    g_restoreService->restoreRdb_ = g_ringtoneSource.restoreRdbPtr_; // source database
    g_restoreService->settingMgr_ = make_unique<RingtoneSettingManager>(g_ringtoneSource.localRdbPtr_);
}

void RingtoneRestoreTest::TearDownTestCase(void)
{
    g_ringtoneshare->Release();
    ClearData();
    g_restoreService->localRdb_ = nullptr;
    g_restoreService->restoreRdb_ = nullptr;
    g_restoreService->settingMgr_ = nullptr;
    NativeRdb::RdbHelper::DeleteRdbStore(TEST_BACKUP_DB_PATH);
    NativeRdb::RdbHelper::DeleteRdbStore(LOCAL_DB_PATH);
    system("rm -rf /data/local/tmp/ringtone_restore_test");
    // 仅清理恢复流程产生的临时备份数据，保留 /storage/media/local 下的系统预置文件
    system("rm -rf /storage/media/local/files/.backup");
}

void RingtoneRestoreTest::SetUp()
{
    system("mkdir /data/local/tmp/test");
    system("mkdir /data/local/tmp/testMove");
    system("mkdir -p /data/local/tmp/test/data/storage/el2/database/rdb");
    system("touch /data/local/tmp/test/data/storage/el2/database/rdb/ringtone_library.db");
}

void RingtoneRestoreTest::TearDown()
{
    system("rm -rf /data/local/tmp/test");
    system("rm -rf /data/local/tmp/testMove");
}

HWTEST_F(RingtoneRestoreTest, ringtone_restore_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_restore_test_0001 start");
    ClearData();
    auto infos = g_restoreService->QueryFileInfos(INVALID_QUERY_OFFSET);
    EXPECT_EQ(infos.empty(), false);
    EXPECT_NE(infos.size(), 0);
    const int32_t offset = 1;
    infos = g_restoreService->QueryFileInfos(offset);
    EXPECT_EQ(infos.empty(), false);
    EXPECT_NE(infos.size(), 0);
    RINGTONE_INFO_LOG("ringtone_restore_test_0001 end");
}

HWTEST_F(RingtoneRestoreTest, ringtone_restore_test_0002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_restore_test_0002 start");
    ClearData();
    auto infos = g_restoreService->QueryFileInfos(INVALID_QUERY_OFFSET);
    EXPECT_EQ(infos.empty(), false);
    EXPECT_NE(infos.size(), 0);
    string alarmsDir = g_restoreService->GetRestoreDir(ToneType::TONE_TYPE_ALARM);
    EXPECT_EQ(alarmsDir, RINGTONE_RESTORE_DIR + "/alarms");
    string notificationsDir = g_restoreService->GetRestoreDir(ToneType::TONE_TYPE_NOTIFICATION);
    EXPECT_EQ(notificationsDir, RINGTONE_RESTORE_DIR + "/notifications");
    string ringtonesDir = g_restoreService->GetRestoreDir(ToneType::TONE_TYPE_RINGTONE);
    EXPECT_EQ(ringtonesDir, RINGTONE_RESTORE_DIR + "/ringtones");
    RINGTONE_INFO_LOG("ringtone_restore_test_0002 end");
}

HWTEST_F(RingtoneRestoreTest, ringtone_restore_test_0003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_restore_test_0003 start");
    std::vector<FileInfo> infos;
    FileInfo info;
    info .toneType = ToneType::TONE_TYPE_ALARM;
    info.data = TEST_BACKUP_DATA;
    infos.push_back(info);
    EXPECT_EQ(RingtoneFileUtils::CreateFile(TEST_BACKUP_DATA), E_SUCCESS);
    vector<NativeRdb::ValuesBucket> values = g_restoreService->MakeInsertValues(infos);
    int64_t rowNum = 0;
    int32_t errCode = g_restoreService->BatchInsert(RINGTONE_TABLE, values, rowNum);
    EXPECT_EQ(errCode, Media::E_OK);
    RINGTONE_INFO_LOG("ringtone_restore_test_0003 end");
}

HWTEST_F(RingtoneRestoreTest, ringtone_restore_test_0004, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_restore_test_0004 start");
    int32_t ringtoneCount = RingtoneRestoreDbUtils::QueryRingtoneCount(g_restoreService->localRdb_);
    std::shared_ptr<NativeRdb::RdbStore> rdbStore = nullptr;
    ringtoneCount = RingtoneRestoreDbUtils::QueryRingtoneCount(rdbStore);
    EXPECT_EQ(ringtoneCount, 0);
    RINGTONE_INFO_LOG("ringtone_restore_test_0004 end");
}

HWTEST_F(RingtoneRestoreTest, restore_MoveDirectory_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("restore_MoveDirectory_test_0001 start");
    g_restoreService->backupPath_ = TEST_BACKUP_PATH;
    g_restoreService->StartRestore();
    auto infos = g_restoreService->QueryFileInfos(INVALID_QUERY_OFFSET);
    EXPECT_EQ(infos.empty(), false);
    EXPECT_NE(infos.size(), 0);
    g_restoreService->InsertTones(infos);
    string srcDir = "/data/local/tmp/test/";
    string dstDir = "/data/local/tmp/testMove/";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(TEST_BACKUP_DATA), E_SUCCESS);
    auto ret = g_restoreService->MoveDirectory(srcDir, dstDir);
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("restore_MoveDirectory_test_0001 end");
}

HWTEST_F(RingtoneRestoreTest, restore_OnPrepare_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("restore_OnPrepare_test_0001 start");
    const string backupPath;
    auto ret = g_restoreService->Init(backupPath);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    g_restoreService->restoreRdb_ = nullptr;
    g_restoreService->StartRestore();
    int errCode = 0;
    NativeRdb::RdbStoreConfig localRdbConfig(LOCAL_DB_PATH);
    RingtoneLocalRdbOpenCb localDbHelper;
    NativeRdb::RdbHelper::GetRdbStore(localRdbConfig, 1, localDbHelper, errCode);
    g_restoreService->restoreRdb_ = g_ringtoneSource.restoreRdbPtr_;
    g_restoreService->backupPath_.clear();
    g_restoreService->StartRestore();
    g_restoreService->backupPath_ = TEST_BACKUP_PATH;
    FileInfo info;
    info.title = TITLE_DEFAULT;
    g_restoreService->UpdateRestoreFileInfo(info);
    EXPECT_EQ(RingtoneFileUtils::CreateFile(TEST_BACKUP_DATA), E_SUCCESS);
    info.data = TEST_BACKUP_DATA;
    vector<FileInfo> infos;
    infos.push_back(info);
    g_restoreService->CheckRestoreFileInfos(infos);
    const std::string destPath = "/restore_Init_test_0001/data";
    bool result = g_restoreService->OnPrepare(info, destPath);
    EXPECT_EQ(result, false);
    info.data = "restore_OnPrepare_test_0001";
    result = g_restoreService->OnPrepare(info, TEST_BACKUP_DATA);
    EXPECT_EQ(result, false);
    info.data = "createfile_001./data";
    result = g_restoreService->OnPrepare(info, TEST_BACKUP_DATA);
    EXPECT_EQ(result, false);
    RINGTONE_INFO_LOG("restore_OnPrepare_test_0001 end");
}

HWTEST_F(RingtoneRestoreTest, restore_GetRestoreDir_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("restore_GetRestoreDir_test_0001 start");
    const string backupPath = "/data/local/tmp/test";
    auto val = g_restoreService->Init(backupPath);
    EXPECT_EQ(val, E_OK);
    FileInfo fileInfo;
    auto ret = g_restoreService->SetInsertValue(fileInfo);
    ASSERT_TRUE(ret.Size() == 0);
    fileInfo.restorePath = "restore_MoveDirectory_test_0001";
    ret = g_restoreService->SetInsertValue(fileInfo);
    ASSERT_TRUE(ret.Size() == 0);
    std::vector<FileInfo> fileInfos;
    g_restoreService->localRdb_ = nullptr;
    g_restoreService->InsertTones(fileInfos);
    g_restoreService->localRdb_ = g_ringtoneSource.restoreRdbPtr_;
    int32_t toneType = static_cast<int32_t>(ToneType::TONE_TYPE_MAX);
    auto result = g_restoreService->GetRestoreDir(toneType);
    string strEmpty = {};
    EXPECT_EQ(result, strEmpty);
    RINGTONE_INFO_LOG("restore_GetRestoreDir_test_0001 end");
}

HWTEST_F(RingtoneRestoreTest, restore_GetColumnInfoMap_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("restore_GetColumnInfoMap_test_0001 start");
    int32_t changeRows = 0;
    NativeRdb::ValuesBucket values;
    const string name = "test_name";
    values.PutString(RINGTONE_COLUMN_DISPLAY_NAME, name);
    std::unique_ptr<NativeRdb::AbsRdbPredicates> predicates =
        make_unique<NativeRdb::AbsRdbPredicates>(RINGTONE_TABLE);
    int32_t ret = RingtoneRestoreDbUtils::Update(g_restoreService->localRdb_, changeRows, values, predicates);
    EXPECT_EQ(ret, E_OK);
    std::shared_ptr<NativeRdb::RdbStore> rdbStore = nullptr;
    ret = RingtoneRestoreDbUtils::Update(rdbStore, changeRows, values, predicates);
    EXPECT_EQ(ret, E_FAIL);
    auto result = RingtoneRestoreDbUtils::GetColumnInfoMap(g_restoreService->localRdb_, RINGTONE_TABLE);
    std::unordered_map<std::string, std::string> columnInfoMap;
    EXPECT_NE(result, columnInfoMap);
    result = RingtoneRestoreDbUtils::GetColumnInfoMap(rdbStore, RINGTONE_TABLE);
    EXPECT_EQ(result, columnInfoMap);
    RINGTONE_INFO_LOG("restore_GetColumnInfoMap_test_0001 end");
}

HWTEST_F(RingtoneRestoreTest, restore_TransactionCommit_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("restore_TransactionCommit_test_0001 start");
    unique_ptr<RingtoneRdbTransaction> rdbTransaction =
        make_unique<RingtoneRdbTransaction>(g_restoreService->localRdb_);
    auto ret = rdbTransaction->Start();
    EXPECT_EQ(ret, E_SUCCESS);
    ret = rdbTransaction->Start();
    EXPECT_EQ(ret, E_SUCCESS);
    ret = rdbTransaction->BeginTransaction();
    EXPECT_EQ(ret, E_HAS_DB_ERROR);
    rdbTransaction->isInTransaction_.store(false);
    ret = rdbTransaction->BeginTransaction();
    EXPECT_EQ(ret, E_HAS_DB_ERROR);
    ret = rdbTransaction->TransactionCommit();
    EXPECT_EQ(ret, E_HAS_DB_ERROR);
    rdbTransaction->isInTransaction_.store(true);
    ret = rdbTransaction->BeginTransaction();
    EXPECT_EQ(ret, E_HAS_DB_ERROR);
    rdbTransaction->rdbStore_ = nullptr;
    ret = rdbTransaction->TransactionCommit();
    EXPECT_EQ(ret, E_HAS_DB_ERROR);
    rdbTransaction->rdbStore_ = g_restoreService->localRdb_;
    ret = rdbTransaction->TransactionCommit();
    EXPECT_EQ(ret, E_SUCCESS);
    RINGTONE_INFO_LOG("restore_TransactionCommit_test_0001 end");
}

HWTEST_F(RingtoneRestoreTest, restore_TransactionRollback_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("restore_TransactionRollback_test_0001 start");
    unique_ptr<RingtoneRdbTransaction> rdbTransaction =
        make_unique<RingtoneRdbTransaction>(g_restoreService->localRdb_);
    rdbTransaction->Finish();
    auto ret = rdbTransaction->Start();
    EXPECT_EQ(ret, E_SUCCESS);
    rdbTransaction->Finish();
    rdbTransaction->Finish();
    rdbTransaction->rdbStore_ = nullptr;
    rdbTransaction->BeginTransaction();
    rdbTransaction->TransactionRollback();
    rdbTransaction->rdbStore_ = g_restoreService->localRdb_;
    ret = rdbTransaction->Start();
    EXPECT_EQ(ret, E_SUCCESS);
    ret = rdbTransaction->TransactionRollback();
    EXPECT_EQ(ret, E_HAS_DB_ERROR);
    RINGTONE_INFO_LOG("restore_TransactionRollback_test_0001 end");
}

HWTEST_F(RingtoneRestoreTest, restore_JSStartRestore_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_restore_test_0004 start");
    // Given: 单框架克隆场景。工程全局关闭 RTTI，无法用 dynamic_cast 校验具体类型，
    // 改用类型判别行为断言：单框架对象（RingtoneRestore）不重载基类 LoadDualFwkConf（仅返回 -1），
    // 双框架对象（RingtoneDualFwkRestore/RingtoneDualFwkRestoreClone）重载后创建双框架配置对象
    // When: 工厂创建恢复对象并触发双框架配置加载
    // Then: 单框架对象走基类默认实现，返回 -1（双框架重载实现不会返回 -1）
    RestoreSceneType type = RestoreSceneType::RESTORE_SCENE_TYPE_SINGLE_CLONE;
    auto ret = RingtoneRestoreFactory::CreateObj(type);
    ASSERT_NE(ret, nullptr);
    auto *restoreBase = static_cast<RingtoneRestoreBase *>(ret.get());
    EXPECT_EQ(restoreBase->LoadDualFwkConf(""), -1);

    // Given: 双框架克隆场景
    // When: 工厂创建恢复对象并触发双框架配置加载
    // Then: 双框架对象重载 LoadDualFwkConf，创建 DualFwkSoundSetting 实例
    type = RestoreSceneType::RESTORE_SCENE_TYPE_DUAL_CLONE;
    ret = RingtoneRestoreFactory::CreateObj(type);
    ASSERT_NE(ret, nullptr);
    auto *dualFwkRestore = static_cast<RingtoneDualFwkRestore *>(ret.get());
    EXPECT_EQ(dualFwkRestore->LoadDualFwkConf(""), E_SUCCESS);
    EXPECT_NE(dualFwkRestore->dualFwkSetting_, nullptr);

    // Given: 双框架升级场景
    // When: 工厂创建恢复对象并触发双框架配置加载
    // Then: 双框架对象重载 LoadDualFwkConf，创建 DualFwkSoundSetting 实例
    type = RestoreSceneType::RESTORE_SCENE_TYPE_DUAL_UPGRADE;
    ret = RingtoneRestoreFactory::CreateObj(type);
    ASSERT_NE(ret, nullptr);
    dualFwkRestore = static_cast<RingtoneDualFwkRestore *>(ret.get());
    EXPECT_EQ(dualFwkRestore->LoadDualFwkConf(""), E_SUCCESS);
    EXPECT_NE(dualFwkRestore->dualFwkSetting_, nullptr);
    RINGTONE_INFO_LOG("ringtone_restore_test_0004 end");
}

HWTEST_F(RingtoneRestoreTest, restore_JSStartRestore_test_0002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("restore_JSStartRestore_test_0002 start");
    RestoreSceneType type = static_cast<RestoreSceneType>(-1);
    auto ret = RingtoneRestoreFactory::CreateObj(type);
    EXPECT_EQ(ret, nullptr);
    RINGTONE_INFO_LOG("restore_JSStartRestore_test_0002 end");
}

HWTEST_F(RingtoneRestoreTest, ringtone_CheckSetting_test_0003, TestSize.Level0)
{
    FileInfo info;
    info.shotToneType = ShotToneType::SHOT_TONE_TYPE_MAX;
    info.shotToneSourceType = SourceType::SOURCE_TYPE_INVALID;
    info.ringToneType = RingToneType::RING_TONE_TYPE_MAX;
    info.ringToneSourceType = SourceType::SOURCE_TYPE_INVALID;
    info.notificationToneType = NotificationToneType::NOTIFICATION_TONE_TYPE;
    info.notificationToneSourceType = SourceType::SOURCE_TYPE_INVALID;
    info.alarmToneType = AlarmToneType::ALARM_TONE_TYPE;
    info.alarmToneSourceType = SourceType::SOURCE_TYPE_INVALID;
    g_restoreService->CheckSetting(info);
    info.shotToneType = ShotToneType::SHOT_TONE_TYPE_SIM_CARD_1;
    info.ringToneType = RingToneType::RING_TONE_TYPE_SIM_CARD_1;
    info.notificationToneSourceType = SourceType::SOURCE_TYPE_CUSTOMISED;
    info.alarmToneSourceType = SourceType::SOURCE_TYPE_CUSTOMISED;
    g_restoreService->CheckSetting(info);
    info.shotToneSourceType = SourceType::SOURCE_TYPE_CUSTOMISED;
    info.ringToneSourceType = SourceType::SOURCE_TYPE_CUSTOMISED;
    g_restoreService->CheckSetting(info);
    vector<NativeRdb::ValuesBucket> values;
    int64_t rowNum = 0;
    int32_t errCode = g_restoreService->BatchInsert(RINGTONE_TABLE, values, rowNum);
    EXPECT_EQ(errCode, Media::E_OK);
}

HWTEST_F(RingtoneRestoreTest, restore_Napi_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("restore_Napi_test_0001 start");
    uv_loop_s loop1;
    uv_work_t *work1 = nullptr;
    RingtoneRestoreNapi::UvQueueWork(&loop1, work1);
    uv_loop_s *loop2 = nullptr;
    RingtoneRestoreNapi::UvQueueWork(loop2, work1);
    napi_env env = nullptr;
    napi_callback_info info = nullptr;
    napi_value result = RingtoneRestoreNapi::JSStartRestore(env, info);
    EXPECT_EQ(result, nullptr);
    RINGTONE_INFO_LOG("restore_Napi_test_0001 end");
}

HWTEST_F(RingtoneRestoreTest, ringtone_CheckNotRingtoneRestore_test_0001, TestSize.Level0)
{
    ASSERT_NE(g_restoreService, nullptr);
    ASSERT_NE(g_restoreService->localRdb_, nullptr);
    // Given: 本地 DB 预置一条 SIM1 来电自定义铃声记录（HasCustomisedSetting 命中，
    // NeedCommitSetting 返回 false，无铃声恢复不应覆盖用户自定义设置）
    vector<NativeRdb::ValuesBucket> values;
    NativeRdb::ValuesBucket value;
    value.PutInt(RINGTONE_COLUMN_RING_TONE_TYPE, RING_TONE_TYPE_SIM_CARD_1);
    value.PutString(RINGTONE_COLUMN_DISPLAY_NAME, "CheckNotRingtoneRestore_test_0001");
    value.PutString(RINGTONE_COLUMN_DATA, "/storage/cloud/files/Ringtone/check_not_ringtone_restore_test.ogg");
    value.PutInt(RINGTONE_COLUMN_RING_TONE_SOURCE_TYPE, SOURCE_TYPE_CUSTOMISED);
    values.push_back(value);
    int64_t rowNum = 0;
    int32_t errCode = g_restoreService->BatchInsert(RINGTONE_TABLE, values, rowNum);
    ASSERT_EQ(errCode, Media::E_OK);

    // When: 执行无铃声恢复检查
    g_restoreService->CheckNotRingtoneRestore();

    // Then: 本地自定义铃声记录未被覆盖，ring_tone_source_type 保持 CUSTOMISED
    string querySql = "SELECT " + RINGTONE_COLUMN_RING_TONE_SOURCE_TYPE + " FROM " + RINGTONE_TABLE +
        " WHERE " + RINGTONE_COLUMN_DISPLAY_NAME + " = 'CheckNotRingtoneRestore_test_0001'";
    int32_t sourceType = RingtoneRestoreDbUtils::QueryInt(g_restoreService->localRdb_, querySql,
        RINGTONE_COLUMN_RING_TONE_SOURCE_TYPE);
    EXPECT_EQ(sourceType, SOURCE_TYPE_CUSTOMISED);
}

HWTEST_F(RingtoneRestoreTest, ringtone_VibrateSettingClone_test_0001, TestSize.Level0)
{
    ASSERT_NE(g_restoreService, nullptr);
    ASSERT_NE(g_restoreService->localRdb_, nullptr);

    int32_t testMode1 = VIBRATE_PLAYMODE_INVALID;
    int32_t mode = testMode1;
    VibratePlayMode testMode2 = VIBRATE_PLAYMODE_NONE;
    FileInfo info;
    SimcardMode sim1 = SIMCARD_MODE_1;
    ToneSettingType ringtoneSetting = TONE_SETTING_TYPE_RINGTONE;

    auto queryFunc = [&]() {
        string querySql = "SELECT * FROM " + SIMCARD_SETTING_TABLE + " WHERE " +  SIMCARD_SETTING_COLUMN_MODE +
            " = " + std::to_string(sim1) + " AND " + SIMCARD_SETTING_COLUMN_RINGTONE_TYPE +
            " = " + std::to_string(ringtoneSetting);
        mode = RingtoneRestoreDbUtils::QueryInt(g_restoreService->localRdb_, querySql,
            SIMCARD_SETTING_COLUMN_RING_MODE);
    };
    g_restoreService->CheckUpdateVibrateSetting(info);
    queryFunc();
    EXPECT_NE(mode, testMode1);

    VibrateFileInfo vibrateFileInfo{sim1, ringtoneSetting,
        TONE_TYPE_RINGTONE, VIBRATE_TYPE_STANDARD, testMode2};
    
    info.vibrateInfo = vibrateFileInfo;
    g_restoreService->CheckUpdateVibrateSetting(info);
    queryFunc();
    EXPECT_EQ(mode, testMode2);
}

HWTEST_F(RingtoneRestoreTest, ringtone_VibrateSettingClone_test_0002, TestSize.Level0)
{
    ASSERT_NE(g_restoreService, nullptr);
    ASSERT_NE(g_restoreService->localRdb_, nullptr);
    // Given: 预置一条铃声记录，notification/alarm 的 source 为 PRESET（非 2，可被清除逻辑更新）
    const string testData = "/storage/cloud/files/Ringtone/vibrate_setting_clone_test_0002.ogg";
    vector<NativeRdb::ValuesBucket> values;
    NativeRdb::ValuesBucket value;
    value.PutString(RINGTONE_COLUMN_DATA, testData);
    value.PutString(RINGTONE_COLUMN_DISPLAY_NAME, "VibrateSettingClone_test_0002");
    value.PutInt(RINGTONE_COLUMN_NOTIFICATION_TONE_TYPE, NOTIFICATION_TONE_TYPE);
    value.PutInt(RINGTONE_COLUMN_NOTIFICATION_TONE_SOURCE_TYPE, SOURCE_TYPE_PRESET);
    value.PutInt(RINGTONE_COLUMN_ALARM_TONE_TYPE, ALARM_TONE_TYPE);
    value.PutInt(RINGTONE_COLUMN_ALARM_TONE_SOURCE_TYPE, SOURCE_TYPE_PRESET);
    values.push_back(value);
    int64_t rowNum = 0;
    int32_t errCode = g_restoreService->BatchInsert(RINGTONE_TABLE, values, rowNum);
    ASSERT_EQ(errCode, Media::E_OK);

    // When: CheckSetting 处理 NOT+INVALID 的通知/闹钟设置（触发本地记录清除逻辑）
    FileInfo info1;
    info1.simcard = SIMCARD_MODE_1;
    info1.restorePath = testData;
    info1.notificationToneType = NOTIFICATION_TONE_TYPE_NOT;
    info1.notificationToneSourceType = SOURCE_TYPE_INVALID;
    info1.alarmToneType = ALARM_TONE_TYPE_NOT;
    info1.alarmToneSourceType = SOURCE_TYPE_INVALID;
    g_restoreService->CheckSetting(info1);

    // Then: 通知/闹钟铃声记录被清除，source_type 被置为 SOURCE_TYPE_NOT_SET
    string notifQuerySql = "SELECT " + RINGTONE_COLUMN_NOTIFICATION_TONE_SOURCE_TYPE + " FROM " +
        RINGTONE_TABLE + " WHERE " + RINGTONE_COLUMN_DISPLAY_NAME + " = 'VibrateSettingClone_test_0002'";
    int32_t notifSource = RingtoneRestoreDbUtils::QueryInt(g_restoreService->localRdb_, notifQuerySql,
        RINGTONE_COLUMN_NOTIFICATION_TONE_SOURCE_TYPE);
    EXPECT_EQ(notifSource, SOURCE_TYPE_NOT_SET);
    string alarmQuerySql = "SELECT " + RINGTONE_COLUMN_ALARM_TONE_SOURCE_TYPE + " FROM " +
        RINGTONE_TABLE + " WHERE " + RINGTONE_COLUMN_DISPLAY_NAME + " = 'VibrateSettingClone_test_0002'";
    int32_t alarmSource = RingtoneRestoreDbUtils::QueryInt(g_restoreService->localRdb_, alarmQuerySql,
        RINGTONE_COLUMN_ALARM_TONE_SOURCE_TYPE);
    EXPECT_EQ(alarmSource, SOURCE_TYPE_NOT_SET);
}

HWTEST_F(RingtoneRestoreTest, ringtone_IsRingtoneSet_test_0001, TestSize.Level0)
{
    ASSERT_NE(g_restoreService, nullptr);
    vector<NativeRdb::ValuesBucket> values;
    NativeRdb::ValuesBucket value;
    value.PutInt(RINGTONE_COLUMN_SHOT_TONE_TYPE, SIMCARD_MODE_1);
    value.PutString(RINGTONE_COLUMN_DISPLAY_NAME, "IsRingtoneSet_test_0001");
    value.PutInt(RINGTONE_COLUMN_SHOT_TONE_SOURCE_TYPE, SOURCE_TYPE_CUSTOMISED);
    value.PutInt(RINGTONE_COLUMN_NOTIFICATION_TONE_TYPE, SIMCARD_MODE_1);
    value.PutInt(RINGTONE_COLUMN_NOTIFICATION_TONE_SOURCE_TYPE, SOURCE_TYPE_CUSTOMISED);
    value.PutInt(RINGTONE_COLUMN_RING_TONE_TYPE, SIMCARD_MODE_1);
    value.PutInt(RINGTONE_COLUMN_RING_TONE_SOURCE_TYPE, SOURCE_TYPE_CUSTOMISED);
    value.PutInt(RINGTONE_COLUMN_ALARM_TONE_TYPE, SIMCARD_MODE_1);
    value.PutInt(RINGTONE_COLUMN_ALARM_TONE_SOURCE_TYPE, SOURCE_TYPE_CUSTOMISED);
    values.push_back(value);

    int64_t rowNum = 0;
    int32_t errCode = g_restoreService->BatchInsert(RINGTONE_TABLE, values, rowNum);
    EXPECT_EQ(errCode, Media::E_OK);

    EXPECT_EQ(g_restoreService->IsRingtoneSet(TONE_SETTING_TYPE_ALARM, SIMCARD_MODE_1), true);
    EXPECT_EQ(g_restoreService->IsRingtoneSet(TONE_SETTING_TYPE_SHOT, SIMCARD_MODE_1), true);
    EXPECT_EQ(g_restoreService->IsRingtoneSet(TONE_SETTING_TYPE_RINGTONE, SIMCARD_MODE_1), true);
    EXPECT_EQ(g_restoreService->IsRingtoneSet(TONE_SETTING_TYPE_NOTIFICATION, SIMCARD_MODE_1), true);
}
} // namespace Media
} // namespace OHOS