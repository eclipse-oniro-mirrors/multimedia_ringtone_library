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

#include "ringtone_scanner_test.h"

#include <fstream>
#include <string>
#include <sys/stat.h>

#include "ability_context_impl.h"
#include "get_self_permissions.h"
#include "rdb_store.h"
#include "rdb_utils.h"
#include "ringtone_errno.h"
#include "ringtone_log.h"
#include "ringtone_rdbstore.h"
#define private public
#include "ringtone_scanner.h"
#undef private
#include "ringtone_scanner_db.h"
#include "ringtone_scanner_utils.h"
#include "ringtone_unittest_utils.h"

using namespace std;
using namespace OHOS;
using namespace testing::ext;

namespace OHOS {
namespace Media {

static const char TEST_RINGTONE_RESOURCE_PATH[] = "resource/media/audio";
static const char TEST_VIBRATE_RESOURCE_PATH[] = "resource/media/haptics";

static const std::vector<std::string> g_ringtoneAndVibratePaths = {
    {ROOT_TONE_PRELOAD_PATH_NOAH_PATH},
    {ROOT_TONE_PRELOAD_PATH_CHINA_PATH},
    {ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH},
    {ROOT_VIBRATE_PRELOAD_PATH_NOAH_PATH},
    {ROOT_VIBRATE_PRELOAD_PATH_CHINA_PATH},
    {ROOT_VIBRATE_PRELOAD_PATH_OVERSEA_PATH},
};

static const std::vector<std::string> g_preloadDirs = {
    {ROOT_TONE_PRELOAD_PATH_NOAH_PATH + "/alarms"},
    {ROOT_TONE_PRELOAD_PATH_NOAH_PATH + "/ringtones"},
    {ROOT_TONE_PRELOAD_PATH_NOAH_PATH + "/notifications"},
    {ROOT_TONE_PRELOAD_PATH_CHINA_PATH + "/alarms"},
    {ROOT_TONE_PRELOAD_PATH_CHINA_PATH + "/ringtones"},
    {ROOT_TONE_PRELOAD_PATH_CHINA_PATH + "/notifications"},
    {ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH + "/alarms"},
    {ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH + "/ringtones"},
    {ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH + "/notifications"},
    {ROOT_VIBRATE_PRELOAD_PATH_NOAH_PATH + "/standard"},
    {ROOT_VIBRATE_PRELOAD_PATH_NOAH_PATH + "/gentle"},
    {ROOT_VIBRATE_PRELOAD_PATH_CHINA_PATH + "/standard"},
    {ROOT_VIBRATE_PRELOAD_PATH_CHINA_PATH + "/gentle"},
    {ROOT_VIBRATE_PRELOAD_PATH_OVERSEA_PATH + "/standard"},
    {ROOT_VIBRATE_PRELOAD_PATH_OVERSEA_PATH + "/gentle"},
};

void RingtoneScannerTest::SetUpTestCase()
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    ASSERT_TRUE(abilityContextImpl != nullptr);

    abilityContextImpl->SetStageContext(stageContext);
    shared_ptr<RingtoneUnistore> uniStore = RingtoneRdbStore::GetInstance(abilityContextImpl);
    int32_t ret = uniStore->Init();
    EXPECT_EQ(ret, E_OK);

    vector<string> perms;
    perms.push_back("ohos.permission.WRITE_RINGTONE");

    uint64_t tokenId = 0;
    RingtonePermissionUtilsUnitTest::SetAccessTokenPermission("RingtoneDataManagerUnitTest", perms, tokenId);
    ASSERT_TRUE(tokenId != 0);
}

void RingtoneScannerTest::TearDownTestCase() {}

// SetUp:Execute before each test case
void RingtoneScannerTest::SetUp() {}

void RingtoneScannerTest::TearDown(void) {}

HWTEST_F(RingtoneScannerTest, scanner_Scan_test_001, TestSize.Level0)
{
    // 使用确定不存在的路径，保证 stat 失败（/storage/media 等路径在真机上实际存在）
    const string path = "/data/local/tmp/ringtone_scanner_test/scanner_scan_not_exist_dir_001";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(path, callback, RingtoneScannerObj::FILE);
    ringtoneScannerObj.Scan();
    RingtoneScannerObj ringtoneScannerObjThree(path, callback, RingtoneScannerObj::DIRECTORY);
    ringtoneScannerObjThree.Scan();
    shared_ptr<bool> flag = make_shared<bool>();
    ringtoneScannerObjThree.SetStopFlag(flag);
    int type = 3;
    RingtoneScannerObj ringtoneScannerObjTwo(path, callback, static_cast<RingtoneScannerObj::ScanType>(type));
    ringtoneScannerObjTwo.Scan();
    RingtoneScannerObj ringtoneScannerObjTest(path, callback, RingtoneScannerObj::START);
    int ret = ringtoneScannerObjTest.GetFileMetadata();
    ringtoneScannerObjTest.Scan();
    // START 类型构造函数不保存 path（path_ 为空），GetFileMetadata 空路径返回 E_INVALID_ARGUMENTS
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
}

HWTEST_F(RingtoneScannerTest, scanner_Scan_Vibrate_test_001, TestSize.Level0)
{
    // 使用确定不存在的路径，保证 stat 失败（/sys_prod/resource/media 等路径在真机上实际存在）
    const string path = "/data/local/tmp/ringtone_scanner_test/scanner_scan_vibrate_not_exist_dir_001";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(path, callback, RingtoneScannerObj::FILE);
    ringtoneScannerObj.Scan();
    RingtoneScannerObj ringtoneScannerObjThree(path, callback, RingtoneScannerObj::DIRECTORY);
    ringtoneScannerObjThree.Scan();
    shared_ptr<bool> flag = make_shared<bool>();
    ringtoneScannerObjThree.SetStopFlag(flag);
    RingtoneScannerObj ringtoneScannerObjTest(path, callback, RingtoneScannerObj::START);
    int ret = ringtoneScannerObjTest.GetFileMetadata();
    ringtoneScannerObjTest.Scan();
    // START 类型构造函数不保存 path（path_ 为空），GetFileMetadata 空路径返回 E_INVALID_ARGUMENTS
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
}

HWTEST_F(RingtoneScannerTest, scanner_ScanFileInTraversal_test_001, TestSize.Level0)
{
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::DIRECTORY);
    int32_t ret = ringtoneScannerObj.ScanFileInTraversal(STORAGE_FILES_DIR, {}, {});
    EXPECT_NE(ret, E_FILE_HIDDEN);
    const string path = "scanner_ScanDirInternal_test_001/.test";
    ret = ringtoneScannerObj.ScanFileInTraversal(path, {}, {});
    EXPECT_EQ(ret, E_FILE_HIDDEN);
}

HWTEST_F(RingtoneScannerTest, scanner_WalkFileTree_test_001, TestSize.Level0)
{
    string dir = "/storage/cloud/files";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    const int errorPath = 4096;
    const string path(errorPath, 'a');
    RingtoneScannerObj ringtoneScannerObj(dir, callback, RingtoneScannerObj::DIRECTORY);
    int32_t ret = ringtoneScannerObj.WalkFileTree(path, {}, {});
    EXPECT_EQ(ret, ERR_INCORRECT_PATH);
    dir = "/storage/media";
    shared_ptr<bool> flag = make_shared<bool>(true);
    ringtoneScannerObj.SetStopFlag(flag);
    ret = ringtoneScannerObj.WalkFileTree(dir, {}, {});
    EXPECT_EQ(ret, E_STOP);
}

HWTEST_F(RingtoneScannerTest, scanner_AddToTransaction_test_001, TestSize.Level0)
{
    const string dir = "/storage/cloud/files";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(dir, callback, RingtoneScannerObj::FILE);
    const int count = 5;
    for (int i = 0; i < count; i++) {
        ringtoneScannerObj.data_ = make_unique<RingtoneMetadata>();
        ringtoneScannerObj.data_->SetToneId(i);
        auto ret = ringtoneScannerObj.AddToTransaction();
        EXPECT_EQ(ret, E_OK);
    }
}

HWTEST_F(RingtoneScannerTest, scanner_CommitTransaction_test_001, TestSize.Level0)
{
    const string dir = "/storage/cloud/files";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(dir, callback, RingtoneScannerObj::FILE);
    ringtoneScannerObj.GetFileMetadata();
    int32_t ret = ringtoneScannerObj.CommitTransaction();
    EXPECT_EQ(ret, E_OK);
}

HWTEST_F(RingtoneScannerTest, scanner_BuildFileInfo_test_001, TestSize.Level0)
{
    const string dir = "/storage";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(dir, callback, RingtoneScannerObj::FILE);
    RingtoneScannerObj ringtoneScannerObjTwo(RingtoneScannerObj::FILE);
    int32_t ret = ringtoneScannerObj.GetFileMetadata();
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    ret = ringtoneScannerObj.BuildFileInfo();
    ringtoneScannerObj.WaitFor();
    EXPECT_EQ(ret, E_OK);
}

HWTEST_F(RingtoneScannerTest, scanner_ScanDir_test_001, TestSize.Level0)
{
    const string dir = "./scanner_ScanDir_test_001";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(dir, callback, RingtoneScannerObj::DIRECTORY);
    int32_t ret = ringtoneScannerObj.ScanDir({}, {});
    EXPECT_EQ(ret, E_PERMISSION_DENIED);
    ringtoneScannerObj.dir_ = "scanner_ScanDir_test_001/.test";
    ret = ringtoneScannerObj.ScanDir({}, {});
    EXPECT_EQ(ret, E_DIR_HIDDEN);
}

/*
 * Feature: Service
 * Function: Test RingtoneScanner with BuildVibrateData
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test BuildVibrateData for abnormal branches
 */
HWTEST_F(RingtoneScannerTest, scanner_BuildVibrateData_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_BuildVibrateData_test_001 start.");
    struct stat statInfo = {};
    statInfo.st_mode = S_IFDIR | 0755;
    const string dir = "./scanner_ScanDir_test_001";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(dir, callback, RingtoneScannerObj::DIRECTORY);
    int32_t ret = ringtoneScannerObj.BuildVibrateData(statInfo);
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    RINGTONE_INFO_LOG("scanner_BuildVibrateData_test_001 end.");
}

/*
 * Feature: Service
 * Function: Test RingtoneScanner with ScanFileInternal
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test ScanFileInternal for abnormal branches
 */
HWTEST_F(RingtoneScannerTest, scanner_BuildVibrateData_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_BuildVibrateData_test_002 start.");
    struct stat statInfo = {};
    statInfo.st_mode = S_IFDIR | 0755;
    const string dir = "./scanner_ScanDir_test_001";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(dir, callback, RingtoneScannerObj::DIRECTORY);
    ringtoneScannerObj.path_ = "/sys_prod/resource/media/haptics/map.json";
    int32_t ret = ringtoneScannerObj.ScanFileInternal({}, {});
    EXPECT_FALSE(ringtoneScannerObj.isVibrateFile_);

    ringtoneScannerObj.path_ = "/sys_prod/resource/media/haptics/map.ogg";
    ret = ringtoneScannerObj.ScanFileInternal({}, {});
    EXPECT_EQ(ret, E_INVALID_PATH);
    RINGTONE_INFO_LOG("scanner_BuildVibrateData_test_002 end.");
}

/*
 * Feature: Service
 * Function: Test RingtoneScanner with ScanVibrateFile
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test ScanVibrateFile when path is empty
 */
HWTEST_F(RingtoneScannerTest, scanner_ScanVibrateFile_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_ScanVibrateFile_test_001 start.");
    const string dir = "./scanner_ScanDir_test_001";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(dir, callback, RingtoneScannerObj::DIRECTORY);
    ringtoneScannerObj.path_ = "";
    int32_t ret = ringtoneScannerObj.ScanVibrateFile();
    EXPECT_EQ(ret, E_INVALID_ARGUMENTS);
    RINGTONE_INFO_LOG("scanner_ScanVibrateFile_test_001 end.");
}

/*
 * Feature: Service
 * Function: Test RingtoneScanner with Commit
 * SubFunction: NA
 * FunctionPoints: NA
 * EnvConditions: NA
 * CaseDescription: Test Commit when scan vibrate files
 */
HWTEST_F(RingtoneScannerTest, scanner_Commit_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_Commit_test_001 start.");
    const string dir = "./scanner_ScanDir_test_001";
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(dir, callback, RingtoneScannerObj::DIRECTORY);
    ringtoneScannerObj.isVibrateFile_ = true;
    ringtoneScannerObj.vibrateData_ = make_unique<VibrateMetadata>();
    ASSERT_NE(ringtoneScannerObj.vibrateData_, nullptr);
    ringtoneScannerObj.vibrateData_->SetVibrateId(FILE_ID_DEFAULT);
    int32_t ret = ringtoneScannerObj.Commit();
    EXPECT_EQ(ret, E_OK);

    ringtoneScannerObj.vibrateData_->SetVibrateId(static_cast<int32_t>(64));
    ret = ringtoneScannerObj.Commit();
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("scanner_Commit_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_BootScan_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_BootScan_test_001 start.");
    RingtoneScannerObj ringtoneScannerObj(RingtoneScannerObj::START);
    std::shared_ptr<RingtoneUnistore> rdbStore = RingtoneRdbStore::GetInstance();
    int32_t res = ringtoneScannerObj.BootScan();
    EXPECT_EQ(res, E_OK);
    RINGTONE_INFO_LOG("scanner_BootScan_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_ScanFileInTraversal_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_ScanFileInTraversal_test_002 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::DIRECTORY);
    int32_t ret = ringtoneScannerObj.ScanFileInTraversal(STORAGE_FILES_DIR, {}, {});
    EXPECT_NE(ret, E_FILE_HIDDEN);
    const string path = "/sys_prod/variant/region_comm/china/resource/media/haptics/test.ogg";
    ret = ringtoneScannerObj.ScanFileInTraversal(path, {}, {});
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("scanner_ScanFileInTraversal_test_002 start.");
}

HWTEST_F(RingtoneScannerTest, scanner_FilterResourcePaths_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_FilterResourcePaths_test_001 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH,
        callback, RingtoneScannerObj::DIRECTORY);
    static const std::vector<std::string> ringtonePath = {
        {"/test/resource/ringtone"}
    };
    std::vector<std::string> paths = ringtoneScannerObj.FilterResourcePaths(ringtonePath, g_ringtoneAndVibratePaths);
    // 过滤后仅保留非预置路径，精确断言数量与内容
    EXPECT_EQ(paths.size(), static_cast<size_t>(1));
    EXPECT_EQ(paths[0], "/test/resource/ringtone");
    RINGTONE_INFO_LOG("scanner_FilterResourcePaths_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_FilterResourcePaths_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_FilterResourcePaths_test_002 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(ROOT_VIBRATE_PRELOAD_PATH_CHINA_PATH,
        callback, RingtoneScannerObj::DIRECTORY);
    std::vector<std::string> paths = ringtoneScannerObj.FilterResourcePaths({}, g_ringtoneAndVibratePaths);
    EXPECT_EQ(paths.empty(), true);
    RINGTONE_INFO_LOG("scanner_FilterResourcePaths_test_002 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_GetRingToneSourcePath_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_GetRingToneSourcePath_test_001 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(ROOT_VIBRATE_PRELOAD_PATH_CHINA_PATH,
        callback, RingtoneScannerObj::DIRECTORY);
    std::vector<std::string> sourcePaths;
    int32_t ret = ringtoneScannerObj.GetRingToneSourcePath("", sourcePaths);
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("scanner_GetRingToneSourcePath_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_GetRingToneSourcePath_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_GetRingToneSourcePath_test_002 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH,
        callback, RingtoneScannerObj::DIRECTORY);
    std::vector<string> ringtonePath;
    int32_t ret = ringtoneScannerObj.GetRingToneSourcePath(TEST_RINGTONE_RESOURCE_PATH, ringtonePath);
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("scanner_GetRingToneSourcePath_test_002 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_GetRingToneSourcePath_test_003, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_GetRingToneSourcePath_test_003 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(ROOT_VIBRATE_PRELOAD_PATH_CHINA_PATH,
        callback, RingtoneScannerObj::DIRECTORY);
    std::vector<string> vibratePath;
    int32_t ret = ringtoneScannerObj.GetRingToneSourcePath(TEST_VIBRATE_RESOURCE_PATH, vibratePath);
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("scanner_GetRingToneSourcePath_test_003 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_BuildRingtoneDirs_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_BuildRingtoneDirs_test_001 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH,
        callback, RingtoneScannerObj::DIRECTORY);
    std::vector<std::string> paths = ringtoneScannerObj.BuildRingtoneDirs({});
    EXPECT_EQ(paths.empty(), true);
    RINGTONE_INFO_LOG("scanner_BuildRingtoneDirs_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_BuildRingtoneDirs_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_BuildRingtoneDirs_test_002 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH,
        callback, RingtoneScannerObj::DIRECTORY);
    std::vector<std::string> paths = ringtoneScannerObj.BuildRingtoneDirs({{"/test/ringtone/"}});
    // 每个输入路径生成 alarms/ringtones/notifications 三个子目录，精确断言数量与内容
    EXPECT_EQ(paths.size(), static_cast<size_t>(3));
    EXPECT_EQ(paths[0], "/test/ringtone//alarms");
    EXPECT_EQ(paths[1], "/test/ringtone//ringtones");
    EXPECT_EQ(paths[2], "/test/ringtone//notifications");
    RINGTONE_INFO_LOG("scanner_BuildRingtoneDirs_test_002 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_BuildVibrateDirs_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_BuildVibrateDirs_test_001 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH,
        callback, RingtoneScannerObj::DIRECTORY);
    std::vector<std::string> paths = ringtoneScannerObj.BuildVibrateDirs({});
    EXPECT_EQ(paths.empty(), true);
    RINGTONE_INFO_LOG("scanner_BuildVibrateDirs_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_BuildVibrateDirs_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_BuildVibrateDirs_test_002 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(ROOT_TONE_PRELOAD_PATH_OVERSEA_PATH,
        callback, RingtoneScannerObj::DIRECTORY);
    std::vector<std::string> paths = ringtoneScannerObj.BuildVibrateDirs({{"/test/vibrate/"}});
    // 每个输入路径生成 standard/gentle 两个子目录，精确断言数量与内容
    EXPECT_EQ(paths.size(), static_cast<size_t>(2));
    EXPECT_EQ(paths[0], "/test/vibrate//standard");
    EXPECT_EQ(paths[1], "/test/vibrate//gentle");
    RINGTONE_INFO_LOG("scanner_BuildVibrateDirs_test_002 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_ScanDirectories_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_ScanDirectories_test_001 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj("resource/media/haptics", callback, RingtoneScannerObj::DIRECTORY);
    int32_t ret = ringtoneScannerObj.ScanDirectories(g_preloadDirs, {}, {});
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("scanner_ScanDirectories_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_ScanDirectories_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_ScanDirectories_test_002 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj("resource/media/haptics", callback, RingtoneScannerObj::DIRECTORY);
    int32_t ret = ringtoneScannerObj.ScanDirectories({}, {}, {});
    EXPECT_EQ(ret, E_ERR);
    RINGTONE_INFO_LOG("scanner_ScanDirectories_test_002 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_AdditionalVibrateType_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_AdditionalVibrateType_test_001 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::DIRECTORY);
    int32_t ret = ringtoneScannerObj.AdditionalVibrateType({});
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("scanner_AdditionalVibrateType_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_AdditionalVibrateType_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_AdditionalVibrateType_test_002 start.");
    // Given: 预置增量振动类型目录下的 json 文件（standard 子目录）
    const string baseDir = "/data/local/tmp/ringtone_scanner_test/additional_vibrate_type";
    const string filePath = baseDir + "/standard/test_vibrate_type.json";
    system(("mkdir -p " + baseDir + "/standard").c_str());
    {
        std::ofstream ofs(filePath);
        ofs << "{}";
    }
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::FILE);
    // When: 注册增量振动类型映射（副作用：g_vibrateTypeMap 写入 standard/gentle 两个键）
    int32_t ret = ringtoneScannerObj.AdditionalVibrateType({baseDir});
    EXPECT_EQ(ret, E_OK);
    // Then: BuildVibrateData 按映射填充 source_type/vibrate_type（映射写入的副作用验证）
    struct stat statInfo = {};
    ASSERT_EQ(stat(filePath.c_str(), &statInfo), 0);
    ringtoneScannerObj.path_ = filePath;
    ret = ringtoneScannerObj.BuildVibrateData(statInfo);
    EXPECT_EQ(ret, E_OK);
    ASSERT_NE(ringtoneScannerObj.vibrateData_, nullptr);
    EXPECT_EQ(ringtoneScannerObj.vibrateData_->GetSourceType(), SOURCE_TYPE_PRESET);
    EXPECT_EQ(ringtoneScannerObj.vibrateData_->GetVibrateType(), VIBRATE_TYPE_STANDARD);
    system(("rm -rf " + baseDir).c_str());
    RINGTONE_INFO_LOG("scanner_AdditionalVibrateType_test_002 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_AdditionalVibratePlayMode_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_AdditionalVibratePlayMode_test_001 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::DIRECTORY);
    int32_t ret = ringtoneScannerObj.AdditionalVibratePlayMode({});
    EXPECT_EQ(ret, E_OK);
    RINGTONE_INFO_LOG("scanner_AdditionalVibratePlayMode_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_AdditionalVibratePlayMode_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_AdditionalVibratePlayMode_test_002 start.");
    // Given: 预置增量播放模式目录下的 json 文件（standard/synchronized 前缀）
    const string baseDir = "/data/local/tmp/ringtone_scanner_test/additional_vibrate_play_mode";
    const string filePath = baseDir + "/standard/synchronized/test_play_mode.json";
    system(("mkdir -p " + baseDir + "/standard/synchronized").c_str());
    {
        std::ofstream ofs(filePath);
        ofs << "{}";
    }
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::FILE);
    // When: 注册增量播放模式映射（副作用：g_vibratePlayModeMap 写入 sync/classic 四个键）
    int32_t ret = ringtoneScannerObj.AdditionalVibratePlayMode({baseDir});
    EXPECT_EQ(ret, E_OK);
    // Then: BuildVibrateData 按映射填充 play_mode（映射写入的副作用验证）
    struct stat statInfo = {};
    ASSERT_EQ(stat(filePath.c_str(), &statInfo), 0);
    ringtoneScannerObj.path_ = filePath;
    ret = ringtoneScannerObj.BuildVibrateData(statInfo);
    EXPECT_EQ(ret, E_OK);
    ASSERT_NE(ringtoneScannerObj.vibrateData_, nullptr);
    EXPECT_EQ(ringtoneScannerObj.vibrateData_->GetPlayMode(), VIBRATE_PLAYMODE_SYNC);
    system(("rm -rf " + baseDir).c_str());
    RINGTONE_INFO_LOG("scanner_AdditionalVibratePlayMode_test_002 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_ContainsAnyPath_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_ContainsAnyPath_test_001 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::DIRECTORY);
    bool ret = ringtoneScannerObj.ContainsAnyPath("", {});
    EXPECT_EQ(ret, false);
    RINGTONE_INFO_LOG("scanner_ContainsAnyPath_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_ContainsAnyPath_test_002, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_ContainsAnyPath_test_002 start.");
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::DIRECTORY);
    bool ret = ringtoneScannerObj.ContainsAnyPath("/test/ringtone", {"/test/ringtone"});
    EXPECT_EQ(ret, true);
    RINGTONE_INFO_LOG("scanner_ContainsAnyPath_test_002 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_AdditionalToneTypeMap_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_AdditionalToneTypeMap_test_001 start.");
    // Given: 预置增量铃声类型目录下的音频文件（ringtones 子目录）
    const string baseDir = "/data/local/tmp/ringtone_scanner_test/additional_tone_type";
    const string filePath = baseDir + "/ringtones/test_tone_type.ogg";
    system(("mkdir -p " + baseDir + "/ringtones").c_str());
    {
        std::ofstream ofs(filePath);
        ofs << "tone";
    }
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj ringtoneScannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::FILE);
    // When: 注册增量铃声类型映射（副作用：g_typeMap 写入 alarms/ringtones/notifications 三个键）
    int32_t ret = ringtoneScannerObj.AdditionalToneTypeMap({baseDir});
    EXPECT_EQ(ret, E_OK);
    // Then: BuildData 按映射填充 source_type/tone_type（映射写入的副作用验证）
    struct stat statInfo = {};
    ASSERT_EQ(stat(filePath.c_str(), &statInfo), 0);
    ringtoneScannerObj.path_ = filePath;
    ret = ringtoneScannerObj.BuildData(statInfo);
    EXPECT_EQ(ret, E_OK);
    ASSERT_NE(ringtoneScannerObj.data_, nullptr);
    EXPECT_EQ(ringtoneScannerObj.data_->GetSourceType(), SOURCE_TYPE_PRESET);
    EXPECT_EQ(ringtoneScannerObj.data_->GetToneType(), TONE_TYPE_RINGTONE);
    system(("rm -rf " + baseDir).c_str());
    RINGTONE_INFO_LOG("scanner_AdditionalToneTypeMap_test_001 end.");
}
HWTEST_F(RingtoneScannerTest, scanner_CommitRingtoneTransaction_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_CommitRingtoneTransaction_test_001 start.");
    // Given: 空元数据缓冲区的扫描对象
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj scannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::FILE);
    // When: 缓冲区为空直接提交
    int32_t ret = scannerObj.CommitTransaction();
    // Then: 无数据提交，返回 E_OK；CleanupDirectory 恒定成功
    EXPECT_EQ(ret, E_OK);
    EXPECT_EQ(scannerObj.CleanupDirectory(), E_OK);
    // Given: 缓冲区中预置一条待入库的铃声元数据
    auto metadata = std::make_unique<RingtoneMetadata>();
    ASSERT_NE(metadata, nullptr);
    metadata->SetToneId(FILE_ID_DEFAULT);
    metadata->SetData("/data/local/tmp/commit_transaction_test.ogg");
    metadata->SetDisplayName("commit_transaction_test.ogg");
    metadata->SetTitle("commit_transaction_test");
    metadata->SetMediaType(static_cast<int32_t>(RINGTONE_MEDIA_TYPE_AUDIO));
    scannerObj.dataBuffer_.push_back(std::move(metadata));
    // When: 提交事务
    ret = scannerObj.CommitTransaction();
    // Then: 提交成功，缓冲区清空且扫描计数累加
    EXPECT_EQ(ret, E_OK);
    EXPECT_TRUE(scannerObj.dataBuffer_.empty());
    EXPECT_EQ(scannerObj.tonesScannedCount_, static_cast<uint32_t>(1));
    // Then: 数据库中可查询到该记录
    auto rawRdb = RingtoneRdbStore::GetInstance()->GetRaw();
    ASSERT_NE(rawRdb, nullptr);
    auto resultSet = rawRdb->QuerySql("SELECT COUNT(*) FROM " + RINGTONE_TABLE + " WHERE " +
        RINGTONE_COLUMN_DISPLAY_NAME + " = 'commit_transaction_test.ogg'");
    ASSERT_NE(resultSet, nullptr);
    EXPECT_EQ(resultSet->GoToFirstRow(), E_OK);
    int count = 0;
    resultSet->GetInt(0, count);
    resultSet->Close();
    EXPECT_EQ(count, 1);
    // 清理
    rawRdb->ExecuteSql("DELETE FROM " + RINGTONE_TABLE + " WHERE " + RINGTONE_COLUMN_DISPLAY_NAME +
        " = 'commit_transaction_test.ogg'");
    RINGTONE_INFO_LOG("scanner_CommitTransaction_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_CommitVibrateTransaction_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_CommitVibrateTransaction_test_001 start.");
    // Given: 空振动元数据缓冲区的扫描对象
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj scannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::FILE);
    // When: 缓冲区为空直接提交
    int32_t ret = scannerObj.CommitVibrateTransaction();
    // Then: 无数据提交，返回 E_OK
    EXPECT_EQ(ret, E_OK);
    // Given: 缓冲区中预置一条待入库的振动元数据
    auto vibrateMetadata = std::make_unique<VibrateMetadata>();
    ASSERT_NE(vibrateMetadata, nullptr);
    vibrateMetadata->SetVibrateId(FILE_ID_DEFAULT);
    vibrateMetadata->SetData("/data/local/tmp/commit_vibrate_test.json");
    vibrateMetadata->SetDisplayName("commit_vibrate_test.json");
    vibrateMetadata->SetTitle("commit_vibrate_test");
    scannerObj.vibrateDataBuffer_.push_back(std::move(vibrateMetadata));
    // When: 提交振动事务
    ret = scannerObj.CommitVibrateTransaction();
    // Then: 提交成功，缓冲区清空且扫描计数累加
    EXPECT_EQ(ret, E_OK);
    EXPECT_TRUE(scannerObj.vibrateDataBuffer_.empty());
    EXPECT_EQ(scannerObj.tonesScannedCount_, static_cast<uint32_t>(1));
    // Then: 数据库 VibrateFiles 表中可查询到该记录
    auto rawRdb = RingtoneRdbStore::GetInstance()->GetRaw();
    ASSERT_NE(rawRdb, nullptr);
    auto resultSet = rawRdb->QuerySql("SELECT COUNT(*) FROM " + VIBRATE_TABLE + " WHERE " +
        VIBRATE_COLUMN_DISPLAY_NAME + " = 'commit_vibrate_test.json'");
    ASSERT_NE(resultSet, nullptr);
    EXPECT_EQ(resultSet->GoToFirstRow(), E_OK);
    int count = 0;
    resultSet->GetInt(0, count);
    resultSet->Close();
    EXPECT_EQ(count, 1);
    // 清理
    rawRdb->ExecuteSql("DELETE FROM " + VIBRATE_TABLE + " WHERE " + VIBRATE_COLUMN_DISPLAY_NAME +
        " = 'commit_vibrate_test.json'");
    RINGTONE_INFO_LOG("scanner_CommitVibrateTransaction_test_001 end.");
}

HWTEST_F(RingtoneScannerTest, scanner_CommitRingMockHapticAudioTransaction_test_001, TestSize.Level0)
{
    RINGTONE_INFO_LOG("scanner_CommitRingMockHapticAudioTransaction_test_001 start.");
    // Given: 空合触觉元数据缓冲区的扫描对象
    shared_ptr<IRingtoneScannerCallback> callback = nullptr;
    RingtoneScannerObj scannerObj(STORAGE_FILES_DIR, callback, RingtoneScannerObj::FILE);
    // When: 缓冲区为空直接提交
    int32_t ret = scannerObj.CommitRingMockHapticAudioTransaction();
    // Then: 无数据提交，返回 E_OK
    EXPECT_EQ(ret, E_OK);
    // Given: 缓冲区中预置一条待入库的合触觉元数据
    auto hapticMetadata = std::make_unique<RingMockHapticAudioMetadata>();
    ASSERT_NE(hapticMetadata, nullptr);
    hapticMetadata->SetId(FILE_ID_DEFAULT);
    hapticMetadata->SetData("/data/local/tmp/commit_haptic_test.ogg");
    hapticMetadata->SetSize(static_cast<int64_t>(1024));
    hapticMetadata->SetDisplayName("commit_haptic_test.ogg");
    hapticMetadata->SetTitle("commit_haptic_test");
    hapticMetadata->SetSourceType(static_cast<int32_t>(SOURCE_TYPE_PRESET));
    scannerObj.ringMockHapticAudioDataBuffer_.push_back(std::move(hapticMetadata));
    // When: 提交合触觉事务
    ret = scannerObj.CommitRingMockHapticAudioTransaction();
    // Then: 提交成功，缓冲区清空
    EXPECT_EQ(ret, E_OK);
    EXPECT_TRUE(scannerObj.ringMockHapticAudioDataBuffer_.empty());
    // Then: 数据库 Haptic2ToneFiles 表中可查询到该记录
    auto rawRdb = RingtoneRdbStore::GetInstance()->GetRaw();
    ASSERT_NE(rawRdb, nullptr);
    auto resultSet = rawRdb->QuerySql("SELECT COUNT(*) FROM " + HAPTIC_2_TONE_TABLE + " WHERE " +
        HAPTIC_2_TONE_COLUMN_DISPLAY_NAME + " = 'commit_haptic_test.ogg'");
    ASSERT_NE(resultSet, nullptr);
    EXPECT_EQ(resultSet->GoToFirstRow(), E_OK);
    int count = 0;
    resultSet->GetInt(0, count);
    resultSet->Close();
    EXPECT_EQ(count, 1);
    // 清理
    rawRdb->ExecuteSql("DELETE FROM " + HAPTIC_2_TONE_TABLE + " WHERE " + HAPTIC_2_TONE_COLUMN_DISPLAY_NAME +
        " = 'commit_haptic_test.ogg'");
    RINGTONE_INFO_LOG("scanner_CommitRingMockHapticAudioTransaction_test_001 end.");
}
} // namespace Media
} // namespace OHOS