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

#include "ringtone_dualfwk_restore_test.h"
#include "ability_context_impl.h"
#include "datashare_ext_ability.h"
#include "iservice_registry.h"
#include "ringtone_restore_napi.h"
#include "ringtone_restore_factory.h"
#include "ringtone_restore_type.h"
#include "ringtone_rdb_callbacks.h"

#define private public
#define protected public
#include "ringtone_dualfwk_restore.h"
#include "dualfwk_conf_loader.h"
#undef protected
#undef private
#include "ringtone_errno.h"
#include "ringtone_file_utils.h"
#include "ringtone_log.h"
#include "ringtone_rdbstore.h"
#include "ringtone_type.h"
#include "datashare_helper.h"
using namespace std;
using namespace testing::ext;

namespace OHOS {
namespace Media {
const string TEST_BACKUP_PATH = "/data/test/backup";
const string TEST_BACKUP_DATA = "/data/local/tmp/test/Adara.ogg";
const string TEST_TOOL_QUERY_AUDIO = "datashare:///media/mediatool_audio_operation/tool_query_by_display_name";

unique_ptr<RingtoneDualFwkRestore> g_restoreDualFwkService = nullptr;

void RingtoneDualFwkRestoreTest::SetUpTestCase(void)
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> rUniStore  = RingtoneRdbStore::GetInstance(abilityContextImpl);
    int32_t ret = rUniStore->Init();
    EXPECT_EQ(ret, E_OK);
    g_restoreDualFwkService = std::make_unique<RingtoneDualFwkRestore>();
    EXPECT_NE(g_restoreDualFwkService, nullptr);
    int32_t res = g_restoreDualFwkService->Init(TEST_BACKUP_PATH);
    // (void) res;
    ASSERT_EQ(res, E_FAIL);

    const string subPath = "/data/local/tmp/test";
    EXPECT_EQ(RingtoneFileUtils::CreateDirectory(subPath), true);
    EXPECT_EQ(RingtoneFileUtils::CreateFile(TEST_BACKUP_DATA), E_SUCCESS);
}

void RingtoneDualFwkRestoreTest::TearDownTestCase(void)
{
    g_restoreDualFwkService = nullptr;
    system("rm -rf /data/local/tmp/test");
}

void RingtoneDualFwkRestoreTest::SetUp() {}

void RingtoneDualFwkRestoreTest::TearDown() {}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0001 start");
    EXPECT_NE(g_restoreDualFwkService->dualFwkSetting_, nullptr);
    g_restoreDualFwkService->StartRestore();
    std::unique_ptr<DualFwkConfRow> conf = std::make_unique<DualFwkConfRow>();
    string confName = "alarm_alert_path";
    const string confValue = TEST_BACKUP_DATA;
    const string isSysSet = "true";
    conf->name = confName;
    conf->defaultSysSet = isSysSet;
    conf->value = confValue;
    auto ret = g_restoreDualFwkService->dualFwkSetting_->ProcessConfRow(conf);
    EXPECT_EQ(ret, E_SUCCESS);
    confName = "notification_sound";
    conf->name = confName;
    ret = g_restoreDualFwkService->dualFwkSetting_->ProcessConfRow(conf);
    EXPECT_EQ(ret, E_SUCCESS);
    confName = "notification_sound_set";
    conf->name = confName;
    ret = g_restoreDualFwkService->dualFwkSetting_->ProcessConfRow(conf);
    EXPECT_EQ(ret, E_SUCCESS);
    g_restoreDualFwkService->localRdb_ = RingtoneRdbStore::GetInstance()->GetRaw();
    // Then: 本地 RDB 就绪后 StartRestore 返回 E_OK，恢复流程可执行
    auto restoreRet = g_restoreDualFwkService->StartRestore();
    EXPECT_EQ(restoreRet, E_OK);
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0001 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0002 start");
    

    shared_ptr<DualFwkConfLoader> confLoaderPtr = make_shared<DualFwkConfLoader>();
    EXPECT_NE(confLoaderPtr, nullptr);

    ASSERT_EQ(confLoaderPtr->Init(), E_OK)
        << "Failed to initialize DualFwkConfLoader.";

    auto confVal = confLoaderPtr->GetConf("SETTINGSDATA_CreatedTime");
    std::cout << "conf value of SETTINGSDATA_CreatedTime = " << confVal << std::endl;
    DualFwkConf conf;
    EXPECT_EQ(confLoaderPtr->Load(conf, RESTORE_SCENE_TYPE_DUAL_CLONE, ""), E_OK);
    confLoaderPtr->ShowConf(conf);
    EXPECT_EQ(confLoaderPtr->Load(conf, RESTORE_SCENE_TYPE_DUAL_UPGRADE, ""), E_OK);
    confLoaderPtr->ShowConf(conf);
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0002 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0003, TestSize.Level0)
{
    NativeRdb::RdbStoreConfig config(RINGTONE_LIBRARY_DB_NAME);
    config.SetPath("/data/app/el2/100/database/com.ohos.ringtonelibrary.ringtonelibrarydata/rdb/"
        + RINGTONE_LIBRARY_DB_NAME);
    config.SetBundleName("xx");
    config.SetReadConSize(10);
    config.SetSecurityLevel(NativeRdb::SecurityLevel::S3);

    int32_t err;
    RingtoneDataCallBack cb;
    auto rdbStore = NativeRdb::RdbHelper::GetRdbStore(config, RINGTONE_RDB_VERSION, cb, err);
    std::map<std::string, std::shared_ptr<FileInfo>> resultFromMedia;
    std::map<std::string, std::vector<std::shared_ptr<FileInfo>>> resultFromRingtone;
    auto restore = std::make_unique<RingtoneDualFwkRestoreClone>();
    EXPECT_NE(restore, nullptr);
    restore->Init("/");
    int32_t queryRet = restore->QueryRingToneDbForFileInfo(rdbStore,
        {"Creek.ogg", "Dawn.ogg", "Flourish.ogg"}, resultFromRingtone, "display_name");
    if (rdbStore == nullptr) {
        EXPECT_EQ(queryRet, E_FAIL);
    } else {
        EXPECT_EQ(queryRet, E_OK);
    }
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0003 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0004, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0004 start");
    string backupPath = "";
    int32_t res = g_restoreDualFwkService->Init(backupPath);
    ASSERT_EQ(res, E_INVALID_ARGUMENTS);
    backupPath = "/data/test";
    res = g_restoreDualFwkService->Init(backupPath);
    ASSERT_EQ(res, E_SUCCESS);

    FileInfo info;
    info.title = TITLE_DEFAULT;
    g_restoreDualFwkService->UpdateRestoreFileInfo(info);
    info.data = TEST_BACKUP_DATA;
    bool result = g_restoreDualFwkService->OnPrepare(info, TEST_BACKUP_DATA);
    EXPECT_EQ(result, true);
    string data = "restore_OnPrepare_test_0001";
    info.data = data;
    const string destPath = "/restore_Init_test_0001/data";
    result = g_restoreDualFwkService->OnPrepare(info, TEST_BACKUP_DATA);
    EXPECT_EQ(result, false);
    data = "createfile_001./data";
    info.data = data;
    result = g_restoreDualFwkService->OnPrepare(info, TEST_BACKUP_DATA);
    EXPECT_EQ(result, false);
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0004 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_00045, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_00045 start");
    auto obj = std::make_unique<RingtoneDualFwkRestoreClone>();
    EXPECT_NE(obj, nullptr);
    EXPECT_EQ(obj->LoadDualFwkConf(""), E_SUCCESS);
    string xml = "setting_system";
    auto ret = g_restoreDualFwkService->ParseDualFwkConf(xml);
    EXPECT_EQ(ret, E_FAIL);
    vector<FileInfo> infos;
    g_restoreDualFwkService->OnFinished(infos);
    xml = "/data/test/backup/setting_system.xml";
    ret = g_restoreDualFwkService->ParseDualFwkConf(xml);
    EXPECT_EQ(ret, E_SUCCESS);
    std::unique_ptr<DualFwkConfLoader> dualLoader = std::make_unique<DualFwkConfLoader>();
    DualFwkConf conf;
    // 本地构造的 loader 未初始化 dataShareHelper_，Load 应返回 E_ERR（未初始化守卫分支）
    EXPECT_EQ(dualLoader->Load(conf, RESTORE_SCENE_TYPE_DUAL_CLONE, ""), E_ERR);
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_00045 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0006, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0006 start");
    auto dualSetting = std::make_unique<DualFwkSoundSetting>();
    EXPECT_NE(dualSetting, nullptr);
    DualFwkConf conf;
    // AddSetting 内部取路径文件名（无 '/' 的纯文件名会解析为空串），使用完整路径构造
    const string confPath = "/data/storage/el2/base/files/Ringtone/Adara.ogg";
    const string expectedFileName = "Adara.ogg";
    conf.messagePath = confPath;
    conf.notificationSoundPath = confPath;
    conf.ringtonePath = confPath;
    conf.ringtone2Path = confPath;
    conf.alarmAlertPath = confPath;
    conf.messageSub1 = confPath;
    dualSetting->ProcessConf(conf);
    auto settings = dualSetting->GetSettings();
    EXPECT_EQ(settings.size(), 6);
    for (const auto &item : settings) {
        EXPECT_EQ(item.toneSetting.tonePath, expectedFileName);
    }
    auto unConf = std::make_unique<DualFwkConfRow>();
    auto ret = dualSetting->ProcessConfRow(unConf);
    EXPECT_EQ(ret, E_ERR);
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0006 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0007, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0007 start");
    FileInfo info;
    DualFwkSettingItem dualFwkSettingItem;
    ASSERT_NE(g_restoreDualFwkService->dualFwkSetting_, nullptr);
    dualFwkSettingItem.toneSetting.settingType = ToneSettingType::TONE_SETTING_TYPE_MAX;
    g_restoreDualFwkService->dualFwkSetting_->settings_.push_back(dualFwkSettingItem);
    auto fileInfos = g_restoreDualFwkService->BuildFileInfo();
    EXPECT_LE(fileInfos.size(), g_restoreDualFwkService->dualFwkSetting_->GetSettings().size());
    dualFwkSettingItem.toneSetting.settingType = ToneSettingType::TONE_SETTING_TYPE_ALARM;
    fileInfos = g_restoreDualFwkService->BuildFileInfo();
    EXPECT_LE(fileInfos.size(), g_restoreDualFwkService->dualFwkSetting_->GetSettings().size());
    dualFwkSettingItem.toneSetting.settingType = ToneSettingType::TONE_SETTING_TYPE_RINGTONE;
    fileInfos = g_restoreDualFwkService->BuildFileInfo();
    EXPECT_LE(fileInfos.size(), g_restoreDualFwkService->dualFwkSetting_->GetSettings().size());
    dualFwkSettingItem.toneSetting.settingType = ToneSettingType::TONE_SETTING_TYPE_SHOT;
    fileInfos = g_restoreDualFwkService->BuildFileInfo();
    EXPECT_LE(fileInfos.size(), g_restoreDualFwkService->dualFwkSetting_->GetSettings().size());
    dualFwkSettingItem.toneSetting.settingType = ToneSettingType::TONE_SETTING_TYPE_NOTIFICATION;
    fileInfos = g_restoreDualFwkService->BuildFileInfo();
    EXPECT_LE(fileInfos.size(), g_restoreDualFwkService->dualFwkSetting_->GetSettings().size());
    g_restoreDualFwkService->dualFwkSetting_ = nullptr;
    int32_t ret = g_restoreDualFwkService->StartRestore();
    EXPECT_EQ(ret, E_ERR);
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0007 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0008, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0008 start");
    DualFwkSettingItem dualFwkSettingItem;
    string backupPath = "/data/test";
    int32_t res = g_restoreDualFwkService->Init(backupPath);
    ASSERT_EQ(res, E_SUCCESS);
    ASSERT_NE(g_restoreDualFwkService->dualFwkSetting_, nullptr);
    dualFwkSettingItem.toneSetting.settingType = ToneSettingType::TONE_SETTING_TYPE_MAX;
    dualFwkSettingItem.isTitle = true;
    g_restoreDualFwkService->dualFwkSetting_->settings_.push_back(dualFwkSettingItem);
    std::vector<std::string> displayNames = g_restoreDualFwkService->dualFwkSetting_->GetDisplayNames();
    EXPECT_FALSE(displayNames.empty());
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0008 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0009, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0009 start");
    DualFwkSettingItem dualFwkSettingItem;
    ASSERT_NE(g_restoreDualFwkService->dualFwkSetting_, nullptr);
    std::unique_ptr<DualFwkConfRow> conf = nullptr;
    int32_t ret = g_restoreDualFwkService->dualFwkSetting_->ProcessConfRow(conf);
    EXPECT_EQ(ret, E_ERR);
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0009 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0010, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0009 start");
    EXPECT_NE(g_restoreDualFwkService->dualFwkSetting_, nullptr);
    g_restoreDualFwkService->StartRestore();
    std::unique_ptr<DualFwkConfRow> conf = std::make_unique<DualFwkConfRow>();
    string confName = "ringtone_test";
    const string confValue = TEST_BACKUP_DATA;
    const string isSysSet = "true";
    conf->name = confName;
    conf->defaultSysSet = isSysSet;
    conf->value = confValue;
    auto ret = g_restoreDualFwkService->dualFwkSetting_->ProcessConfRow(conf);
    EXPECT_EQ(ret, E_ERR);
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0009 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_restore_test_0011, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0010 start");
    NativeRdb::RdbStoreConfig config(RINGTONE_LIBRARY_DB_NAME);
    config.SetPath("/data/app/el2/100/database/com.ohos.ringtonelibrary.ringtonelibrarydata/rdb/"
        + RINGTONE_LIBRARY_DB_NAME);
    config.SetBundleName("xx");
    config.SetReadConSize(10);
    config.SetSecurityLevel(NativeRdb::SecurityLevel::S3);

    int32_t err;
    RingtoneDataCallBack cb;
    auto rdbStore = NativeRdb::RdbHelper::GetRdbStore(config, RINGTONE_RDB_VERSION, cb, err);
    std::map<std::string,  std::vector<std::shared_ptr<FileInfo>>> resultFromRingtone;
    auto restore = std::make_unique<RingtoneDualFwkRestoreClone>();
    EXPECT_NE(restore, nullptr);
    restore->Init("/");
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> rUniStore  = RingtoneRdbStore::GetInstance(abilityContextImpl);
    rUniStore->Stop();
    int32_t ret = restore->QueryRingToneDbForFileInfo(rdbStore, {"Creek.ogg", "Dawn.ogg", "Flourish.ogg"},
        resultFromRingtone, "display_name");
    EXPECT_EQ(ret, E_FAIL);
    ret = rUniStore->Init();
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("ringtone_dualfwk_restore_test_0010 start");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_VibrateSettingClone_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_VibrateSettingClone_test_0001 start");
    auto dualSetting = std::make_unique<DualFwkSoundSetting>();
    EXPECT_NE(dualSetting, nullptr);
    DualFwkConf conf;
    string testVibrate1 = "emergency";
    string testVibrate2 = "emergency" + VIBRATE_FILE_SUFFIX;
    VibratePlayMode testVibrateMode1 = VIBRATE_PLAYMODE_CLASSIC;
    conf.ringtone2="content://media/internal/audio/media/103?title=Default%20Tune%20Clean&canonical=1";
    conf.message="content://media/internal/audio/media/66";
    conf.vibrateConf.ringtone = DUALFWK_CONF_VIBRATE_MODE_FOLLOW;
    conf.vibrateConf.ringtone2 = DUALFWK_CONF_VIBRATE_MODE_FOLLOW;
    conf.vibrateConf.message = DUALFWK_CONF_VIBRATE_MODE_NULL;
    conf.vibrateConf.message2 = DUALFWK_CONF_VIBRATE_MODE_NULL;
    conf.vibrateConf.notification = DUALFWK_CONF_VIBRATE_MODE_STD;
    conf.vibrateConf.alarm = DUALFWK_CONF_VIBRATE_MODE_STD + "_" + testVibrate1;

    dualSetting->ProcessConf(conf);
    auto settings = dualSetting->GetSettings();
    DualFwkSettingItem item;
    for (auto &setting : settings) {
        if (setting.toneSetting.settingType == TONE_SETTING_TYPE_ALARM) {
            item = setting;
            break;
        }
    }
    EXPECT_EQ(item.vibrateSetting.displayName, testVibrate2);
    EXPECT_EQ(item.vibrateSetting.vibrateMode, testVibrateMode1);
    RINGTONE_INFO_LOG("ringtone_VibrateSettingClone_test_0001 end");
}
HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_AnalyzeCardScenario_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_AnalyzeCardScenario_test_0001 start");
    // Given/When: 各种卡组合场景下分析卡位场景类型
    // Then: 无卡、单卡、双卡场景均映射到正确枚举，3 张卡以上为非法场景
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(false, false, false, false), SCENARIO_NO_CARD);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(true, false, false, false), SCENARIO_SIM1_ONLY);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(false, true, false, false), SCENARIO_SIM2_ONLY);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(false, false, true, false), SCENARIO_ESIM1_ONLY);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(false, false, false, true), SCENARIO_ESIM2_ONLY);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(true, true, false, false), SCENARIO_SIM1_SIM2);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(true, false, true, false), SCENARIO_SIM1_ESIM1);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(true, false, false, true), SCENARIO_SIM1_ESIM2);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(false, true, true, false), SCENARIO_SIM2_ESIM1);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(false, true, false, true), SCENARIO_SIM2_ESIM2);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(false, false, true, true), SCENARIO_ESIM1_ESIM2);
    EXPECT_EQ(g_restoreDualFwkService->AnalyzeCardScenario(true, true, true, false), SCENARIO_INVALID);
    RINGTONE_INFO_LOG("ringtone_dualfwk_AnalyzeCardScenario_test_0001 end");
}

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_BuildMigrationSteps_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_BuildMigrationSteps_test_0001 start");
    // Given/When: 按卡位场景构建迁移步骤
    // Then: 无需迁移的场景步骤为空
    EXPECT_TRUE(g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_NO_CARD).empty());
    EXPECT_TRUE(g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_SIM1_ONLY).empty());
    EXPECT_TRUE(g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_SIM2_ONLY).empty());
    EXPECT_TRUE(g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_SIM1_SIM2).empty());
    EXPECT_TRUE(g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_ESIM1_ESIM2).empty());
    // Then: 单 eSIM 场景需将旧卡2位数据复制到 eSIM 卡位
    auto steps = g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_ESIM1_ONLY);
    ASSERT_EQ(steps.size(), static_cast<size_t>(1));
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[0].toCardMask, ESIM_CARD_1_MASK);
    steps = g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_ESIM2_ONLY);
    ASSERT_EQ(steps.size(), static_cast<size_t>(1));
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[0].toCardMask, ESIM_CARD_2_MASK);
    // Then: SIM+eSIM 场景需将旧卡2位数据复制到对应 eSIM 卡位
    steps = g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_SIM1_ESIM1);
    ASSERT_EQ(steps.size(), static_cast<size_t>(1));
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[0].toCardMask, ESIM_CARD_1_MASK);
    steps = g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_SIM1_ESIM2);
    ASSERT_EQ(steps.size(), static_cast<size_t>(1));
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[0].toCardMask, ESIM_CARD_2_MASK);
    // Then: SIM2+eSIM 场景需两步迁移：旧卡1位到新卡2位，旧卡2位到 eSIM 卡位
    steps = g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_SIM2_ESIM1);
    ASSERT_EQ(steps.size(), static_cast<size_t>(2));
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_1_MASK);
    EXPECT_EQ(steps[0].toCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].toCardMask, ESIM_CARD_1_MASK);
    steps = g_restoreDualFwkService->BuildMigrationSteps(SCENARIO_SIM2_ESIM2);
    ASSERT_EQ(steps.size(), static_cast<size_t>(2));
    EXPECT_EQ(steps[0].fromCardMask, SIM_CARD_1_MASK);
    EXPECT_EQ(steps[0].toCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].fromCardMask, SIM_CARD_2_MASK);
    EXPECT_EQ(steps[1].toCardMask, ESIM_CARD_2_MASK);
    RINGTONE_INFO_LOG("ringtone_dualfwk_BuildMigrationSteps_test_0001 end");
}

namespace {
// SimCardSetting 表主键为 (mode, ringtone_type)，INIT 数据已含 (1,1)；
// 使用 ringtone_type=3 避免主键冲突，且目标 mode=4 无 (4,3) 行，
// INSERT ... SELECT 可直接带 tone_file 复制，不依赖 UPDATE...FROM 的 SQLite 版本
constexpr int32_t MIGRATE_SETTING_RINGTONE_TYPE = 3;
const std::string MIGRATE_TONE_FILE = "migrate_test.ogg";
const std::string MIGRATE_TONE_DATA = "/data/local/tmp/test/migrate_test.ogg";

// 预清理历史残留（保证幂等）后预置卡1位铃声记录与 SimCardSetting 卡1配置，返回新插入记录 tone_id
int64_t PrepareMigrationData(const std::shared_ptr<NativeRdb::RdbStore> &rdbStore)
{
    rdbStore->ExecuteSql("DELETE FROM " + RINGTONE_TABLE + " WHERE " + RINGTONE_COLUMN_DATA +
        " = '" + MIGRATE_TONE_DATA + "'");
    rdbStore->ExecuteSql("DELETE FROM " + SIMCARD_SETTING_TABLE +
        " WHERE " + SIMCARD_SETTING_COLUMN_TONE_FILE + " = '" + MIGRATE_TONE_FILE + "'" +
        " OR (" + SIMCARD_SETTING_COLUMN_MODE + " = " + std::to_string(SIMCARD_MODE_ESIM_1) +
        " AND " + SIMCARD_SETTING_COLUMN_RINGTONE_TYPE + " = " +
        std::to_string(MIGRATE_SETTING_RINGTONE_TYPE) + ")");
    NativeRdb::ValuesBucket toneValues;
    toneValues.PutString(RINGTONE_COLUMN_DISPLAY_NAME, MIGRATE_TONE_FILE);
    toneValues.PutString(RINGTONE_COLUMN_DATA, MIGRATE_TONE_DATA);
    toneValues.PutInt(RINGTONE_COLUMN_SHOT_TONE_TYPE, SIM_CARD_1_MASK);
    toneValues.PutInt(RINGTONE_COLUMN_RING_TONE_TYPE, SIM_CARD_1_MASK);
    int64_t toneId = -1;
    EXPECT_EQ(rdbStore->Insert(toneId, RINGTONE_TABLE, toneValues), E_OK);
    const std::string insertSettingSql =
        "INSERT OR REPLACE INTO " + SIMCARD_SETTING_TABLE + " (" +
        SIMCARD_SETTING_COLUMN_MODE + ", " + SIMCARD_SETTING_COLUMN_RINGTONE_TYPE + ", " +
        SIMCARD_SETTING_COLUMN_TONE_FILE + ", " + SIMCARD_SETTING_COLUMN_VIBRATE_FILE + ", " +
        SIMCARD_SETTING_COLUMN_RING_MODE + ", " + SIMCARD_SETTING_COLUMN_VIBRATE_MODE + ") VALUES (" +
        std::to_string(SIMCARD_MODE_1) + ", " + std::to_string(MIGRATE_SETTING_RINGTONE_TYPE) + ", '" +
        MIGRATE_TONE_FILE + "', '', 0, 0)";
    EXPECT_EQ(rdbStore->ExecuteSql(insertSettingSql), E_OK);
    return toneId;
}

// 校验迁移后铃声记录卡位图叠加 eSIM1 位（0x01 -> 0x05），且 SimCardSetting 表 eSIM1 位
// 生成同 ringtone_type 的配置行，tone_file 已填充
void VerifyMigrationResult(const std::shared_ptr<NativeRdb::RdbStore> &rdbStore, int64_t toneId)
{
    auto resultSet = rdbStore->QuerySql("SELECT " + RINGTONE_COLUMN_SHOT_TONE_TYPE + ", " +
        RINGTONE_COLUMN_RING_TONE_TYPE + " FROM " + RINGTONE_TABLE + " WHERE " +
        RINGTONE_COLUMN_TONE_ID + " = " + std::to_string(toneId));
    ASSERT_NE(resultSet, nullptr);
    EXPECT_EQ(resultSet->GoToFirstRow(), E_OK);
    int shotToneType = 0;
    int ringToneTypeValue = 0;
    resultSet->GetInt(0, shotToneType);
    resultSet->GetInt(1, ringToneTypeValue);
    resultSet->Close();
    EXPECT_EQ(shotToneType, SIM_CARD_1_MASK | ESIM_CARD_1_MASK);
    EXPECT_EQ(ringToneTypeValue, SIM_CARD_1_MASK | ESIM_CARD_1_MASK);
    auto settingSet = rdbStore->QuerySql("SELECT " + SIMCARD_SETTING_COLUMN_TONE_FILE + " FROM " +
        SIMCARD_SETTING_TABLE + " WHERE " + SIMCARD_SETTING_COLUMN_MODE + " = " +
        std::to_string(SIMCARD_MODE_ESIM_1) + " AND " + SIMCARD_SETTING_COLUMN_RINGTONE_TYPE + " = " +
        std::to_string(MIGRATE_SETTING_RINGTONE_TYPE));
    ASSERT_NE(settingSet, nullptr);
    EXPECT_EQ(settingSet->GoToFirstRow(), E_OK);
    std::string migratedToneFile;
    settingSet->GetString(0, migratedToneFile);
    settingSet->Close();
    EXPECT_EQ(migratedToneFile, MIGRATE_TONE_FILE);
}

// 清理预置与迁移生成的数据
void CleanupMigrationData(const std::shared_ptr<NativeRdb::RdbStore> &rdbStore, int64_t toneId)
{
    rdbStore->ExecuteSql("DELETE FROM " + RINGTONE_TABLE + " WHERE " + RINGTONE_COLUMN_TONE_ID + " = " +
        std::to_string(toneId));
    rdbStore->ExecuteSql("DELETE FROM " + SIMCARD_SETTING_TABLE + " WHERE " + SIMCARD_SETTING_COLUMN_TONE_FILE +
        " = '" + MIGRATE_TONE_FILE + "' OR (" + SIMCARD_SETTING_COLUMN_MODE + " = " +
        std::to_string(SIMCARD_MODE_ESIM_1) + " AND " + SIMCARD_SETTING_COLUMN_RINGTONE_TYPE + " = " +
        std::to_string(MIGRATE_SETTING_RINGTONE_TYPE) + ")");
}
} // namespace

HWTEST_F(RingtoneDualFwkRestoreTest, ringtone_dualfwk_ApplyMigration_test_0001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("ringtone_dualfwk_ApplyMigration_test_0001 start");
    // Given: base db 预置卡1位铃声记录（tone_type 卡位图）与 SimCardSetting 卡1配置
    g_restoreDualFwkService->localRdb_ = RingtoneRdbStore::GetInstance()->GetRaw();
    auto rdbStore = g_restoreDualFwkService->GetBaseDb();
    ASSERT_NE(rdbStore, nullptr);
    int64_t toneId = PrepareMigrationData(rdbStore);
    // When: 执行卡1位到 eSIM1 位的迁移
    g_restoreDualFwkService->ApplyMigration(SIM_CARD_1_MASK, ESIM_CARD_1_MASK);
    // Then: 铃声记录与 SimCardSetting 配置均迁移到 eSIM1 位
    VerifyMigrationResult(rdbStore, toneId);
    // 清理：删除本用例预置与迁移生成的数据
    CleanupMigrationData(rdbStore, toneId);
    RINGTONE_INFO_LOG("ringtone_dualfwk_ApplyMigration_test_0001 end");
}
} // namespace Media
} // namespace OHOS