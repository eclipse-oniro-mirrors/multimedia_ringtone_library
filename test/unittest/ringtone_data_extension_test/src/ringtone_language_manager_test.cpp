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
#include "ringtone_language_manager_test.h"

#include <fstream>

#include "ability_context_impl.h"
#include "parameter.h"
#include "rdb_helper.h"
#include "ringtone_errno.h"
#include "ringtone_log.h"
#include "ringtone_type.h"
#define private public
#include "ringtone_rdbstore.h"
#include "ringtone_language_manager.h"
#undef private

using namespace std;
using namespace OHOS;
using namespace testing::ext;

namespace OHOS {
namespace Media {
const char TEST_LANGUAGE_KEY[] = "persist.global.language";
const char TEST_DEFAULT_LANGUAGE_KEY[] = "const.global.language";
const char TEST_CHINESE_ABBREVIATION[] = "zh-Hans";
const char TEST_ENGLISH_ABBREVIATION[] = "en-Latn-US";
const char TEST_ABNORMAL_LANGUAGE[] = "";
const int32_t TEST_SYSPARA_SIZE = 64;

enum {
    DATA_INDEX = 0,
    DISPLAY_NAME_INDEX,
    TITLE_INDEX,
    SOURCE_TYPE_INDEX,
    DISPLAY_LANGUAGE_TYPE_INDEX,
};

static std::shared_ptr<RingtoneUnistore> g_ringtoneUniStore = nullptr;
const std::vector<std::vector<std::string>> g_ringtoneMetadata = {
    {"/sys_prod/resource/media/audio/alarms/candy.ogg", "candy.ogg", "糖果", "1", "zh-Hans"},
    {"/sys_prod/resource/media/audio/alarms/spring_outing.ogg", "spring_outing.ogg", "春游", "1", "zh-Hans"},
    {"/sys_prod/resource/media/audio/alarms/maze.ogg", "maze.ogg", "maze", "1", "en-Latn-US"},
    {"/sys_prod/resource/media/audio/alarms/didi.ogg", "didi.ogg", "didi", "1", "en-Latn-US"},
    {"/sys_prod/resource/media/audio/alarms/brook.ogg", "brook.ogg", "brook", "1", ""},
    {"/sys_prod/resource/media/audio/alarms/kaleidoscope.ogg", "kaleidoscope.ogg", "kaleidoscope", "2", ""},
};
const std::vector<std::vector<std::string>> g_vibrationMetadata = {
    {"/sys_prod/resource/media/haptics/standard/synchronized/ringtones/candy.json", "candy.json", "糖果", "1",
        "zh-Hans"},
    {"/sys_prod/resource/media/haptics/gentle/synchronized/ringtones/candy.json", "candy.json", "candy", "2", ""},
    {"/sys_prod/resource/media/haptics/standard/synchronized/ringtones/maze.json", "maze.json", "maze", "1",
        "en-Latn-US"},
    {"/sys_prod/resource/media/haptics/gentle/synchronized/ringtones/maze.json", "maze.json", "maze", "2", ""},
    {"/sys_prod/resource/media/haptics/standard/non-synchronized/brook.json", "brook.json", "溪流", "1", "zh-Hans"},
    {"/sys_prod/resource/media/haptics/standard/non-synchronized/didi.json", "didi.json", "didi", "1", "en-Latn-US"},
};
const std::map<std::string, std::map<std::string, std::string>> g_translationResource = {
    {
        "zh-Hans", {
            {"candy", "糖果"},
            {"spring_outing", "春游"},
            {"maze", "迷宫"},
            {"didi", "滴滴"},
            {"brook", "溪流"},
            {"kaleidoscope", "万花筒"},
        }
    },
    {
        "en-Latn-US", {
            {"candy", "candy"},
            {"spring_outing", "spring outing"},
            {"maze", "maze"},
            {"didi", "didi"},
            {"brook", "brook"},
            {"kaleidoscope", "kaleidoscope"},
        }
    }
};

const string CHINESE_ABBREVIATION = "zh-Hans";
const string ENGLISH_ABBREVIATION = "en-Latn-US";
const int32_t RINGTONE_DIFF_AMOUN = 3;
const int32_t VIBRATION_DIFF_AMOUN = 2;

void InitTestData();

void RingtoneLanguageManagerTest::SetUpTestCase() {}

void RingtoneLanguageManagerTest::TearDownTestCase() {}

// SetUp:Execute before each test case
void RingtoneLanguageManagerTest::SetUp()
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    g_ringtoneUniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    int32_t ret = g_ringtoneUniStore->Init();
    EXPECT_EQ(ret, E_OK);
    InitTestData();
}

void RingtoneLanguageManagerTest::TearDown(void) {}

void InitTestData()
{
    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand ringtoneCmdDel(uri, RINGTONE_TABLE, RingtoneOperationType::DELETE);
    int32_t rowId = 0;
    int32_t ret = g_ringtoneUniStore->Delete(ringtoneCmdDel, rowId);
    EXPECT_EQ(ret, E_OK);

    for (auto &item : g_ringtoneMetadata) {
        RingtoneDataCommand cmdInsert(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
        NativeRdb::ValuesBucket values;
        values.Put(RINGTONE_COLUMN_DATA, item[DATA_INDEX]);
        values.Put(RINGTONE_COLUMN_DISPLAY_NAME, item[DISPLAY_NAME_INDEX]);
        values.Put(RINGTONE_COLUMN_TITLE, item[TITLE_INDEX]);
        values.Put(RINGTONE_COLUMN_SOURCE_TYPE, stoi(item[SOURCE_TYPE_INDEX]));
        values.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
        if (!item[DISPLAY_LANGUAGE_TYPE_INDEX].empty()) {
            values.Put(RINGTONE_COLUMN_DISPLAY_LANGUAGE_TYPE, item[DISPLAY_LANGUAGE_TYPE_INDEX]);
        }
        cmdInsert.SetValueBucket(values);
        int64_t rowId = E_HAS_DB_ERROR;
        int32_t ret = g_ringtoneUniStore->Insert(cmdInsert, rowId);
        EXPECT_EQ(ret, E_OK);
    }

    RingtoneDataCommand vibrationCmdDel(uri, VIBRATE_TABLE, RingtoneOperationType::DELETE);
    rowId = 0;
    ret = g_ringtoneUniStore->Delete(vibrationCmdDel, rowId);
    EXPECT_EQ(ret, E_OK);

    for (auto &item : g_vibrationMetadata) {
        RingtoneDataCommand cmdInsert(uri, VIBRATE_TABLE, RingtoneOperationType::INSERT);
        NativeRdb::ValuesBucket values;
        values.Put(VIBRATE_COLUMN_DATA, item[DATA_INDEX]);
        values.Put(VIBRATE_COLUMN_DISPLAY_NAME, item[DISPLAY_NAME_INDEX]);
        values.Put(VIBRATE_COLUMN_TITLE, item[TITLE_INDEX]);
        values.Put(VIBRATE_COLUMN_VIBRATE_TYPE, stoi(item[SOURCE_TYPE_INDEX]));
        if (!item[DISPLAY_LANGUAGE_TYPE_INDEX].empty()) {
            values.Put(VIBRATE_COLUMN_DISPLAY_LANGUAGE, item[DISPLAY_LANGUAGE_TYPE_INDEX]);
        }
        cmdInsert.SetValueBucket(values);
        int64_t rowId = E_HAS_DB_ERROR;
        int32_t ret = g_ringtoneUniStore->Insert(cmdInsert, rowId);
        EXPECT_EQ(ret, E_OK);
    }
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_CheckLanguageTypeByRingtone_test_001, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    langMgr->systemLanguage_ = CHINESE_ABBREVIATION;

    int rowCount = 0;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    int ret = langMgr->CheckLanguageTypeByRingtone(rowCount, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCount, RINGTONE_DIFF_AMOUN);
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_CheckLanguageTypeByRingtone_test_002, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    langMgr->systemLanguage_ = ENGLISH_ABBREVIATION;

    int rowCount = 0;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    int ret = langMgr->CheckLanguageTypeByRingtone(rowCount, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCount, RINGTONE_DIFF_AMOUN);
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_CheckLanguageTypeByRingtone_test_003, TestSize.Level0)
{
    int32_t rowCount = 1;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    g_ringtoneUniStore->Stop();
    auto langMgr = RingtoneLanguageManager::GetInstance();
    EXPECT_NE(langMgr, nullptr);
    langMgr->ChangeLanguageDataToRingtone(rowCount, resultSet);
    int32_t result = langMgr->CheckLanguageTypeByRingtone(rowCount, resultSet);
    EXPECT_EQ(result, E_RDB);
    g_ringtoneUniStore->Init();
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_ChangeLanguageDataToRingtone_test_001, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    langMgr->systemLanguage_ = ENGLISH_ABBREVIATION;

    int rowCount = 0;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    int32_t ret = langMgr->CheckLanguageTypeByRingtone(rowCount, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCount, RINGTONE_DIFF_AMOUN);

    langMgr->ringtoneTranslate_ = g_translationResource;
    langMgr->ChangeLanguageDataToRingtone(rowCount, resultSet);

    int rowCountUpdate=-1;
    ret = langMgr->CheckLanguageTypeByRingtone(rowCountUpdate, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCountUpdate, 0);
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_ChangeLanguageDataToRingtone_test_002, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    langMgr->systemLanguage_ = CHINESE_ABBREVIATION;

    int rowCount = 0;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    int32_t ret = langMgr->CheckLanguageTypeByRingtone(rowCount, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCount, RINGTONE_DIFF_AMOUN);

    langMgr->ringtoneTranslate_ = g_translationResource;
    langMgr->ChangeLanguageDataToRingtone(rowCount, resultSet);

    int rowCountUpdate=-1;
    ret = langMgr->CheckLanguageTypeByRingtone(rowCountUpdate, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCountUpdate, 0);
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_CheckLanguageTypeByVibration_test_001, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    langMgr->systemLanguage_ = CHINESE_ABBREVIATION;

    int rowCount = 0;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    int ret = langMgr->CheckLanguageTypeByVibration(rowCount, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCount, VIBRATION_DIFF_AMOUN);
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_CheckLanguageTypeByVibration_test_002, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    langMgr->systemLanguage_ = ENGLISH_ABBREVIATION;

    int rowCount = 0;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    int ret = langMgr->CheckLanguageTypeByVibration(rowCount, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCount, VIBRATION_DIFF_AMOUN);
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_CheckLanguageTypeByVibration_test_003, TestSize.Level0)
{
    int32_t rowCount = 1;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    g_ringtoneUniStore->Stop();
    auto langMgr = RingtoneLanguageManager::GetInstance();
    EXPECT_NE(langMgr, nullptr);
    langMgr->ChangeLanguageDataToVibration(rowCount, resultSet);
    int32_t result = langMgr->CheckLanguageTypeByVibration(rowCount, resultSet);
    EXPECT_EQ(result, E_RDB);
    g_ringtoneUniStore->Init();
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_ChangeLanguageDataToVibration_test_001, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    langMgr->systemLanguage_ = CHINESE_ABBREVIATION;

    int rowCount = 0;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    int32_t ret = langMgr->CheckLanguageTypeByVibration(rowCount, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCount, VIBRATION_DIFF_AMOUN);

    langMgr->vibrationTranslate_ = g_translationResource;
    langMgr->ChangeLanguageDataToVibration(rowCount, resultSet);

    int rowCountUpdate=-1;
    ret = langMgr->CheckLanguageTypeByVibration(rowCountUpdate, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCountUpdate, 0);
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_ChangeLanguageDataToVibration_test_002, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    langMgr->systemLanguage_ = ENGLISH_ABBREVIATION;

    int rowCount = 0;
    std::shared_ptr<NativeRdb::ResultSet> resultSet;
    int32_t ret = langMgr->CheckLanguageTypeByVibration(rowCount, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCount, VIBRATION_DIFF_AMOUN);

    langMgr->vibrationTranslate_ = g_translationResource;
    langMgr->ChangeLanguageDataToVibration(rowCount, resultSet);

    int rowCountUpdate=-1;
    ret = langMgr->CheckLanguageTypeByVibration(rowCountUpdate, resultSet);
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(rowCountUpdate, 0);
}

/*
 * Feature: Service
 * Function: Test RingtoneLanguageManager with SyncAssetLanguage
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test SyncAssetLanguage for normal branches
 */
HWTEST_F(RingtoneLanguageManagerTest, languageManager_SyncAssetLanguage_test_001, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    ASSERT_NE(langMgr, nullptr);
    std::string language = "test";
    langMgr->systemLanguage_ = language;
    langMgr->SyncAssetLanguage();
    EXPECT_NE(langMgr->systemLanguage_, language);
}

/*
 * Feature: Service
 * Function: Test RingtoneLanguageManager with SyncAssetLanguage
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test SyncAssetLanguage when persist system language is zh-Hans
 */
HWTEST_F(RingtoneLanguageManagerTest, languageManager_SyncAssetLanguage_test_002, TestSize.Level0)
{
    char paramValue[TEST_SYSPARA_SIZE] = {0};
    auto langMgr = RingtoneLanguageManager::GetInstance();
    EXPECT_NE(langMgr, nullptr);
    SetParameter(TEST_LANGUAGE_KEY, TEST_CHINESE_ABBREVIATION);
    GetParameter(TEST_LANGUAGE_KEY, "", paramValue, TEST_SYSPARA_SIZE);
    string language = langMgr->GetSystemLanguage();
    EXPECT_EQ(language, TEST_CHINESE_ABBREVIATION);
    cout << "language = " << language << endl;
    langMgr->SyncAssetLanguage();
    language = langMgr->GetSystemLanguage();
    EXPECT_EQ(langMgr->systemLanguage_, language);
}

/*
 * Feature: Service
 * Function: Test RingtoneLanguageManager with SyncAssetLanguage
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test SyncAssetLanguage when persist system language is zh-Hans
 */
HWTEST_F(RingtoneLanguageManagerTest, languageManager_SyncAssetLanguage_test_003, TestSize.Level0)
{
    char paramValue[TEST_SYSPARA_SIZE] = {0};
    auto langMgr = RingtoneLanguageManager::GetInstance();
    EXPECT_NE(langMgr, nullptr);
    SetParameter(TEST_LANGUAGE_KEY, TEST_ENGLISH_ABBREVIATION);
    GetParameter(TEST_LANGUAGE_KEY, "", paramValue, TEST_SYSPARA_SIZE);
    string language = langMgr->GetSystemLanguage();
    EXPECT_EQ(language, TEST_ENGLISH_ABBREVIATION);
    cout << "language = " << language << endl;
    langMgr->SyncAssetLanguage();
    language = langMgr->GetSystemLanguage();
    EXPECT_EQ(langMgr->systemLanguage_, language);
}

/*
 * Feature: Service
 * Function: Test RingtoneLanguageManager with SyncAssetLanguage
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test SyncAssetLanguage when persist system language is unsupported (fr-FR)
 */
HWTEST_F(RingtoneLanguageManagerTest, languageManager_SyncAssetLanguage_test_004, TestSize.Level0)
{
    char paramValue[TEST_SYSPARA_SIZE] = {0};
    auto langMgr = RingtoneLanguageManager::GetInstance();
    EXPECT_NE(langMgr, nullptr);
    // 非中文系统语言（fr-FR）应被同步归一化为英文
    SetParameter(TEST_LANGUAGE_KEY, "fr-FR");
    GetParameter(TEST_LANGUAGE_KEY, "", paramValue, TEST_SYSPARA_SIZE);
    string language = langMgr->GetSystemLanguage();
    EXPECT_EQ(language, "fr-FR");
    cout << "language = " << language << endl;
    langMgr->SyncAssetLanguage();
    EXPECT_EQ(langMgr->systemLanguage_, TEST_ENGLISH_ABBREVIATION);
}

/*
 * Feature: Service
 * Function: Test RingtoneLanguageManager with GetSystemLanguage
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test GetSystemLanguage when default system language
 */
HWTEST_F(RingtoneLanguageManagerTest, languageManager_GetSystemLanguage_test_001, TestSize.Level0)
{
    char paramValue[TEST_SYSPARA_SIZE] = {0};
    auto langMgr = RingtoneLanguageManager::GetInstance();
    EXPECT_NE(langMgr, nullptr);
    SetParameter(TEST_LANGUAGE_KEY, TEST_ABNORMAL_LANGUAGE);
    SetParameter(TEST_DEFAULT_LANGUAGE_KEY, TEST_CHINESE_ABBREVIATION);
    GetParameter(TEST_DEFAULT_LANGUAGE_KEY, "", paramValue, TEST_SYSPARA_SIZE);
    string language = langMgr->GetSystemLanguage();
    EXPECT_EQ(language, TEST_CHINESE_ABBREVIATION);
    cout << "language = " << language << endl;
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_ReadMultilingualResources_test_001, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    ASSERT_NE(langMgr, nullptr);

    string filePath = "data/createfile_001.";
    ResourceFileType resourceFileType = VIBRATION_FILE;
    auto ret = langMgr->ReadMultilingualResources(filePath, resourceFileType);
    EXPECT_EQ(ret, false);
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_ParseMultilingualXml_test_001, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    ASSERT_NE(langMgr, nullptr);

    xmlNodePtr rootNode = new xmlNode();
    ASSERT_NE(rootNode, nullptr);
    ResourceFileType resourceFileType = VIBRATION_FILE;
    auto ret = langMgr->ParseMultilingualXml(rootNode, resourceFileType);
    EXPECT_EQ(ret, true);
}
HWTEST_F(RingtoneLanguageManagerTest, languageManager_ReadMultilingualResources_test_002, TestSize.Level0)
{
    // Given: 预置合法的铃声多语言 XML 资源文件
    const std::string dir = "/data/local/tmp/ringtone_language_manager_test";
    const std::string filePath = dir + "/ringtone_multilingual.xml";
    system(("mkdir -p " + dir).c_str());
    {
        std::ofstream ofs(filePath);
        ofs << "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
            << "<RingtoneList>"
            << "<Language type=\"zh-Hans\">"
            << "<Ring resource_name=\"candy\" title=\"糖果\"/>"
            << "<Ring resource_name=\"maze\" title=\"迷宫\"/>"
            << "</Language>"
            << "</RingtoneList>";
    }
    auto langMgr = RingtoneLanguageManager::GetInstance();
    ASSERT_NE(langMgr, nullptr);
    // When: 以铃声资源类型读取多语言资源
    bool ret = langMgr->ReadMultilingualResources(filePath, RINGTONE_FILE);
    // Then: 解析成功且翻译映射表填充正确
    EXPECT_TRUE(ret);
    EXPECT_EQ(langMgr->ringtoneTranslate_["zh-Hans"]["candy"], "糖果");
    EXPECT_EQ(langMgr->ringtoneTranslate_["zh-Hans"]["maze"], "迷宫");
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_ReadMultilingualResources_test_003, TestSize.Level0)
{
    // Given: 预置根节点名不匹配的 XML（铃声资源类型要求根节点为 RingtoneList）
    const std::string dir = "/data/local/tmp/ringtone_language_manager_test";
    const std::string filePath = dir + "/root_mismatch.xml";
    system(("mkdir -p " + dir).c_str());
    {
        std::ofstream ofs(filePath);
        ofs << "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
            << "<VibrationList>"
            << "<Language type=\"zh-Hans\">"
            << "<Ring resource_name=\"candy\" title=\"糖果\"/>"
            << "</Language>"
            << "</VibrationList>";
    }
    auto langMgr = RingtoneLanguageManager::GetInstance();
    ASSERT_NE(langMgr, nullptr);
    // When: 以铃声资源类型读取
    bool ret = langMgr->ReadMultilingualResources(filePath, RINGTONE_FILE);
    // Then: 根节点校验失败
    EXPECT_FALSE(ret);
}

HWTEST_F(RingtoneLanguageManagerTest, languageManager_ReadMultilingualResources_test_004, TestSize.Level0)
{
    auto langMgr = RingtoneLanguageManager::GetInstance();
    ASSERT_NE(langMgr, nullptr);
    // Given: 预置合法的振动多语言 XML（子节点名须为 vibrtion）
    const std::string dir = "/data/local/tmp/ringtone_language_manager_test";
    const std::string validPath = dir + "/vibration_multilingual.xml";
    const std::string invalidPath = dir + "/vibration_child_mismatch.xml";
    system(("mkdir -p " + dir).c_str());
    {
        std::ofstream ofs(validPath);
        ofs << "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
            << "<VibrationList>"
            << "<Language type=\"zh-Hans\">"
            << "<vibrtion resource_name=\"candy\" title=\"糖果\"/>"
            << "</Language>"
            << "</VibrationList>";
    }
    {
        std::ofstream ofs(invalidPath);
        ofs << "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
            << "<VibrationList>"
            << "<Language type=\"zh-Hans\">"
            << "<Ring resource_name=\"candy\" title=\"糖果\"/>"
            << "</Language>"
            << "</VibrationList>";
    }
    // When: 读取合法振动资源
    bool ret = langMgr->ReadMultilingualResources(validPath, VIBRATION_FILE);
    // Then: 解析成功且振动翻译映射表填充正确
    EXPECT_TRUE(ret);
    EXPECT_EQ(langMgr->vibrationTranslate_["zh-Hans"]["candy"], "糖果");
    // When: 子节点名不匹配
    ret = langMgr->ReadMultilingualResources(invalidPath, VIBRATION_FILE);
    // Then: 子节点校验失败
    EXPECT_FALSE(ret);
}
} // namespace Media
} // namespace OHOS
