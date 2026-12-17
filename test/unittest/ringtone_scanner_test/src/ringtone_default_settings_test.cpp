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

#include "ringtone_default_settings_test.h"

#include <memory>

#include "parameter.h"
#include "ringtone_errno.h"
#define private public
#include "ringtone_default_setting.h"
#undef private
#include "ability_context_impl.h"
#include "rdb_store.h"
#include "rdb_utils.h"
#include "ringtone_rdbstore.h"
#include "ringtone_utils.h"

using namespace std;
using namespace OHOS;
using namespace testing::ext;

namespace OHOS {
namespace Media {
void RingtoneDefaultSettingsTest::SetUpTestCase()
{
}

void RingtoneDefaultSettingsTest::TearDownTestCase()
{
}

// SetUp:Execute before each test case
void RingtoneDefaultSettingsTest::SetUp() {}

void RingtoneDefaultSettingsTest::TearDown(void) {}

HWTEST_F(RingtoneDefaultSettingsTest, settings_ShotToneDefaultSettings_001, TestSize.Level0)
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> uniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    int32_t ret = uniStore->Init();
    EXPECT_EQ(ret, E_OK);
    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    NativeRdb::ValuesBucket values;
    // const.* 只读系统参数无法 Set（真机 SetParameter 返回 -9），读取当前有效显示名用于插入匹配记录
    char paramValue[128] = {0};
    GetParameter(PARAM_RINGTONE_SETTING_SHOT, "Leap.ogg", paramValue, sizeof(paramValue));
    string name = string(paramValue);
    // GetDefaultTonePathByDisplayName 的查询仅按显示名 + 预置来源过滤且不排序，
    // 需先删除库中同名预置记录（含历次运行残留），保证插入后查询仅命中本用例记录
    auto rawRdb = uniStore->GetRaw();
    string deleteSql = "DELETE FROM ToneFiles WHERE display_name = \""s + name + "\"" +
        " AND source_type = " + std::to_string(SOURCE_TYPE_PRESET);
    EXPECT_EQ(rawRdb->ExecuteSql(deleteSql), E_OK);
    values.PutString(RINGTONE_COLUMN_DISPLAY_NAME, name);
    const string data = "rdbStore_Insert_test_001";
    values.PutString(RINGTONE_COLUMN_DATA, data);
    values.PutString(RINGTONE_COLUMN_TITLE, "insert test");
    values.Put(RINGTONE_COLUMN_SOURCE_TYPE, static_cast<int>(SOURCE_TYPE_PRESET));
    values.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    cmd.SetValueBucket(values);
    int64_t rowId = E_HAS_DB_ERROR;
    ret = uniStore->Insert(cmd, rowId);
    EXPECT_EQ(ret, E_OK);
    std::unique_ptr<RingtoneDefaultSetting> defaultSetting = RingtoneDefaultSetting::GetObj(rawRdb);
    EXPECT_EQ(defaultSetting->GetDefaultTonePathByDisplayName(name), data);
    defaultSetting->ShotToneDefaultSettings();
    // 断言副作用：预置短信铃声被加入待提交设置，key为插入记录的数据路径
    EXPECT_NE(defaultSetting->settingMgr_->settings_.find(data), defaultSetting->settingMgr_->settings_.end());
    // 预设铃声设置幂等：重复调用同一显示名不产生新的设置项
    size_t settingSize = defaultSetting->settingMgr_->settings_.size();
    defaultSetting->ShotToneDefaultSettings();
    EXPECT_EQ(defaultSetting->settingMgr_->settings_.size(), settingSize);
    // 清理插入记录，避免跨运行累积
    EXPECT_EQ(rawRdb->ExecuteSql("DELETE FROM ToneFiles WHERE data = \""s + data + "\""), E_OK);
}

HWTEST_F(RingtoneDefaultSettingsTest, settings_NotificationToneDefaultSettings_001, TestSize.Level0)
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> uniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    int32_t ret = uniStore->Init();
    EXPECT_EQ(ret, E_OK);
    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    NativeRdb::ValuesBucket values;
    // const.* 只读系统参数无法 Set（真机 SetParameter 返回 -9），读取当前有效显示名用于插入匹配记录
    char paramValue[128] = {0};
    GetParameter(PARAM_RINGTONE_SETTING_NOTIFICATIONTONE, "Rise.ogg", paramValue, sizeof(paramValue));
    string name = string(paramValue);
    // GetDefaultTonePathByDisplayName 的查询仅按显示名 + 预置来源过滤且不排序，
    // 需先删除库中同名预置记录（含历次运行残留），保证插入后查询仅命中本用例记录
    auto rawRdb = uniStore->GetRaw();
    string deleteSql = "DELETE FROM ToneFiles WHERE display_name = \""s + name + "\"" +
        " AND source_type = " + std::to_string(SOURCE_TYPE_PRESET);
    EXPECT_EQ(rawRdb->ExecuteSql(deleteSql), E_OK);
    values.PutString(RINGTONE_COLUMN_DISPLAY_NAME, name);
    const string data = ROOT_TONE_PRELOAD_PATH_CHINA_PATH + "rdbStore_Insert_test_001";
    values.PutString(RINGTONE_COLUMN_DATA, data);
    values.PutString(RINGTONE_COLUMN_TITLE, "insert test");
    values.Put(RINGTONE_COLUMN_SOURCE_TYPE, static_cast<int>(SOURCE_TYPE_PRESET));
    values.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    cmd.SetValueBucket(values);
    int64_t rowId = E_HAS_DB_ERROR;
    ret = uniStore->Insert(cmd, rowId);
    EXPECT_EQ(ret, E_OK);
    std::unique_ptr<RingtoneDefaultSetting> defaultSetting = RingtoneDefaultSetting::GetObj(rawRdb);
    EXPECT_EQ(defaultSetting->GetDefaultTonePathByDisplayName(name), data);
    defaultSetting->NotificationToneDefaultSettings();
    // 断言副作用：预置通知铃声被加入待提交设置，key为插入记录的数据路径
    EXPECT_NE(defaultSetting->settingMgr_->settings_.find(data), defaultSetting->settingMgr_->settings_.end());
    // 预设铃声设置幂等：重复调用同一显示名不产生新的设置项
    size_t settingSize = defaultSetting->settingMgr_->settings_.size();
    defaultSetting->NotificationToneDefaultSettings();
    EXPECT_EQ(defaultSetting->settingMgr_->settings_.size(), settingSize);
    // 清理插入记录，避免跨运行累积
    EXPECT_EQ(rawRdb->ExecuteSql("DELETE FROM ToneFiles WHERE data = \""s + data + "\""), E_OK);
}

HWTEST_F(RingtoneDefaultSettingsTest, settings_RingToneDefaultSettings_001, TestSize.Level0)
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> uniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    int32_t ret = uniStore->Init();
    EXPECT_EQ(ret, E_OK);
    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    NativeRdb::ValuesBucket values;
    // const.* 只读系统参数无法 Set（真机 SetParameter 返回 -9），读取当前有效显示名用于插入匹配记录
    // 通过生产侧 GetDefaultSystemtoneInfo 取当前有效默认来电铃声显示名（内含参数默认值解析），
    // 避免测试侧复制产品预置铃声名，保证与生产 RingToneDefaultSettings 的解析口径一致
    auto defaultSystemtoneInfos = RingtoneUtils::GetDefaultSystemtoneInfo();
    auto defaultInfoIt = defaultSystemtoneInfos.find(DEFAULT_RING_TYPE_SIM_CARD_1);
    ASSERT_NE(defaultInfoIt, defaultSystemtoneInfos.end());
    string name = defaultInfoIt->second;
    // GetDefaultTonePathByDisplayName 的查询仅按显示名 + 预置来源过滤且不排序，
    // 需先删除库中同名预置记录（含历次运行残留），保证插入后查询仅命中本用例记录
    auto rawRdb = uniStore->GetRaw();
    string deleteSql = "DELETE FROM ToneFiles WHERE display_name = \""s + name + "\"" +
        " AND source_type = " + std::to_string(SOURCE_TYPE_PRESET);
    EXPECT_EQ(rawRdb->ExecuteSql(deleteSql), E_OK);
    values.PutString(RINGTONE_COLUMN_DISPLAY_NAME, name);
    const string data = ROOT_TONE_PRELOAD_PATH_NOAH_PATH + "rdbStore_Insert_test_001";
    values.PutString(RINGTONE_COLUMN_DATA, data);
    values.PutString(RINGTONE_COLUMN_TITLE, "insert test");
    values.Put(RINGTONE_COLUMN_SOURCE_TYPE, static_cast<int>(SOURCE_TYPE_PRESET));
    values.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    cmd.SetValueBucket(values);
    int64_t rowId = E_HAS_DB_ERROR;
    ret = uniStore->Insert(cmd, rowId);
    EXPECT_EQ(ret, E_OK);
    std::unique_ptr<RingtoneDefaultSetting> defaultSetting = RingtoneDefaultSetting::GetObj(rawRdb);
    EXPECT_EQ(defaultSetting->GetDefaultTonePathByDisplayName(name), data);
    defaultSetting->RingToneDefaultSettings();
    // 断言副作用：预置来电铃声被加入待提交设置，key为插入记录的数据路径
    EXPECT_NE(defaultSetting->settingMgr_->settings_.find(data), defaultSetting->settingMgr_->settings_.end());
    // 预设铃声设置幂等：重复调用同一显示名不产生新的设置项
    size_t settingSize = defaultSetting->settingMgr_->settings_.size();
    defaultSetting->RingToneDefaultSettings();
    EXPECT_EQ(defaultSetting->settingMgr_->settings_.size(), settingSize);
    // 清理插入记录，避免跨运行累积
    EXPECT_EQ(rawRdb->ExecuteSql("DELETE FROM ToneFiles WHERE data = \""s + data + "\""), E_OK);
}

HWTEST_F(RingtoneDefaultSettingsTest, settings_GetTonePathByDisplayName_001, TestSize.Level0)
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> uniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    int32_t ret = uniStore->Init();
    EXPECT_EQ(ret, E_OK);
    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    NativeRdb::ValuesBucket values;
    string name = "test_name";
    values.PutString(RINGTONE_COLUMN_DISPLAY_NAME, name);
    const string data = "rdbStore_Insert_test_001";
    values.PutString(RINGTONE_COLUMN_DATA, data);
    values.PutString(RINGTONE_COLUMN_TITLE, "insert test");
    values.Put(RINGTONE_COLUMN_SOURCE_TYPE, static_cast<int>(SOURCE_TYPE_PRESET));
    values.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    cmd.SetValueBucket(values);
    int64_t rowId = E_HAS_DB_ERROR;
    ret = uniStore->Insert(cmd, rowId);
    EXPECT_EQ(ret, E_OK);
    auto rawRdb = uniStore->GetRaw();
    std::unique_ptr<RingtoneDefaultSetting> defaultSetting = RingtoneDefaultSetting::GetObj(rawRdb);
    string tonePath = defaultSetting->GetDefaultTonePathByDisplayName(name);
    // 断言预置铃声显示名对应的数据路径
    EXPECT_EQ(tonePath, data);
}

HWTEST_F(RingtoneDefaultSettingsTest, settings_AlarmToneDefaultSettings_001, TestSize.Level0)
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> uniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    int32_t ret = uniStore->Init();
    EXPECT_EQ(ret, E_OK);
    Uri uri(RINGTONE_PATH_URI);
    RingtoneDataCommand cmd(uri, RINGTONE_TABLE, RingtoneOperationType::INSERT);
    NativeRdb::ValuesBucket values;
    // const.* 只读系统参数无法 Set（真机 SetParameter 返回 -9），读取当前有效显示名用于插入匹配记录
    char paramValue[128] = {0};
    GetParameter(PARAM_RINGTONE_SETTING_ALARM, "Flourish.ogg", paramValue, sizeof(paramValue));
    string name = string(paramValue);
    // GetDefaultTonePathByDisplayName 的查询仅按显示名 + 预置来源过滤且不排序，
    // 需先删除库中同名预置记录（含历次运行残留），保证插入后查询仅命中本用例记录
    auto rawRdb = uniStore->GetRaw();
    string deleteSql = "DELETE FROM ToneFiles WHERE display_name = \""s + name + "\"" +
        " AND source_type = " + std::to_string(SOURCE_TYPE_PRESET);
    EXPECT_EQ(rawRdb->ExecuteSql(deleteSql), E_OK);
    values.PutString(RINGTONE_COLUMN_DISPLAY_NAME, name);
    const string data = ROOT_TONE_PRELOAD_PATH_NOAH_PATH + "rdbStore_Insert_test_001";
    values.PutString(RINGTONE_COLUMN_DATA, data);
    values.PutString(RINGTONE_COLUMN_TITLE, "insert test");
    values.Put(RINGTONE_COLUMN_SOURCE_TYPE, static_cast<int>(SOURCE_TYPE_PRESET));
    values.Put(RINGTONE_COLUMN_MEDIA_TYPE, static_cast<int>(RINGTONE_MEDIA_TYPE_AUDIO));
    cmd.SetValueBucket(values);
    int64_t rowId = E_HAS_DB_ERROR;
    ret = uniStore->Insert(cmd, rowId);
    EXPECT_EQ(ret, E_OK);
    std::unique_ptr<RingtoneDefaultSetting> defaultSetting = RingtoneDefaultSetting::GetObj(rawRdb);
    EXPECT_EQ(defaultSetting->GetDefaultTonePathByDisplayName(name), data);
    defaultSetting->AlarmToneDefaultSettings();
    // 断言副作用：预置闹钟铃声被加入待提交设置，key为插入记录的数据路径
    EXPECT_NE(defaultSetting->settingMgr_->settings_.find(data), defaultSetting->settingMgr_->settings_.end());
    // 预设铃声设置幂等：重复调用同一显示名不产生新的设置项
    size_t settingSize = defaultSetting->settingMgr_->settings_.size();
    defaultSetting->AlarmToneDefaultSettings();
    EXPECT_EQ(defaultSetting->settingMgr_->settings_.size(), settingSize);
    // 清理插入记录，避免跨运行累积
    EXPECT_EQ(rawRdb->ExecuteSql("DELETE FROM ToneFiles WHERE data = \""s + data + "\""), E_OK);
}

/*
 * Feature: Service
 * Function: Test RingtoneDefaultSettings with GetTonePathByDisplayName
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test GetTonePathByDisplayName for abnormal branches
 */
HWTEST_F(RingtoneDefaultSettingsTest, settings_GetTonePathByDisplayName_002, TestSize.Level0)
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    ASSERT_NE(abilityContextImpl, nullptr);
    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> uniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    ASSERT_NE(uniStore, nullptr);
    int32_t ret = uniStore->Init();
    EXPECT_EQ(ret, E_OK);
    auto rawRdb = uniStore->GetRaw();
    std::unique_ptr<RingtoneDefaultSetting> defaultSetting = RingtoneDefaultSetting::GetObj(rawRdb);
    ASSERT_NE(defaultSetting, nullptr);
    // 空显示名查询不到预置铃声，应返回空字符串
    string name = "";
    string tonePath = defaultSetting->GetDefaultTonePathByDisplayName(name);
    EXPECT_TRUE(tonePath.empty());
}
} // namespace Media
} // namespace OHOS