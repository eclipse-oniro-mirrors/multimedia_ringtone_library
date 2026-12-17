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
#define MLOG_TAG "FileExtUnitTest"

#include "ringtone_data_manager_test.h"

#include <fstream>
#include <iostream>
#include <unistd.h>

#include "ability_context_impl.h"
#include "datashare_helper.h"
#include "get_self_permissions.h"
#include "iservice_registry.h"
#define private public
#include "ringtone_data_manager.h"
#undef private
#include "ringtone_errno.h"
#include "ringtone_fetch_result.h"
#include "ringtone_file_utils.h"
#include "ringtone_log.h"
#include "ringtone_rdbstore.h"
#include "ringtone_unittest_store.h"

using namespace std;
using namespace testing::ext;

namespace OHOS {
namespace Media {
const string RINGTONE_LIBRARY_PATH = "/storage/cloud/files/Ringtone";
const string VIBRATE_LIBRARY_PATH = "/storage/cloud/files/Vibrate";
const string MTP_FORMAT_OGG = ".ogg"; // OGG audio files
const string MTP_FORMAT_MP3 = ".mp3"; // MP3 audio files
const string MTP_FORMAT_MP4 = ".mp4"; // MP4 video files
const string VIBRATE_FORMAT_JSON = ".json";
const string TEST_INSERT_RINGTONE_LIBRARY = "test_insert_ringtone_library";
const string TEST_INSERT_VIBRATE_LIBRARY = "test_insert_ringtone_library";
const int TEST_RINGTONE_COLUMN_SIZE = 1022;
const string RAINNING = "rainning";
const int TEST_RINGTONE_COLUMN_TONE_TYPE = 2;
const int TEST_VIBRATE_COLUMN_VIBRATE_TYPE = 1;
const int TEST_VIBRATE_COLUMN_SOURCE_TYPE = 1;
const int TEST_SIMCARD_SETTING_MODE = 1;
const string MP3 = "mp3";
const string JSON = "json";
const string ERROR_RINGTONE_TABLE = "ThotoFiles";
const string SELECT_STR = " < ? ";

void RingtoneDataManagerUnitTest::SetUpTestCase()
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    auto ret = RingtoneDataManager::GetInstance()->Init(abilityContextImpl);
    CHECK_AND_RETURN_LOG(ret == E_OK, "InitMediaLibraryMgr failed, ret: %{public}d", ret);

    vector<string> perms;
    perms.push_back("ohos.permission.WRITE_RINGTONE");

    uint64_t tokenId = 0;
    RingtonePermissionUtilsUnitTest::SetAccessTokenPermission("RingtoneDataManagerUnitTest", perms, tokenId);
    ASSERT_TRUE(tokenId != 0);
}

void RingtoneDataManagerUnitTest::TearDownTestCase()
{
    // 仅清理本套件写入的产物，避免删除 /storage/cloud/files 下可能存在的预置/用户文件
    system("rm -rf /storage/cloud/files/Ringtone");
    system("rm -rf /storage/cloud/files/Vibrate");
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    dataManager->ClearRingtoneDataMgr();
}

void RingtoneDataManagerUnitTest::SetUp(void)
{
    // 仅清理本套件写入的产物，避免删除 /storage/cloud/files 下可能存在的预置/用户文件
    system("rm -rf /storage/cloud/files/Ringtone");
    system("rm -rf /storage/cloud/files/Vibrate");
    system("mkdir -p /storage/cloud/files");
    system("mkdir -p /storage/cloud/files/Ringtone");
}

void RingtoneDataManagerUnitTest::TearDown(void) {}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Insert_Test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Insert_Test_001::Start");
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DATA,
        static_cast<string>(RINGTONE_LIBRARY_PATH + RINGTONE_SLASH_CHAR +
        TEST_INSERT_RINGTONE_LIBRARY + to_string(0) + MTP_FORMAT_OGG));
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_DISPLAY_NAME, static_cast<string>(RAINNING) + MTP_FORMAT_OGG);
    valuesBucket.Put(RINGTONE_COLUMN_TITLE, static_cast<string>(RAINNING));
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    EXPECT_EQ((retVal > 0), true);
    RINGTONE_INFO_LOG("dataManager_Insert_Test_001::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Insert_Test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Insert_Test_002::Start");
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DATA,
        static_cast<string>(RINGTONE_LIBRARY_PATH + RINGTONE_SLASH_CHAR +
        TEST_INSERT_RINGTONE_LIBRARY + to_string(1) + MTP_FORMAT_MP3));
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_TONE_TYPE, static_cast<int>(TEST_RINGTONE_COLUMN_TONE_TYPE));
    valuesBucket.Put(RINGTONE_COLUMN_MIME_TYPE, MP3);
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    EXPECT_EQ((retVal > 0), true);
    RINGTONE_INFO_LOG("dataManager_Insert_Test_002::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Insert_Test_003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Insert_Test_003::Start");
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DATA, RINGTONE_DEFAULT_STR);
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_TONE_TYPE, static_cast<int>(TEST_RINGTONE_COLUMN_TONE_TYPE));
    valuesBucket.Put(RINGTONE_COLUMN_MIME_TYPE, MP3);
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    EXPECT_EQ(retVal, E_VIOLATION_PARAMETERS);
    RINGTONE_INFO_LOG("dataManager_Insert_Test_003::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Insert_Test_004, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Insert_Test_004::Start");
    Uri uri(RINGTONE_PATH_URI);
    const string errorRingtoneLibraryPath = "/storage/cloud/files/Photo";
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DATA,
        static_cast<string>(errorRingtoneLibraryPath + RINGTONE_SLASH_CHAR +
        TEST_INSERT_RINGTONE_LIBRARY + to_string(0) + MTP_FORMAT_OGG));
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_DISPLAY_NAME, static_cast<string>(RAINNING) + MTP_FORMAT_OGG);
    valuesBucket.Put(RINGTONE_COLUMN_TITLE, static_cast<string>(RAINNING));
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    EXPECT_EQ(retVal, E_ERR);
    RINGTONE_INFO_LOG("dataManager_Insert_Test_004::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Insert_Test_005, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Insert_Test_005::Start");
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    EXPECT_EQ(retVal, E_INVALID_VALUES);
    RINGTONE_INFO_LOG("dataManager_Insert_Test_005::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Insert_Test_006, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Insert_Test_006::Start");
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    dataManager->refCnt_ = 0;
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    EXPECT_EQ(retVal, E_FAIL);
    RINGTONE_INFO_LOG("dataManager_Insert_Test_006::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Insert_Test_007, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Insert_Test_007::Start");
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    ASSERT_NE(abilityContextImpl, nullptr);
    abilityContextImpl->SetStageContext(stageContext);
    auto result = dataManager->Init(abilityContextImpl);
    EXPECT_EQ(result, E_OK);
    valuesBucket.Put(RINGTONE_COLUMN_DATA,
        static_cast<string>(RINGTONE_LIBRARY_PATH + RINGTONE_SLASH_CHAR +
        TEST_INSERT_RINGTONE_LIBRARY + to_string(1) + MTP_FORMAT_MP3));
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_TONE_TYPE, static_cast<int>(TEST_RINGTONE_COLUMN_TONE_TYPE));
    valuesBucket.Put(RINGTONE_COLUMN_MIME_TYPE, MP3);
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    shared_ptr<RingtoneUnistore> uniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    ASSERT_NE(uniStore, nullptr);
    uniStore->Stop();
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    EXPECT_EQ(retVal, E_HAS_DB_ERROR);
    uniStore->Init();
    RINGTONE_INFO_LOG("dataManager_Insert_Test_007::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Insert_Test_008, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Insert_Test_008::Start");
    Uri uri(SIMCARD_SETTING_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(SIMCARD_SETTING_COLUMN_MODE, static_cast<int>(TEST_SIMCARD_SETTING_MODE));
    RingtoneDataCommand cmd(uri, SIMCARD_SETTING_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    EXPECT_TRUE(retVal > 0);
    RINGTONE_INFO_LOG("dataManager_Insert_Test_008::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Query_Test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Query_Test_001::Start");
    vector<string> columns;
    DataShare::DataSharePredicates predicates;
    const string specialStr = " <> ";
    const int index = 3;
    string prefix = RINGTONE_COLUMN_MEDIA_TYPE + specialStr + to_string(index);
    predicates.SetWhereClause(prefix);
    Uri uri(RINGTONE_PATH_URI);
    int errCode = 0;
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::QUERY);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto queryResultSet = dataManager->Query(cmd, columns, predicates, errCode);
    EXPECT_NE((queryResultSet == nullptr), true);
    shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
        make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
    auto results = make_unique<RingtoneFetchResult<RingtoneAsset>>(move(resultSet));
    EXPECT_EQ(results->GetCount() > 0, true);
    cout << "query count = " << to_string(results->GetCount()) << endl;
    RINGTONE_INFO_LOG("dataManager_Query_Test_001::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Query_Test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Query_Test_002::Start");
    // Given: 预置一条 TONE_TYPE=TEST_RINGTONE_COLUMN_TONE_TYPE 的铃声记录（自建数据，不依赖预置库）
    const string uniqueName = "query_tone_type_test_002";
    Uri insertUri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DATA,
        static_cast<string>(RINGTONE_LIBRARY_PATH + RINGTONE_SLASH_CHAR + uniqueName + MTP_FORMAT_OGG));
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_DISPLAY_NAME, uniqueName + MTP_FORMAT_OGG);
    valuesBucket.Put(RINGTONE_COLUMN_TITLE, uniqueName);
    valuesBucket.Put(RINGTONE_COLUMN_TONE_TYPE, static_cast<int>(TEST_RINGTONE_COLUMN_TONE_TYPE));
    valuesBucket.Put(RINGTONE_COLUMN_MIME_TYPE, MP3);
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand insertCmd(insertUri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    int64_t toneId = dataManager->Insert(insertCmd, valuesBucket);
    ASSERT_GT(toneId, 0);

    // When: 按 TONE_TYPE 过滤，并限定插入记录的 tone id 排除历史数据干扰
    Uri uri(RINGTONE_PATH_URI);
    int errCode = 0;
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::QUERY);
    DataShare::DataSharePredicates queryPredicates;
    queryPredicates.EqualTo(RINGTONE_COLUMN_TONE_TYPE, to_string(TEST_RINGTONE_COLUMN_TONE_TYPE));
    queryPredicates.EqualTo(RINGTONE_COLUMN_TONE_ID, to_string(toneId));
    vector<string> columns;
    auto queryResultSet = dataManager->Query(cmd, columns, queryPredicates, errCode);
    EXPECT_NE((queryResultSet == nullptr), true);
    shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
        make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
    auto results = make_unique<RingtoneFetchResult<RingtoneAsset>>(move(resultSet));
    // Then: 恰好命中 1 条，且结果内容与插入值精确一致
    EXPECT_EQ(results->GetCount(), 1);
    unique_ptr<RingtoneAsset> ringtoneAsset = results->GetFirstObject();
    ASSERT_NE(ringtoneAsset, nullptr);
    EXPECT_EQ(ringtoneAsset->GetId(), static_cast<int32_t>(toneId));
    EXPECT_EQ(ringtoneAsset->GetToneType(), TEST_RINGTONE_COLUMN_TONE_TYPE);
    EXPECT_EQ(ringtoneAsset->GetDisplayName(), uniqueName + MTP_FORMAT_OGG);
    EXPECT_EQ(ringtoneAsset->GetMimeType(), MP3);

    // 清理：删除本用例插入的记录
    auto rawRdb = g_uniStore->GetRaw();
    if (rawRdb != nullptr) {
        rawRdb->ExecuteSql("DELETE FROM " + RINGTONE_TABLE + " WHERE " + RINGTONE_COLUMN_TONE_ID +
            " = " + to_string(toneId));
    }
    RINGTONE_INFO_LOG("dataManager_Query_Test_002::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Query_Test_003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Query_Test_003::Start");
    // Given: 预置一条 MIME_TYPE=MP3 的铃声记录（自建数据，不依赖预置库）
    const string uniqueName = "query_mime_type_test_003";
    Uri insertUri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DATA,
        static_cast<string>(RINGTONE_LIBRARY_PATH + RINGTONE_SLASH_CHAR + uniqueName + MTP_FORMAT_MP3));
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_DISPLAY_NAME, uniqueName + MTP_FORMAT_MP3);
    valuesBucket.Put(RINGTONE_COLUMN_TITLE, uniqueName);
    valuesBucket.Put(RINGTONE_COLUMN_MIME_TYPE, MP3);
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand insertCmd(insertUri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    int64_t toneId = dataManager->Insert(insertCmd, valuesBucket);
    ASSERT_GT(toneId, 0);

    // When: 按 MIME_TYPE 过滤并限定 tone id，使用列投影查询
    Uri uri(RINGTONE_PATH_URI);
    int errCode = 0;
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::QUERY);
    DataShare::DataSharePredicates queryPredicates;
    queryPredicates.EqualTo(RINGTONE_COLUMN_MIME_TYPE, MP3);
    queryPredicates.EqualTo(RINGTONE_COLUMN_TONE_ID, to_string(toneId));
    vector<string> columns = { { RINGTONE_COLUMN_TONE_ID }, { RINGTONE_COLUMN_DISPLAY_NAME },
        { RINGTONE_COLUMN_DATA }, { RINGTONE_COLUMN_SHOT_TONE_TYPE } };
    auto queryResultSet = dataManager->Query(cmd, columns, queryPredicates, errCode);
    EXPECT_NE((queryResultSet == nullptr), true);
    shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
        make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
    auto results = make_unique<RingtoneFetchResult<RingtoneAsset>>(move(resultSet));
    // Then: 恰好命中 1 条，且投影列内容与插入值精确一致
    EXPECT_EQ(results->GetCount(), 1);
    unique_ptr<RingtoneAsset> ringtoneAsset = results->GetFirstObject();
    ASSERT_NE(ringtoneAsset, nullptr);
    EXPECT_EQ(ringtoneAsset->GetId(), static_cast<int32_t>(toneId));
    EXPECT_EQ(ringtoneAsset->GetDisplayName(), uniqueName + MTP_FORMAT_MP3);
    EXPECT_EQ(ringtoneAsset->GetPath(),
        RINGTONE_LIBRARY_PATH + RINGTONE_SLASH_CHAR + uniqueName + MTP_FORMAT_MP3);

    // 清理：删除本用例插入的记录
    auto rawRdb = g_uniStore->GetRaw();
    if (rawRdb != nullptr) {
        rawRdb->ExecuteSql("DELETE FROM " + RINGTONE_TABLE + " WHERE " + RINGTONE_COLUMN_TONE_ID +
            " = " + to_string(toneId));
    }
    RINGTONE_INFO_LOG("dataManager_Query_Test_003::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Query_Test_004, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Query_Test_004::Start");
    Uri uri(RINGTONE_PATH_URI);
    int errCode = 0;
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::QUERY);
    DataShare::DataSharePredicates queryPredicates;
    queryPredicates.EqualTo(RINGTONE_COLUMN_ALARM_TONE_TYPE, to_string(1));
    vector<string> columns = { { RINGTONE_COLUMN_TONE_ID }, { RINGTONE_COLUMN_DISPLAY_NAME },
        { RINGTONE_COLUMN_DATE_ADDED }, { RINGTONE_COLUMN_SHOT_TONE_TYPE } };
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto queryResultSet = dataManager->Query(cmd, columns, queryPredicates, errCode);
    EXPECT_NE((queryResultSet == nullptr), true);
    shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
        make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
    auto results = make_unique<RingtoneFetchResult<RingtoneAsset>>(move(resultSet));
    EXPECT_EQ(results->GetCount() == 0, true);
    cout << "query count = " << to_string(results->GetCount()) << endl;
    RINGTONE_INFO_LOG("dataManager_Query_Test_004::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Query_Test_005, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Query_Test_005::Start");
    Uri uri(RINGTONE_PATH_URI);
    int errCode = 0;
    RingtoneDataCommand cmd(uri, ERROR_RINGTONE_TABLE, RingtoneOperationType::QUERY);
    DataShare::DataSharePredicates queryPredicates;
    vector<string> columns;
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto queryResultSet = dataManager->Query(cmd, columns, queryPredicates, errCode);
    EXPECT_NE((queryResultSet == nullptr), true);
    shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
        make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
    auto results = make_unique<RingtoneFetchResult<RingtoneAsset>>(move(resultSet));
    EXPECT_EQ(results->GetCount() == 0, true);
    cout << "query count = " << to_string(results->GetCount()) << endl;
    RINGTONE_INFO_LOG("dataManager_Query_Test_005::End");
}

namespace {
// 预置一条指定振动类型的测试记录，供振动查询用例使用
void InsertVibrateTestRecord(int32_t vibrateType, const std::string &displayName)
{
    ASSERT_NE(g_uniStore, nullptr);
    Uri insertUri(VIBRATE_PATH_URI);
    NativeRdb::ValuesBucket values;
    values.PutString(VIBRATE_COLUMN_DISPLAY_NAME, displayName);
    values.PutString(VIBRATE_COLUMN_DATA, displayName);
    values.PutInt(VIBRATE_COLUMN_VIBRATE_TYPE, vibrateType);
    RingtoneDataCommand cmd(insertUri, VIBRATE_TABLE, RingtoneOperationType::INSERT);
    cmd.SetValueBucket(values);
    int64_t rowId = E_HAS_DB_ERROR;
    ASSERT_EQ(g_uniStore->Insert(cmd, rowId), E_OK);
}
} // namespace

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Query_Vibrate_Test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Query_Vibrate_Test_001::Start");
    vector<string> columns;
    Uri uri(VIBRATE_PATH_URI);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);

    auto queryCount = [&dataManager, &columns, &uri](DataShare::DataSharePredicates &predicates) {
        RingtoneDataCommand cmd(uri, VIBRATE_TABLE, RingtoneOperationType::QUERY);
        int errCodeInner = 0;
        auto queryResultSet = dataManager->Query(cmd, columns, predicates, errCodeInner);
        EXPECT_NE((queryResultSet == nullptr), true);
        shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
            make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
        auto results = make_unique<RingtoneFetchResult<VibrateAsset>>(move(resultSet));
        return results->GetCount();
    };

    // Given: 分别构造全量、"vibrate_type <> 1"、"vibrate_type = 1" 三种查询谓词
    DataShare::DataSharePredicates allPredicates;
    DataShare::DataSharePredicates nePredicates;
    nePredicates.SetWhereClause(VIBRATE_COLUMN_VIBRATE_TYPE + " <> 1");
    DataShare::DataSharePredicates eqPredicates;
    eqPredicates.EqualTo(VIBRATE_COLUMN_VIBRATE_TYPE, to_string(1));

    // And: 记录预置前的计数基线
    int allCountBefore = queryCount(allPredicates);
    int neCountBefore = queryCount(nePredicates);
    int eqCountBefore = queryCount(eqPredicates);
    EXPECT_EQ(neCountBefore, allCountBefore - eqCountBefore);

    // When: 预置一条 vibrate_type=1 与一条 vibrate_type=2 的记录，再执行三种查询
    InsertVibrateTestRecord(1, "query_vibrate_type_one");
    InsertVibrateTestRecord(2, "query_vibrate_type_two");

    int allCount = queryCount(allPredicates);
    int neCount = queryCount(nePredicates);
    int eqCount = queryCount(eqPredicates);

    // Then: 预置成功后计数精确增加 2/1/1，且"不等于1"的行数 = 总行数 - "等于1"的行数
    EXPECT_EQ(allCount, allCountBefore + 2);
    EXPECT_EQ(eqCount, eqCountBefore + 1);
    EXPECT_EQ(neCount, neCountBefore + 1);
    EXPECT_EQ(neCount, allCount - eqCount);
    cout << "all = " << to_string(allCount) << ", ne1 = " << to_string(neCount)
         << ", eq1 = " << to_string(eqCount) << endl;
    RINGTONE_INFO_LOG("dataManager_Query_Vibrate_Test_001::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Query_Vibrate_Test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Query_Vibrate_Test_002::Start");
    // Given: 预置一条 SOURCE_TYPE=TEST_VIBRATE_COLUMN_SOURCE_TYPE 的振动记录
    // 注：Query 不写 errCode 输出参数，断言统一转为对查询结果的精确内容校验
    const string uniqueName = "query_vibrate_source_type_002";
    ASSERT_NE(g_uniStore, nullptr);
    Uri insertUri(VIBRATE_PATH_URI);
    NativeRdb::ValuesBucket vibrateValues;
    vibrateValues.PutString(VIBRATE_COLUMN_DISPLAY_NAME, uniqueName);
    vibrateValues.PutString(VIBRATE_COLUMN_DATA, uniqueName);
    vibrateValues.PutInt(VIBRATE_COLUMN_VIBRATE_TYPE, TEST_VIBRATE_COLUMN_VIBRATE_TYPE);
    vibrateValues.PutInt(VIBRATE_COLUMN_SOURCE_TYPE, TEST_VIBRATE_COLUMN_SOURCE_TYPE);
    RingtoneDataCommand insertCmd(insertUri, VIBRATE_TABLE, RingtoneOperationType::INSERT);
    insertCmd.SetValueBucket(vibrateValues);
    int64_t vibrateId = E_HAS_DB_ERROR;
    ASSERT_EQ(g_uniStore->Insert(insertCmd, vibrateId), E_OK);
    ASSERT_GT(vibrateId, 0);

    // When: 按 SOURCE_TYPE 过滤，并限定插入记录的 vibrate id 排除其他数据干扰
    Uri uri(VIBRATE_PATH_URI);
    int errCode = 0;
    RingtoneDataCommand cmd(uri, VIBRATE_TABLE, RingtoneOperationType::QUERY);
    DataShare::DataSharePredicates queryPredicates;
    queryPredicates.EqualTo(VIBRATE_COLUMN_SOURCE_TYPE, to_string(TEST_VIBRATE_COLUMN_SOURCE_TYPE));
    queryPredicates.EqualTo(VIBRATE_COLUMN_VIBRATE_ID, to_string(vibrateId));
    vector<string> columns;
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto queryResultSet = dataManager->Query(cmd, columns, queryPredicates, errCode);
    EXPECT_NE((queryResultSet == nullptr), true);
    shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
        make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
    auto results = make_unique<RingtoneFetchResult<VibrateAsset>>(move(resultSet));
    // Then: 恰好命中 1 条，且结果内容与插入值精确一致
    EXPECT_EQ(results->GetCount(), 1);
    unique_ptr<VibrateAsset> vibrateAsset = results->GetFirstObject();
    ASSERT_NE(vibrateAsset, nullptr);
    EXPECT_EQ(vibrateAsset->GetSourceType(), TEST_VIBRATE_COLUMN_SOURCE_TYPE);
    EXPECT_EQ(vibrateAsset->GetDisplayName(), uniqueName);

    // 清理：删除本用例插入的记录
    auto rawRdb = g_uniStore->GetRaw();
    if (rawRdb != nullptr) {
        rawRdb->ExecuteSql("DELETE FROM " + VIBRATE_TABLE + " WHERE " + VIBRATE_COLUMN_VIBRATE_ID +
            " = " + to_string(vibrateId));
    }
    RINGTONE_INFO_LOG("dataManager_Query_Vibrate_Test_002::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Query_Vibrate_Test_003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Query_Vibrate_Test_003::Start");
    // Given: 预置一条 VIBRATE_TYPE=TEST_VIBRATE_COLUMN_VIBRATE_TYPE 的振动记录
    const string uniqueName = "query_vibrate_type_003";
    ASSERT_NE(g_uniStore, nullptr);
    Uri insertUri(VIBRATE_PATH_URI);
    NativeRdb::ValuesBucket vibrateValues;
    vibrateValues.PutString(VIBRATE_COLUMN_DISPLAY_NAME, uniqueName);
    vibrateValues.PutString(VIBRATE_COLUMN_DATA, uniqueName);
    vibrateValues.PutInt(VIBRATE_COLUMN_VIBRATE_TYPE, TEST_VIBRATE_COLUMN_VIBRATE_TYPE);
    vibrateValues.PutInt(VIBRATE_COLUMN_SOURCE_TYPE, TEST_VIBRATE_COLUMN_SOURCE_TYPE);
    RingtoneDataCommand insertCmd(insertUri, VIBRATE_TABLE, RingtoneOperationType::INSERT);
    insertCmd.SetValueBucket(vibrateValues);
    int64_t vibrateId = E_HAS_DB_ERROR;
    ASSERT_EQ(g_uniStore->Insert(insertCmd, vibrateId), E_OK);
    ASSERT_GT(vibrateId, 0);

    // When: 按 VIBRATE_TYPE 过滤并限定 vibrate id，使用列投影查询
    Uri uri(VIBRATE_PATH_URI);
    int errCode = 0;
    RingtoneDataCommand cmd(uri, VIBRATE_TABLE, RingtoneOperationType::QUERY);
    DataShare::DataSharePredicates queryPredicates;
    queryPredicates.EqualTo(VIBRATE_COLUMN_VIBRATE_TYPE, to_string(TEST_VIBRATE_COLUMN_VIBRATE_TYPE));
    queryPredicates.EqualTo(VIBRATE_COLUMN_VIBRATE_ID, to_string(vibrateId));
    vector<string> columns = { { VIBRATE_COLUMN_VIBRATE_ID }, { VIBRATE_COLUMN_DISPLAY_NAME },
        { VIBRATE_COLUMN_DATA }, { VIBRATE_COLUMN_VIBRATE_TYPE } };
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto queryResultSet = dataManager->Query(cmd, columns, queryPredicates, errCode);
    EXPECT_NE((queryResultSet == nullptr), true);
    shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
        make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
    auto results = make_unique<RingtoneFetchResult<VibrateAsset>>(move(resultSet));
    // Then: 恰好命中 1 条，且投影列内容与插入值精确一致
    EXPECT_EQ(results->GetCount(), 1);
    unique_ptr<VibrateAsset> vibrateAsset = results->GetFirstObject();
    ASSERT_NE(vibrateAsset, nullptr);
    EXPECT_EQ(vibrateAsset->GetId(), static_cast<int32_t>(vibrateId));
    EXPECT_EQ(vibrateAsset->GetVibrateType(), TEST_VIBRATE_COLUMN_VIBRATE_TYPE);
    EXPECT_EQ(vibrateAsset->GetDisplayName(), uniqueName);

    // 清理：删除本用例插入的记录
    auto rawRdb = g_uniStore->GetRaw();
    if (rawRdb != nullptr) {
        rawRdb->ExecuteSql("DELETE FROM " + VIBRATE_TABLE + " WHERE " + VIBRATE_COLUMN_VIBRATE_ID +
            " = " + to_string(vibrateId));
    }
    RINGTONE_INFO_LOG("dataManager_Query_Vibrate_Test_003::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Update_Test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Update_Test_001::Start");
    DataShare::DataSharePredicates predicates;

    DataShare::DataShareValuesBucket valuesBucketUpdate;
    valuesBucketUpdate.Put(RINGTONE_COLUMN_TONE_TYPE, 0);

    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::UPDATE);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Update(cmd, valuesBucketUpdate, predicates);
    EXPECT_EQ((retVal > 0), true);
    RINGTONE_INFO_LOG("dataManager_Update_Test_001::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Update_Test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Update_Test_002::Start");
    vector<string> updateIds;
    updateIds.push_back(to_string(1));
    DataShare::DataSharePredicates predicates;

    DataShare::DataShareValuesBucket valuesBucketUpdate;

    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::UPDATE);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Update(cmd, valuesBucketUpdate, predicates);
    EXPECT_EQ(retVal, E_INVALID_VALUES);
    RINGTONE_INFO_LOG("dataManager_Update_Test_002::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Update_Test_003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Update_Test_003::Start");
    DataShare::DataSharePredicates predicates;
    predicates.SetWhereClause(RINGTONE_COLUMN_TONE_ID + SELECT_STR);

    DataShare::DataShareValuesBucket valuesBucketUpdate;
    valuesBucketUpdate.Put(RINGTONE_COLUMN_SHOT_TONE_TYPE, 0);
    valuesBucketUpdate.Put(RINGTONE_COLUMN_SHOT_TONE_SOURCE_TYPE, 0);

    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::UPDATE);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Update(cmd, valuesBucketUpdate, predicates);
    EXPECT_EQ(retVal, E_HAS_DB_ERROR);
    RINGTONE_INFO_LOG("dataManager_Update_Test_003::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Update_Test_004, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Update_Test_004::Start");
    vector<string> updateIds;
    updateIds.push_back(to_string(1));
    DataShare::DataSharePredicates predicates;
    predicates.In(RINGTONE_COLUMN_TONE_ID, updateIds);

    DataShare::DataShareValuesBucket valuesBucketUpdate;

    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::UPDATE);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Update(cmd, valuesBucketUpdate, predicates);
    EXPECT_EQ(retVal, E_INVALID_VALUES);
    RINGTONE_INFO_LOG("dataManager_Update_Test_004::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Update_Test_005, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Update_Test_005::Start");
    vector<string> updateIds;
    updateIds.push_back(to_string(1));
    DataShare::DataSharePredicates predicates;
    predicates.In(RINGTONE_COLUMN_TONE_ID, updateIds);

    DataShare::DataShareValuesBucket valuesBucketUpdate;
    valuesBucketUpdate.Put(RINGTONE_COLUMN_SHOT_TONE_TYPE, 0);
    valuesBucketUpdate.Put(RINGTONE_COLUMN_SHOT_TONE_SOURCE_TYPE, 0);

    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, ERROR_RINGTONE_TABLE, RingtoneOperationType::UPDATE);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Update(cmd, valuesBucketUpdate, predicates);
    EXPECT_EQ(retVal, E_HAS_DB_ERROR);
    RINGTONE_INFO_LOG("dataManager_Update_Test_005::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_OpenFile_Test_001, TestSize.Level0)
{
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DATA,
        static_cast<string>(RINGTONE_LIBRARY_PATH + RINGTONE_SLASH_CHAR +
        TEST_INSERT_RINGTONE_LIBRARY + to_string(1) + MTP_FORMAT_MP3));
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_TONE_TYPE, static_cast<int>(TEST_RINGTONE_COLUMN_TONE_TYPE));
    valuesBucket.Put(RINGTONE_COLUMN_MIME_TYPE, MP3);
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    EXPECT_EQ((retVal > 0), true);

    int errCode = 0;
    RingtoneDataCommand cmdQuery(uri, RINGTONE_TABLE, RingtoneOperationType::QUERY);
    DataShare::DataSharePredicates queryPredicates;
    queryPredicates.EqualTo(RINGTONE_COLUMN_MIME_TYPE, MP3);
    vector<string> columns = { { RINGTONE_COLUMN_TONE_ID }, { RINGTONE_COLUMN_DATA } };
    auto queryResultSet = dataManager->Query(cmdQuery, columns, queryPredicates, errCode);
    EXPECT_NE((queryResultSet == nullptr), true);
    shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
        make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
    auto results = make_unique<RingtoneFetchResult<RingtoneAsset>>(move(resultSet));
    cout << "query count = " << to_string(results->GetCount()) << endl;

    unique_ptr<RingtoneAsset> ringtoneAsset = results->GetFirstObject();
    if (ringtoneAsset != nullptr && ringtoneAsset->GetPath() != RINGTONE_DEFAULT_STR) {
        string uriStr = RINGTONE_PATH_URI + RINGTONE_SLASH_CHAR + to_string(ringtoneAsset->GetId());
        Uri ofUri(uriStr);
        RingtoneDataCommand cmdOpen(ofUri, RINGTONE_TABLE, RingtoneOperationType::OPEN);
        auto fd = dataManager->OpenFile(cmdOpen, RINGTONE_FILEMODE_READWRITE);
        EXPECT_GE(fd, 0);
        cout << "OpenFile fd = " << fd << endl;
        if (fd >= 0) {
            close(fd);
        }
    }
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_OpenFile_Test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_002::Start");
    // Given: 非铃声表名（走 OpenVibrateFile 分支）且 id 在库中不存在的 URI
    string uriStr = VIBRATE_PATH_URI + RINGTONE_SLASH_CHAR + to_string(999999999);
    Uri ofUri(uriStr);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    // When: 以 ERROR_RINGTONE_TABLE 打开，路由至 OpenVibrateFile，id 查不到资产
    RingtoneDataCommand cmd(ofUri, ERROR_RINGTONE_TABLE, RingtoneOperationType::OPEN);
    auto fd = dataManager->OpenFile(cmd, RINGTONE_FILEMODE_READWRITE);
    // Then: 资产不存在，返回确定的错误码 E_INVALID_VALUES
    EXPECT_EQ(fd, E_INVALID_VALUES);
    cout << "OpenFile fd = " << fd << endl;
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_002::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_OpenFile_Test_003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_003::Start");
    // Given: 仅含路径分隔符的 URI，无法解析出有效 tone id
    string uriStr = RINGTONE_PATH_URI + RINGTONE_SLASH_CHAR;
    Uri ofUri(uriStr);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    // When: 打开文件
    RingtoneDataCommand cmd(ofUri, RINGTONE_TABLE, RingtoneOperationType::OPEN);
    auto fd = dataManager->OpenFile(cmd, RINGTONE_FILEMODE_READWRITE);
    // Then: id 解析失败，返回确定的错误码 E_INVALID_VALUES
    EXPECT_EQ(fd, E_INVALID_VALUES);
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_003::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_OpenFile_Test_004, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_004::Start");
    // Given: 空字符串构造的 URI，GetPathSegments 为空
    string uriStr;
    Uri ofUri(uriStr);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    // When: 打开文件
    RingtoneDataCommand cmd(ofUri, RINGTONE_TABLE, RingtoneOperationType::OPEN);
    auto fd = dataManager->OpenFile(cmd, RINGTONE_FILEMODE_READWRITE);
    // Then: 段数校验失败，返回确定的错误码 E_INVALID_VALUES
    EXPECT_EQ(fd, E_INVALID_VALUES);
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_004::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_OpenFile_Test_005, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_005::Start");
    // Given: id 段为非数字的 URI，IsNumber 校验失败（区别于 004 的空 URI 分支）
    Uri ofUri(RINGTONE_PATH_URI + RINGTONE_SLASH_CHAR + "not_a_number");
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    // When: 打开文件
    RingtoneDataCommand cmd(ofUri, RINGTONE_TABLE, RingtoneOperationType::OPEN);
    auto fd = dataManager->OpenFile(cmd, RINGTONE_FILEMODE_READWRITE);
    // Then: id 解析失败，返回确定的错误码 E_INVALID_VALUES
    EXPECT_EQ(fd, E_INVALID_VALUES);
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_005::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_OpenFile_Test_006, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_006::Start");
    // Given: 预置真实存在的振动文件与对应 VIBRATE 表记录（真机预置记录路径不可控，自建数据保证 PathToRealPath 成功）
    const string vibrateDir = "/data/local/tmp/ringtone_data_manager_test";
    const string vibrateFile = vibrateDir + "/openfile_vibrate_test_006.json";
    system(("mkdir -p " + vibrateDir).c_str());
    std::ofstream ofs(vibrateFile);
    ofs << "fake vibrate content" << std::endl;
    ofs.close();
    ASSERT_NE(g_uniStore, nullptr);
    Uri insertUri(VIBRATE_PATH_URI);
    NativeRdb::ValuesBucket vibrateValues;
    vibrateValues.PutString(VIBRATE_COLUMN_DISPLAY_NAME, "openfile_vibrate_test_006");
    vibrateValues.PutString(VIBRATE_COLUMN_DATA, vibrateFile);
    vibrateValues.PutInt(VIBRATE_COLUMN_VIBRATE_TYPE, TEST_VIBRATE_COLUMN_VIBRATE_TYPE);
    RingtoneDataCommand insertCmd(insertUri, VIBRATE_TABLE, RingtoneOperationType::INSERT);
    insertCmd.SetValueBucket(vibrateValues);
    int64_t rowId = E_HAS_DB_ERROR;
    ASSERT_EQ(g_uniStore->Insert(insertCmd, rowId), E_OK);
    // When: 按记录 id 打开振动文件
    Uri ofUri(VIBRATE_PATH_URI + RINGTONE_SLASH_CHAR + to_string(rowId));
    RingtoneDataCommand cmdOpen(ofUri, VIBRATE_TABLE, RingtoneOperationType::OPEN);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    auto fd = dataManager->OpenFile(cmdOpen, RINGTONE_FILEMODE_READONLY);
    // Given 阶段前置：OpenFile 返回可用描述符（精确内容校验见下）
    ASSERT_GE(fd, 0);
    // Then: 通过返回的 fd 读回内容，与预置文件内容精确一致（验证打开的正是目标振动文件）
    const string expectedContent = "fake vibrate content\n";
    char buf[64] = {0};
    ssize_t readBytes = read(fd, buf, sizeof(buf) - 1);
    EXPECT_EQ(readBytes, static_cast<ssize_t>(expectedContent.size()));
    buf[readBytes > 0 ? readBytes : 0] = '\0';
    EXPECT_EQ(string(buf), expectedContent);
    close(fd);
    // 清理：删除本用例插入的记录与预置文件
    auto rawRdb = g_uniStore->GetRaw();
    if (rawRdb != nullptr) {
        rawRdb->ExecuteSql("DELETE FROM " + VIBRATE_TABLE + " WHERE " + VIBRATE_COLUMN_VIBRATE_ID +
            " = " + to_string(rowId));
    }
    RingtoneFileUtils::DeleteFile(vibrateFile);
    RINGTONE_INFO_LOG("dataManager_OpenFile_Test_006::End");
}
  
HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Delete_Test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Delete_Test_001::Start");
    // Given: 预置一条自建铃声记录（Insert 会同时创建实体文件）
    const string uniqueName = "delete_test_001";
    const string filePath = RINGTONE_LIBRARY_PATH + RINGTONE_SLASH_CHAR + uniqueName + MTP_FORMAT_OGG;
    Uri insertUri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DATA, static_cast<string>(filePath));
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_DISPLAY_NAME, uniqueName + MTP_FORMAT_OGG);
    valuesBucket.Put(RINGTONE_COLUMN_TITLE, uniqueName);
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    RingtoneDataCommand insertCmd(insertUri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    int64_t toneId = dataManager->Insert(insertCmd, valuesBucket);
    ASSERT_GT(toneId, 0);
    ASSERT_TRUE(RingtoneFileUtils::IsFileExists(filePath));

    // When: 按插入记录的 tone id 精确删除（禁止空谓词，避免清空真实铃声库及其预置文件）
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataSharePredicates predicates;
    predicates.SetWhereClause(RINGTONE_COLUMN_TONE_ID + " = ? ");
    predicates.SetWhereArgs({ to_string(toneId) });
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::DELETE);
    auto retVal = dataManager->Delete(cmd, predicates);

    // Then: 精确删除 1 行，且记录对应的实体文件被一并删除
    EXPECT_EQ(retVal, 1);
    EXPECT_FALSE(RingtoneFileUtils::IsFileExists(filePath));
    RINGTONE_INFO_LOG("dataManager_Delete_Test_001::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Delete_Test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Delete_Test_002::Start");
    Uri uri(RINGTONE_PATH_URI);
    // 使用不存在的 id 范围，避免命中真实铃声库中的预置记录（id 1 等）并删除其实体文件
    const int32_t deleteId = -1; // delete id
    DataShare::DataSharePredicates predicates;
    predicates.SetWhereClause(RINGTONE_COLUMN_TONE_ID + SELECT_STR);
    predicates.SetWhereArgs({ to_string(deleteId) });
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::DELETE);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Delete(cmd, predicates);
    // Then: 无命中记录，删除失败
    EXPECT_EQ(retVal, E_HAS_DB_ERROR);
    RINGTONE_INFO_LOG("dataManager_Delete_Test_002::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Delete_Test_003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Delete_Test_003::Start");
    Uri uri(RINGTONE_PATH_URI);
    const int32_t deleteId = 7; // delete id
    DataShare::DataSharePredicates predicates;
    predicates.SetWhereArgs({ to_string(deleteId) });
    RingtoneDataCommand cmd(uri, ERROR_RINGTONE_TABLE, RingtoneOperationType::DELETE);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Delete(cmd, predicates);
    EXPECT_EQ(retVal, E_HAS_DB_ERROR);
    RINGTONE_INFO_LOG("dataManager_Delete_Test_003::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Delete_Test_004, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Delete_Test_004::Start");
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataSharePredicates predicates;
    predicates.SetWhereClause(RINGTONE_COLUMN_TONE_ID + SELECT_STR);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::DELETE);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Delete(cmd, predicates);
    EXPECT_EQ(retVal, E_HAS_DB_ERROR);
    RINGTONE_INFO_LOG("dataManager_Delete_Test_004::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Delete_Test_005, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Delete_Test_005::Start");
    Uri uri(RINGTONE_PATH_URI);
    int32_t deleteId = -1;
    DataShare::DataSharePredicates predicates;
    predicates.SetWhereClause(RINGTONE_COLUMN_TONE_ID + SELECT_STR);
    predicates.SetWhereArgs({ to_string(deleteId) });
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::DELETE);
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    auto retVal = dataManager->Delete(cmd, predicates);
    EXPECT_EQ(retVal, E_HAS_DB_ERROR);
    RINGTONE_INFO_LOG("dataManager_Delete_Test_005::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Delete_Test_006, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Delete_Test_006::Start");
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataSharePredicates predicates;
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::DELETE);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    dataManager->ClearRingtoneDataMgr();
    dataManager->refCnt_ = 0;
    auto retVal = dataManager->Delete(cmd, predicates);
    EXPECT_EQ(retVal, E_FAIL);
    RINGTONE_INFO_LOG("dataManager_Delete_Test_006::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Delete_Test_007, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Delete_Test_007::Start");
    Uri uri(SIMCARD_SETTING_PATH_URI);
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    ASSERT_NE(abilityContextImpl, nullptr);
    abilityContextImpl->SetStageContext(stageContext);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    auto result = dataManager->Init(abilityContextImpl);
    EXPECT_EQ(result, E_OK);
    DataShare::DataSharePredicates predicates;
    RingtoneDataCommand cmd(uri, SIMCARD_SETTING_TABLE, RingtoneOperationType::DELETE);
    auto retVal = dataManager->Delete(cmd, predicates);
    EXPECT_TRUE(retVal > 0);
    RINGTONE_INFO_LOG("dataManager_Delete_Test_007::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_GetOwner_Test_001, TestSize.Level0)
{
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    shared_ptr<RingtoneDataShareExtension> datashareExternsion =  nullptr;
    dataManager->SetOwner(datashareExternsion);
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    auto result = RingtoneDataManager::GetInstance()->Init(abilityContextImpl);
    EXPECT_EQ(result, E_OK);
    dataManager->ClearRingtoneDataMgr();
    auto ret = dataManager->GetOwner();
    EXPECT_EQ(ret, nullptr);
}
HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Insert_Video_Test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Insert_Video_Test_001::Start");
    // Given: 视频铃声记录（media_type = VIDEO），数据文件位于铃声目录下
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DATA, static_cast<string>(RINGTONE_LIBRARY_PATH + RINGTONE_SLASH_CHAR +
        "test_insert_video_library" + to_string(0) + MTP_FORMAT_MP4));
    valuesBucket.Put(RINGTONE_COLUMN_SIZE, static_cast<int64_t>(TEST_RINGTONE_COLUMN_SIZE));
    valuesBucket.Put(RINGTONE_COLUMN_DISPLAY_NAME, static_cast<string>("video_test") + MTP_FORMAT_MP4);
    valuesBucket.Put(RINGTONE_COLUMN_TITLE, static_cast<string>("video_test"));
    valuesBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_VIDEO));
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    // When: 插入视频铃声（内部经过 CheckVideoRingtoneSize 校验空间与数量上限）
    auto retVal = dataManager->Insert(cmd, valuesBucket);
    // Then: 未达上限时插入成功，返回行 id
    EXPECT_EQ((retVal > 0), true);
    // Then: 数据库中可查询到该视频铃声记录
    int errCode = 0;
    RingtoneDataCommand cmdQuery(uri, RINGTONE_TABLE, RingtoneOperationType::QUERY);
    DataShare::DataSharePredicates queryPredicates;
    queryPredicates.EqualTo(RINGTONE_COLUMN_DISPLAY_NAME, "video_test.mp4");
    vector<string> columns = { { RINGTONE_COLUMN_TONE_ID }, { RINGTONE_COLUMN_MEDIA_TYPE } };
    auto queryResultSet = dataManager->Query(cmdQuery, columns, queryPredicates, errCode);
    ASSERT_NE(queryResultSet, nullptr);
    shared_ptr<AbilityRuntime::DataShareResultSet> resultSet =
        make_shared<AbilityRuntime::DataShareResultSet>(queryResultSet);
    auto results = make_unique<RingtoneFetchResult<RingtoneAsset>>(move(resultSet));
    EXPECT_EQ(results->GetCount(), 1);
    // 清理: 删除本用例插入的视频铃声记录, 保证重复执行不累积残留数据
    ASSERT_NE(g_uniStore, nullptr);
    auto rawRdb = g_uniStore->GetRaw();
    ASSERT_NE(rawRdb, nullptr);
    EXPECT_EQ(rawRdb->ExecuteSql("DELETE FROM " + RINGTONE_TABLE + " WHERE " +
        RINGTONE_COLUMN_DISPLAY_NAME + " = 'video_test.mp4'"), NativeRdb::E_OK);
    RINGTONE_INFO_LOG("dataManager_Insert_Video_Test_001::retVal = %{public}d. End", retVal);
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_CheckVideoRingtoneSize_Test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_CheckVideoRingtoneSize_Test_002::Start");
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    // Given: 空 ValuesBucket
    Uri uri(RINGTONE_PATH_URI);
    DataShare::DataShareValuesBucket emptyBucket;
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    // When: value 为空
    auto retVal = dataManager->CheckVideoRingtoneSize(cmd, emptyBucket);
    // Then: 返回 E_INVALID_VALUES
    EXPECT_EQ(retVal, E_INVALID_VALUES);
    // Given: 非铃声表（VIBRATE 表）的命令，value 含任意字段
    DataShare::DataShareValuesBucket valuesBucket;
    valuesBucket.Put(RINGTONE_COLUMN_DISPLAY_NAME, static_cast<string>(RAINNING));
    Uri vibrateUri(VIBRATE_PATH_URI);
    RingtoneDataCommand vibrateCmd(vibrateUri, VIBRATE_TABLE, RingtoneOperationType::INSERT);
    // When: 目标表不是铃声表
    retVal = dataManager->CheckVideoRingtoneSize(vibrateCmd, valuesBucket);
    // Then: 无需校验，直接返回 E_OK
    EXPECT_EQ(retVal, E_OK);
    // When: 铃声表但未设置 media_type 字段
    retVal = dataManager->CheckVideoRingtoneSize(cmd, valuesBucket);
    // Then: 字段缺失，返回 E_INVALID_VALUES
    EXPECT_EQ(retVal, E_INVALID_VALUES);
    // Given: audio 媒体类型 / 非法媒体类型
    DataShare::DataShareValuesBucket audioBucket;
    audioBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    retVal = dataManager->CheckVideoRingtoneSize(cmd, audioBucket);
    EXPECT_EQ(retVal, E_OK);
    DataShare::DataShareValuesBucket invalidBucket;
    invalidBucket.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(99));
    retVal = dataManager->CheckVideoRingtoneSize(cmd, invalidBucket);
    EXPECT_EQ(retVal, E_INVALID_VALUES);
    RINGTONE_INFO_LOG("dataManager_CheckVideoRingtoneSize_Test_002::End");
}

HWTEST_F(RingtoneDataManagerUnitTest, dataManager_Update_isUpdateSimCard_Test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("dataManager_Update_isUpdateSimCard_Test_001::Start");
    // Given: whereClause 为 isUpdateSimCard 的更新谓词（触发 CheckSimCard 分支）
    DataShare::DataSharePredicates predicates;
    predicates.SetWhereClause("isUpdateSimCard");
    DataShare::DataShareValuesBucket valuesBucketUpdate;
    valuesBucketUpdate.Put(RINGTONE_COLUMN_SHOT_TONE_TYPE, static_cast<int>(0));
    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::UPDATE);
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    // When: 执行 isUpdateSimCard 更新
    auto retVal = dataManager->Update(cmd, valuesBucketUpdate, predicates);
    // Then: 该分支完成卡状态检查后直接返回 E_OK，不执行数据更新
    EXPECT_EQ(retVal, E_OK);
    RINGTONE_INFO_LOG("dataManager_Update_isUpdateSimCard_Test_001::retVal = %{public}d. End", retVal);
}
} // namespace Media
} // namespace OHOS
