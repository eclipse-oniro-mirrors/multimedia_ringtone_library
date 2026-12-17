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

#include "ringtone_datashare_extension_test.h"

#include <fstream>
#include <unistd.h>

#include "ability_context_impl.h"
#include "ability_handler.h"
#include "ability_info.h"
#include "datashare_ext_ability.h"
#include "dfx_const.h"
#include "get_self_permissions.h"
#include "ohos_application.h"
#include "preferences_helper.h"
#define private public
#include "ringtone_data_manager.h"
#include "ringtone_datashare_stub_impl.h"
#undef private
#include "ringtone_db_const.h"
#include "ringtone_errno.h"
#include "ringtone_file_utils.h"
#include "ringtone_rdbstore.h"
#include "ringtone_type.h"
#include "runtime.h"


using namespace std;
using namespace OHOS;
using namespace testing::ext;

namespace OHOS {
namespace Media {

static const char RINGTONE_RDB_SCANNER_FLAG_KEY[] = "RDBInitScanner";
static const int RINGTONE_RDB_SCANNER_FLAG_KEY_TRUE = 1;
static const int RINGTONE_RDB_SCANNER_FLAG_KEY_FALSE = 0;

namespace {
const std::string EXTENSION_TEST_TMP_DIR = "/data/local/tmp/ringtone_datashare_extension_test";

// 测试前置：初始化 RingtoneDataManager（先重置引用计数，确保 Init 后 refCnt_>=1，
// 否则前序用例遗留的负引用计数会使 Insert 的已初始化检查返回 E_FAIL）
void InitDataManagerForExtensionTest()
{
    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    dataManager->refCnt_ = 0;
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    ASSERT_NE(abilityContextImpl, nullptr);
    abilityContextImpl->SetStageContext(stageContext);
    EXPECT_EQ(dataManager->Init(abilityContextImpl), E_OK);
}

// 预置铃声目录（不预创建实体文件：Insert 链路的 CreateFile 对已存在文件返回 E_FILE_EXIST，
// 实体文件由 Insert 创建；仅清理残留文件保证用例可重复执行）
void PrepareRingtoneFile(const std::string &filePath)
{
    system(("mkdir -p " + EXTENSION_TEST_TMP_DIR).c_str());
    unlink(filePath.c_str());
}
} // namespace

void RingtoneDataShareExtensionTest::SetUpTestCase()
{
    vector<string> perms;
    perms.push_back("ohos.permission.WRITE_RINGTONE");

    uint64_t tokenId = 0;
    RingtonePermissionUtilsUnitTest::SetAccessTokenPermission("RingtoneDataManagerUnitTest", perms, tokenId);
    ASSERT_TRUE(tokenId != 0);
}
void RingtoneDataShareExtensionTest::TearDownTestCase() {}

// SetUp:Execute before each test case
void RingtoneDataShareExtensionTest::SetUp() {}

void RingtoneDataShareExtensionTest::TearDown() {}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_OnConnect_test_001, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    AbilityRuntime::DataShareExtAbility::Create(runtime);
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    ASSERT_TRUE(mediaDataShare != nullptr);

    std::shared_ptr<AppExecFwk::AbilityLocalRecord> record = nullptr;
    const std::shared_ptr<AppExecFwk::OHOSApplication> application = nullptr;
    std::shared_ptr<AppExecFwk::AbilityHandler> handler = nullptr;
    const sptr<IRemoteObject> token = nullptr;
    mediaDataShare->Init(record, application, handler, token);

    std::shared_ptr<AbilityRuntime::AbilityInfo> info = std::make_shared<AbilityRuntime::AbilityInfo>();
    info->name = "start";
    napi_env env = nullptr;
    shared_ptr<DataShare::RingtoneDataShareExtension> extension(mediaDataShare);
    sptr<DataShare::RingtoneDataShareStubImpl> remoteObject =
        new DataShare::RingtoneDataShareStubImpl(extension, env);
    auto recordTwo = std::make_shared<AppExecFwk::AbilityLocalRecord>(info, token, nullptr, 0);
    mediaDataShare->Init(recordTwo, application, handler, token);
    std::shared_ptr<AppExecFwk::OHOSApplication> applicationTwo = std::make_shared<AppExecFwk::OHOSApplication>();
    mediaDataShare->Init(recordTwo, applicationTwo, handler, token);
    std::shared_ptr<AbilityRuntime::EventRunner> runner = nullptr;
    std::shared_ptr<AppExecFwk::AbilityHandler> handlerTwo = make_shared<AppExecFwk::AbilityHandler>(runner);
    mediaDataShare->Init(recordTwo, applicationTwo, handlerTwo, token);
    const sptr<IRemoteObject> tokenTwo = remoteObject->AsObject();
    mediaDataShare->Init(recordTwo, applicationTwo, handlerTwo, tokenTwo);
    AAFwk::Want want;
    auto ret = mediaDataShare->OnConnect(want);
    EXPECT_EQ((ret != nullptr), true);
    mediaDataShare->OnStart(want);
    mediaDataShare->OnStop();
    ret = mediaDataShare->OnConnect(want);
    EXPECT_EQ((ret != nullptr), true);
    // Then: 远端对象持有本 extension（GetOwner 业务行为验证，非仅非空断言）
    EXPECT_EQ(remoteObject->GetOwner(), extension);
    // Then: 分布式场景不支持，want 携带 deviceId 时 OnConnect 返回 nullptr
    AAFwk::Want distributedWant;
    distributedWant.SetDeviceId("remote_device");
    EXPECT_EQ(mediaDataShare->OnConnect(distributedWant), nullptr);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_Update_test_001, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    EXPECT_EQ(mediaDataShare != nullptr, true);

    Uri uri(RINGTONE_PATH_URI);
    const AbilityRuntime::DataSharePredicates predicates;
    AbilityRuntime::DataShareValuesBucket values;
    auto ret = mediaDataShare->Update(uri, predicates, values);
    EXPECT_EQ(ret, E_COMMON_START);

    Uri uriError(RINGTONE_URI);
    ret = mediaDataShare->Update(uriError, predicates, values);
    EXPECT_EQ(ret, E_INVALID_URI);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_Query_test_001, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    EXPECT_EQ(mediaDataShare != nullptr, true);

    Uri uri(RINGTONE_PATH_URI);
    vector<string> columns;
    const AbilityRuntime::DataSharePredicates predicates;
    AbilityRuntime::DatashareBusinessError businessError;
    auto ret = mediaDataShare->Query(uri, predicates, columns, businessError);
    EXPECT_EQ(ret, nullptr);

    Uri uriError(RINGTONE_URI);
    ret = mediaDataShare->Query(uriError, predicates, columns, businessError);
    EXPECT_EQ(ret, nullptr);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_Query_test_002, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    EXPECT_EQ(mediaDataShare != nullptr, true);
    string uriTest = RINGTONE_PATH_URI + "\r\n";
    Uri uri(uriTest);
    vector<string> columns;
    const AbilityRuntime::DataSharePredicates predicates;
    AbilityRuntime::DatashareBusinessError businessError;
    auto ret = mediaDataShare->Query(uri, predicates, columns, businessError);
    EXPECT_EQ(ret, nullptr);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_Query_test_003, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    EXPECT_EQ(mediaDataShare != nullptr, true);
    string uriTest = RINGTONE_URI_PROXY_STRING + RINGTONE_PATH_URI;
    Uri uri(uriTest);
    vector<string> columns;
    const AbilityRuntime::DataSharePredicates predicates;
    AbilityRuntime::DatashareBusinessError businessError;
    auto ret = mediaDataShare->Query(uri, predicates, columns, businessError);
    EXPECT_EQ(ret, nullptr);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_Query_Vibrate_test_001, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    EXPECT_EQ(mediaDataShare != nullptr, true);

    Uri uri(VIBRATE_PATH_URI);
    vector<string> columns;
    const AbilityRuntime::DataSharePredicates predicates;
    AbilityRuntime::DatashareBusinessError businessError;
    auto ret = mediaDataShare->Query(uri, predicates, columns, businessError);
    EXPECT_EQ(ret, nullptr);

    Uri uriError(VIBRATE_URI_PATH);
    ret = mediaDataShare->Query(uriError, predicates, columns, businessError);
    EXPECT_EQ(ret, nullptr);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_DumpDataShareValueBucket_test_001, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    EXPECT_EQ(mediaDataShare != nullptr, true);
    // 预置：初始化 DataManager（Insert 前置条件，否则返回 E_FAIL）
    InitDataManagerForExtensionTest();

    // 值桶仅使用 ToneFiles 合法列（非法列名会透传到 RDB 导致插入失败），覆盖多类型值 Dump
    const int64_t addedTime = 1559276453;
    const std::string testFile = EXTENSION_TEST_TMP_DIR + "/dump_values_bucket_test_001.mp3";
    PrepareRingtoneFile(testFile);
    AbilityRuntime::DataShareValuesBucket value;
    value.Put(RINGTONE_COLUMN_DATA, testFile);
    value.Put(RINGTONE_COLUMN_DISPLAY_NAME, std::string("dump_values_bucket_test_001.mp3"));
    value.Put(RINGTONE_COLUMN_DATE_ADDED, static_cast<int64_t>(addedTime));
    value.Put(RINGTONE_COLUMN_MIME_TYPE, static_cast<std::string>(RINGTONE_CONTAINER_TYPE_OGG));
    value.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    // DumpDataShareValueBucket为无返回值的日志打印函数，通过上层调用Insert覆盖该路径并断言业务结果
    Uri uri(RINGTONE_PATH_URI);
    int64_t rowId = mediaDataShare->Insert(uri, value);
    ASSERT_GE(rowId, 0);
    // Then: 按 Insert 返回的 toneId 回查记录，Dump 的各类字段值应精确落库
    auto uniStore = RingtoneRdbStore::GetInstance();
    ASSERT_NE(uniStore, nullptr);
    auto rawRdb = uniStore->GetRaw();
    ASSERT_NE(rawRdb, nullptr);
    auto resultSet = rawRdb->QuerySql("SELECT " + RINGTONE_COLUMN_DATA + ", " + RINGTONE_COLUMN_DISPLAY_NAME +
        ", " + RINGTONE_COLUMN_DATE_ADDED + ", " + RINGTONE_COLUMN_MIME_TYPE + " FROM " + RINGTONE_TABLE +
        " WHERE " + RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(rowId));
    ASSERT_NE(resultSet, nullptr);
    ASSERT_EQ(resultSet->GoToFirstRow(), E_OK);
    std::string readBack;
    EXPECT_EQ(resultSet->GetString(0, readBack), E_OK);
    EXPECT_EQ(readBack, testFile);
    EXPECT_EQ(resultSet->GetString(1, readBack), E_OK);
    EXPECT_EQ(readBack, "dump_values_bucket_test_001.mp3");
    int64_t readBackTime = 0;
    EXPECT_EQ(resultSet->GetLong(2, readBackTime), E_OK);
    EXPECT_EQ(readBackTime, addedTime);
    EXPECT_EQ(resultSet->GetString(3, readBack), E_OK);
    EXPECT_EQ(readBack, RINGTONE_CONTAINER_TYPE_OGG);
    resultSet->Close();
    // Then: Insert 链路已创建实体文件
    EXPECT_EQ(access(testFile.c_str(), F_OK), 0);
    // 清理：删除本用例插入的记录，Delete 返回受影响行数，精确断言删除了 1 行
    AbilityRuntime::DataSharePredicates predicates;
    predicates.SetWhereClause(RINGTONE_COLUMN_TONE_ID + " = ? ");
    predicates.SetWhereArgs({std::to_string(rowId)});
    EXPECT_EQ(mediaDataShare->Delete(uri, predicates), 1);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_IdExists_test_001, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    EXPECT_NE(mediaDataShare, nullptr);

    std::string ids = "";
    int32_t id = 100;
    bool ret = mediaDataShare->IdExists(ids, id);
    EXPECT_FALSE(ret);

    ids = "101";
    id = 100;
    ret = mediaDataShare->IdExists(ids, id);
    EXPECT_FALSE(ret);

    ids = "100 101";
    id = 10;
    ret = mediaDataShare->IdExists(ids, id);
    EXPECT_FALSE(ret);

    ids = "110 210";
    id = 10;
    ret = mediaDataShare->IdExists(ids, id);
    EXPECT_FALSE(ret);

    ids = "100 101";
    id = 100;
    ret = mediaDataShare->IdExists(ids, id);
    EXPECT_TRUE(ret);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_IdExists_test_002, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    EXPECT_NE(mediaDataShare, nullptr);

    std::string ids = "100 101";
    int32_t id = 101;
    bool ret = mediaDataShare->IdExists(ids, id);
    EXPECT_TRUE(ret);

    ids = "100 101 102";
    id = 102;
    ret = mediaDataShare->IdExists(ids, id);
    EXPECT_TRUE(ret);

    ids = "100 101 102";
    id = 101;
    ret = mediaDataShare->IdExists(ids, id);
    EXPECT_TRUE(ret);

    ids = "100 101 102";
    id = 100;
    ret = mediaDataShare->IdExists(ids, id);
    EXPECT_TRUE(ret);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_GetUserId_test_001, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    EXPECT_NE(mediaDataShare, nullptr);

    mediaDataShare->OnStop();
    mediaDataShare->RingtoneScanner();
    // Then: GetUserId 返回当前活跃系统帐号 ID，设备上存在活跃帐号时应为正值
    int32_t userId = mediaDataShare->GetUserId();
    EXPECT_GT(userId, 0);
    // Then: 当前用户已注册（首次 CheckCurrentUser 追加注册后再次检查应命中）
    auto ret1 = mediaDataShare->CheckCurrentUser();
    EXPECT_EQ(ret1, true);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_CheckRingtoneDbDefaultSettings_test_001, TestSize.Level0)
{
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    ASSERT_NE(mediaDataShare, nullptr);
    int errCode = 0;
    shared_ptr<NativePreferences::Preferences> prefs =
        NativePreferences::PreferencesHelper::GetPreferences(COMMON_XML_EL1, errCode);
    ASSERT_NE(prefs, nullptr);
    prefs->PutInt(RINGTONE_RDB_SCANNER_FLAG_KEY, RINGTONE_RDB_SCANNER_FLAG_KEY_FALSE);
    prefs->FlushSync();

    auto dataManager = RingtoneDataManager::GetInstance();
    ASSERT_NE(dataManager, nullptr);
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    ASSERT_NE(abilityContextImpl, nullptr);
    abilityContextImpl->SetStageContext(stageContext);
    auto result = dataManager->Init(abilityContextImpl);
    EXPECT_EQ(result, E_OK);
    shared_ptr<RingtoneUnistore> uniStore = RingtoneRdbStore::GetInstance();
    ASSERT_NE(uniStore, nullptr);
    auto rawRdb = uniStore->GetRaw();
    ASSERT_NE(rawRdb, nullptr);
    NativeRdb::ValuesBucket values;
    values.PutString(PRELOAD_CONFIG_COLUMN_DISPLAY_NAME, "Harmony.ogg");
    values.PutInt(PRELOAD_CONFIG_COLUMN_TONE_ID, 1);
    NativeRdb::AbsRdbPredicates absRdbPredicates(PRELOAD_CONFIG_TABLE);
    absRdbPredicates.EqualTo(PRELOAD_CONFIG_COLUMN_RING_TONE_TYPE, "1");

    int32_t changedRows = 0;
    int32_t updateResult = rawRdb->Update(changedRows, values, absRdbPredicates);
    EXPECT_EQ(updateResult == E_OK && changedRows >= 0, true);

    mediaDataShare->CheckRingtoneDbDefaultSettings();
    int isScanner = prefs->GetInt(RINGTONE_RDB_SCANNER_FLAG_KEY, RINGTONE_RDB_SCANNER_FLAG_KEY_FALSE);
    EXPECT_EQ(isScanner, RINGTONE_RDB_SCANNER_FLAG_KEY_TRUE);
}
HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_Delete_test_001, TestSize.Level0)
{
    // Given: 初始化 DataManager，预置实体文件与对应铃声记录
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    ASSERT_NE(mediaDataShare, nullptr);
    InitDataManagerForExtensionTest();
    const std::string testFile = EXTENSION_TEST_TMP_DIR + "/delete_test_001.mp3";
    PrepareRingtoneFile(testFile);
    Uri uri(RINGTONE_PATH_URI);
    AbilityRuntime::DataShareValuesBucket values;
    values.Put(RINGTONE_COLUMN_DATA, testFile);
    values.Put(RINGTONE_COLUMN_DISPLAY_NAME, std::string("delete_test_001.mp3"));
    // RINGTONE 表插入必须携带合法 media_type，否则被 CheckVideoRingtoneSize 拦截
    values.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    int64_t rowId = mediaDataShare->Insert(uri, values);
    ASSERT_GE(rowId, 0);
    // When: 按条件删除该记录（DeleteFile 分支会先删除实体文件）
    AbilityRuntime::DataSharePredicates predicates;
    predicates.SetWhereClause(RINGTONE_COLUMN_TONE_ID + " = ? ");
    predicates.SetWhereArgs({std::to_string(rowId)});
    int32_t ret = mediaDataShare->Delete(uri, predicates);
    // Then: 删除行数为 1，记录与实体文件均被删除
    EXPECT_EQ(ret, 1);
    auto uniStore = RingtoneRdbStore::GetInstance();
    ASSERT_NE(uniStore, nullptr);
    auto rawRdb = uniStore->GetRaw();
    ASSERT_NE(rawRdb, nullptr);
    auto resultSet = rawRdb->QuerySql("SELECT COUNT(*) FROM " + RINGTONE_TABLE + " WHERE " +
        RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(rowId));
    ASSERT_NE(resultSet, nullptr);
    EXPECT_EQ(resultSet->GoToFirstRow(), E_OK);
    int count = 0;
    resultSet->GetInt(0, count);
    resultSet->Close();
    EXPECT_EQ(count, 0);
    EXPECT_NE(access(testFile.c_str(), F_OK), 0);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_Delete_test_002, TestSize.Level0)
{
    // Given: Haptic2Tone 表不支持删除，非法 URI 无对应表
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    ASSERT_NE(mediaDataShare, nullptr);
    const AbilityRuntime::DataSharePredicates predicates;
    // When: 对 Haptic2Tone 表执行删除
    Uri hapticUri(HAPTIC_2_TONE_PATH_URI);
    int32_t ret = mediaDataShare->Delete(hapticUri, predicates);
    // Then: 拒绝删除，返回 E_INVALID_URI
    EXPECT_EQ(ret, E_INVALID_URI);
    // When: 对非法 URI 执行删除
    Uri uriError(RINGTONE_URI);
    ret = mediaDataShare->Delete(uriError, predicates);
    // Then: URI 解析失败，返回 E_INVALID_URI
    EXPECT_EQ(ret, E_INVALID_URI);
}

HWTEST_F(RingtoneDataShareExtensionTest, dataShareExtension_OpenFile_test_001, TestSize.Level0)
{
    // Given: 初始化 DataManager，预置实体文件与对应铃声记录
    const std::unique_ptr<AbilityRuntime::Runtime> runtime;
    AbilityRuntime::RingtoneDataShareExtension *mediaDataShare;
    mediaDataShare = AbilityRuntime::RingtoneDataShareExtension::Create(runtime);
    ASSERT_NE(mediaDataShare, nullptr);
    InitDataManagerForExtensionTest();
    const std::string testFile = EXTENSION_TEST_TMP_DIR + "/openfile_test_001.mp3";
    PrepareRingtoneFile(testFile);
    Uri uri(RINGTONE_PATH_URI);
    AbilityRuntime::DataShareValuesBucket values;
    values.Put(RINGTONE_COLUMN_DATA, testFile);
    values.Put(RINGTONE_COLUMN_DISPLAY_NAME, std::string("openfile_test_001.mp3"));
    // RINGTONE 表插入必须携带合法 media_type，否则被 CheckVideoRingtoneSize 拦截
    values.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    int64_t rowId = mediaDataShare->Insert(uri, values);
    ASSERT_GE(rowId, 0);
    // When: 以只读模式通过记录 id 打开文件
    Uri openUri(RINGTONE_PATH_URI + "/" + std::to_string(rowId));
    int32_t fd = mediaDataShare->OpenFile(openUri, "r");
    // Then: 返回有效的文件描述符
    EXPECT_GE(fd, 0);
    if (fd >= 0) {
        close(fd);
    }
    // When: 打开不存在的记录 id
    Uri absentUri(RINGTONE_PATH_URI + "/999999999");
    int32_t ret = mediaDataShare->OpenFile(absentUri, "r");
    // Then: 查询不到铃声资产，返回 E_INVALID_VALUES
    EXPECT_EQ(ret, E_INVALID_VALUES);
    // When: 使用非法 URI 打开文件
    Uri uriError(RINGTONE_URI);
    ret = mediaDataShare->OpenFile(uriError, "r");
    // Then: URI 解析失败，返回 E_INVALID_URI
    EXPECT_EQ(ret, E_INVALID_URI);
    // 清理：删除本用例插入的记录
    AbilityRuntime::DataSharePredicates predicates;
    predicates.SetWhereClause(RINGTONE_COLUMN_TONE_ID + " = ? ");
    predicates.SetWhereArgs({std::to_string(rowId)});
    mediaDataShare->Delete(uri, predicates);
}
} // namespace Media
} // namespace OHOS
