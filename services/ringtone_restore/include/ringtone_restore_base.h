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

#ifndef RINGTONE_RESTORE_BASE_H
#define RINGTONE_RESTORE_BASE_H

#include <map>
#include <string>
#include "restore_interface.h"
#include "ringtone_restore_type.h"
#include "ringtone_rdb_transaction.h"
#include "ringtone_setting_manager.h"
#include "simcard_setting_asset.h"

namespace OHOS {
namespace Media {
class RingtoneRestoreBase : public RestoreInterface {
public:
    RingtoneRestoreBase() = default;
    virtual ~RingtoneRestoreBase() = default;
    int32_t Init(const std::string &backupPath) override;
    int32_t StartRestore() override;
    virtual std::shared_ptr<NativeRdb::RdbStore> GetBaseDb() override
    {
        return localRdb_;
    }
    static std::string GetRestoreDir(const int32_t toneType);
protected:
    virtual bool OnPrepare(FileInfo &info, const std::string &destPath) = 0;
    virtual void OnFinished(std::vector<FileInfo> &fileInfos) = 0;
    virtual std::vector<NativeRdb::ValuesBucket> MakeInsertValues(std::vector<FileInfo> &infos);
    virtual int32_t InsertTones(std::vector<FileInfo> &infos);
    virtual int32_t LoadDualFwkConf(const std::string &backupPath) { return -1; }
    virtual void CheckSetting(FileInfo &info);
    void CheckShotSetting(FileInfo &info);
    void CheckRingtoneSetting(FileInfo &info);
    void CommitCardSettings(FileInfo &info, int32_t toneTypeBits, int32_t toneSourceType,
        const std::string &typeColumn, const std::string &sourceColumn, ToneSettingType settingType);
    void CommitMultiCardSettings(FileInfo &info, int32_t toneTypeBits, int32_t toneSourceType,
        const std::string &typeColumn, const std::string &sourceColumn,
        const std::vector<int32_t> &cardToneTypes, const std::vector<int32_t> &cardMasks,
        ToneSettingType settingType);
    void CommitSingleCardSettings(FileInfo &info, int32_t toneTypeBits, int32_t toneSourceType,
        const std::string &typeColumn, const std::string &sourceColumn,
        const std::vector<int32_t> &cardToneTypes, const std::vector<int32_t> &cardMasks,
        ToneSettingType settingType);
    static bool MoveFile(const std::string &src, const std::string &dst);
    static int32_t MoveDirectory(const std::string &srcDir, const std::string &dstDir);
    void ExtractMetaFromColumn(const std::shared_ptr<NativeRdb::ResultSet> &resultSet,
        std::unique_ptr<RingtoneMetadata> &metadata, const std::string &col);
    int32_t PopulateMetadata(const std::shared_ptr<NativeRdb::ResultSet> &resultSet,
        std::unique_ptr<RingtoneMetadata> &metaData);
    virtual void FlushSettings();

    bool IsDetermineNoRingtone(const std::string &typeColumn, const std::string &sourceColumn,
        int cardBitType, const std::shared_ptr<NativeRdb::RdbStore> &rdbStore);
    bool HasCustomisedSetting(const std::string &typeColumn, const std::string &sourceColumn,
        int cardBitType);
    bool NeedCommitSetting(const std::string &typeColumn, const std::string &sourceColumn,
        int cardBitType);
    void SetNotRingtoneForRingtone(int32_t cardBit);
    void SetNotRingtoneForShot(int32_t cardBit);

    bool IsDetermineNoRingtoneForNotification(const std::shared_ptr<NativeRdb::RdbStore> &rdbStore);
    bool HasCustomisedNotification();
    bool NeedCommitSettingForNotification();
    void SetNotRingtoneForNotification();
    void ClearLocalDBNotificationRecordTypeSetting(std::string restorePath);

    bool HasCustomisedAlarm();
    bool IsDetermineNoRingtoneForAlarm(const std::shared_ptr<NativeRdb::RdbStore> &rdbStore);
    bool NeedCommitSettingForAlarm();
    void SetNotRingtoneForAlarm();
    void ClearLocalDBAlarmRecordTypeSetting(std::string restorePath);

    void CacheInitialNoRingtoneState();
    void ClearPresetCardBitsByCustom();
    void SanitizeVibrateRecords();

    int32_t GetRingtoneLimit(RingtoneMediaType mediaType);
    void UpdateSettingTable(const SimcardSettingAsset &asset, bool forceUpdate = false);
    bool IsRingtoneSet(ToneSettingType toneType, SimcardMode simcard);
private:
    void CheckUpdateVibrateSetting(const FileInfo &info);
    std::string QuerySingleColumn(const std::string &dataColumn,
        const NativeRdb::AbsRdbPredicates &predicates);
    std::string QueryLocalFileBySuffix(const std::string &tableName, const std::string &dataColumn,
        const std::string &suffix);
    std::string ResolveCloneFilePath(const std::string &filePath, const std::string &tableName,
        const std::string &dataColumn);
    std::string GetVibrateFileName(const FileInfo &info);
    int32_t CalcRingtoneType(const VibrateFileInfo &vibrateInfo);
    std::string QueryToneData(const FileInfo &info);
    std::string QueryVibrateData(const std::string &displayName, VibratePlayMode vibrateMode);
    SimcardSettingAsset BuildSimcardSettingAsset(const FileInfo &info,
        const std::string &toneData, const std::string &vibrateData, int32_t ringtoneType);
    static NativeRdb::ValuesBucket SetInsertValue(const FileInfo &fileInfo);
    int32_t BatchInsert(const std::string &tableName, std::vector<NativeRdb::ValuesBucket> &values, int64_t &rowNum);
    std::shared_ptr<NativeRdb::RdbStore> localRdb_ = nullptr;
    std::unique_ptr<RingtoneSettingManager> settingMgr_ = nullptr;
    bool initialNoAlarm_ {false};
    bool initialNoNotification_ {false};
    std::map<std::string, bool> initialNoRingtoneMap_;
public:
    RestoreSceneType sceneType_ {-1};
};
} // namespace Media
} // namespace OHOS

#endif  // RINGTONE_RESTORE_BASE_H
