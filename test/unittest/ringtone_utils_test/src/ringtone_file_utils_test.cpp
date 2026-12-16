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

#include "ringtone_file_utils_test.h"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <sys/syscall.h>
#include <unistd.h>

#include "ringtone_db_const.h"
#include "ringtone_errno.h"
#include "ringtone_file_utils.h"
#include "ringtone_log.h"
#include "ringtone_type.h"
#include "ringtone_utils.h"
#include "ringtone_xcollie.h"

using std::string;
using namespace testing::ext;

namespace OHOS {
namespace Media {
const string PATH = "ringtone/audio";
const string DEFAULT_STR = "";
const int32_t MAX_SIZE = 9;

namespace {
// 测试可执行文件内定义 clock_gettime，借助 ELF 全局符号解析顺序
// （可执行文件优先于共享库）覆盖 libringtone_utils 中对该符号的调用，
// 为 UTCTimeSeconds 注入固定时钟（消除对系统时间的依赖，规则 E004）；
// 非本用例窗口内的调用经 syscall 透传到真实内核实现。
struct timespec g_mockClockTime = {};
bool g_mockClockEnabled = false;
}

extern "C" int clock_gettime(clockid_t clkId, struct timespec *tp)
{
    if (g_mockClockEnabled && clkId == CLOCK_REALTIME && tp != nullptr) {
        *tp = g_mockClockTime;
        return 0;
    }
    return static_cast<int>(syscall(SYS_clock_gettime, clkId, tp));
}

namespace {
// RAII 守卫：仅在构造/析构之间启用固定时钟，退出用例即恢复真实时钟
class MockClockGuard {
public:
    explicit MockClockGuard(const struct timespec &fixedTime)
    {
        g_mockClockTime = fixedTime;
        g_mockClockEnabled = true;
    }
    ~MockClockGuard()
    {
        g_mockClockEnabled = false;
    }
};
} // namespace

void RingtoneFileUtilsTest::SetUpTestCase() {}
void RingtoneFileUtilsTest::TearDownTestCase() {}
void RingtoneFileUtilsTest::SetUp()
{
    system("mkdir /data/local/tmp/test");
}
void RingtoneFileUtilsTest::TearDown(void)
{
    system("rm -rf /data/local/tmp/test");
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_SplitByChar_Test_001, TestSize.Level0)
{
    const char SLASH_CHAR = '/';
    auto str = RingtoneFileUtils::SplitByChar(PATH, SLASH_CHAR);
    ASSERT_EQ(str, "audio");
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_SplitByChar_Test_002, TestSize.Level0)
{
    const char star = '*';
    auto str = RingtoneFileUtils::SplitByChar(PATH, star);
    ASSERT_EQ(str, DEFAULT_STR);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_GetExtensionFromPath_Test_001, TestSize.Level0)
{
    const string path = "ringtone/audio.mp3";
    const string extension = "mp3";
    auto str = RingtoneFileUtils::GetExtensionFromPath(path);
    ASSERT_EQ(str, extension);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_GetExtensionFromPath_Test_002, TestSize.Level0)
{
    auto str = RingtoneFileUtils::GetExtensionFromPath(PATH);
    ASSERT_EQ(str, DEFAULT_STR);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_OpenFile_Test_001, TestSize.Level0)
{
    const string path = "/storage/media/100";
    auto ret = RingtoneFileUtils::OpenFile(path, RINGTONE_FILEMODE_WRITEONLY);
    ASSERT_EQ(ret, E_INVALID_PATH);
    ret = RingtoneFileUtils::OpenFile(path, "v");
    ASSERT_EQ(ret, E_INVALID_PATH);
    const int32_t count = 5200;
    string filePath = string(count, 'a') + ".ogg";
    ret = RingtoneFileUtils::OpenFile(filePath, RINGTONE_FILEMODE_WRITEONLY);
    ASSERT_EQ(ret, E_ERR);
    filePath = "ringtoneFileUtils_OpenFile_Test_001.ogg";
    ret = RingtoneFileUtils::OpenFile(filePath, "z");
    ASSERT_EQ(ret, E_ERR);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_MilliSecond_Test_001, TestSize.Level0)
{
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    int64_t MilliSecondTime = RingtoneFileUtils::Timespec2Millisecond(t);
    ASSERT_EQ(MilliSecondTime, RingtoneFileUtils::UTCTimeMilliSeconds());
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_StartsWith_Test_001, TestSize.Level0)
{
    const std::string prefix = "audio";
    auto str = RingtoneFileUtils::StartsWith(PATH, prefix);
    ASSERT_EQ(str, false);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_StartsWith_Test_002, TestSize.Level0)
{
    const std::string prefix = "ringtone/audio";
    auto str = RingtoneFileUtils::StartsWith(PATH, prefix);
    ASSERT_EQ(str, true);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_IsFileExists_Test_001, TestSize.Level0)
{
    const string filePath = "/data/test/isfileexists_001";
    EXPECT_EQ(RingtoneFileUtils::IsFileExists(filePath), false);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_CreateFile_Test_001, TestSize.Level0)
{
    const string filePath = "/data/local/tmp/test/createfile_001.ogg";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(filePath), E_SUCCESS);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_CreateFile_Test_002, TestSize.Level0)
{
    string filePath = DEFAULT_STR;
    EXPECT_EQ(RingtoneFileUtils::CreateFile(filePath), E_VIOLATION_PARAMETERS);
    filePath = "/data/local/tmp/test/createfile_002.pcm";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(filePath), E_INVALID_PATH);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_CreateFile_Test_003, TestSize.Level0)
{
    const string filePath = "/data/local/tmp/test/createfile_003.ogg";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(filePath), E_SUCCESS);
    EXPECT_EQ(RingtoneFileUtils::CreateFile(filePath), E_FILE_EXIST);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_CreateFile_Test_004, TestSize.Level0)
{
    const string filePath = "/data/local/tmp/test/test/test/test/createfile_004.ogg";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(filePath), E_ERR);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_GetFileNameFromPath_Test_001, TestSize.Level0)
{
    string filePath = "/ringtoneFileUtils_GetFileNameFromPath_Test_001/createfile_001.ogg";
    auto ret = RingtoneFileUtils::GetFileNameFromPath(filePath);
    EXPECT_EQ(ret, "createfile_001.ogg");
    filePath = "/";
    ret = RingtoneFileUtils::GetFileNameFromPath(filePath);
    EXPECT_EQ(ret, "");
    filePath = "";
    ret = RingtoneFileUtils::GetFileNameFromPath(filePath);
    EXPECT_EQ(ret, "");
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_GetBaseNameFromPath_Test_001, TestSize.Level0)
{
    string filePath = "data/createfile_001.";
    auto ret = RingtoneFileUtils::GetBaseNameFromPath(filePath);
    EXPECT_EQ(ret, "createfile_001");
    filePath = "createfile_001./";
    ret = RingtoneFileUtils::GetBaseNameFromPath(filePath);
    EXPECT_EQ(ret, "");
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_IsSameFile_Test_001, TestSize.Level0)
{
    const string srcPath = "/data/local/tmp/test/createfile_Test_001.ogg";
    const string dstPath = "/data/local/tmp/test/createfile_Test_001.ogg";
    auto ret = RingtoneFileUtils::IsSameFile(srcPath, dstPath);
    EXPECT_EQ(ret, false);
    EXPECT_EQ(RingtoneFileUtils::CreateFile(srcPath), E_SUCCESS);
    ret = RingtoneFileUtils::IsSameFile(srcPath, dstPath);
    EXPECT_EQ(ret, true);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_IsSameFile_Test_002, TestSize.Level0)
{
    const string srcPath = "/data/local/tmp/test/createfile_Test_001.ogg";
    const string dstPath = "/data/local/tmp/test/createfile_001.ogg";
    auto ret = RingtoneFileUtils::IsSameFile(srcPath, dstPath);
    EXPECT_EQ(ret, false);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_RemoveDirectory_Test_001, TestSize.Level0)
{
    const string filePath = "/data/local/tmp/test/createfile_003.ogg";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(filePath), E_SUCCESS);
    auto ret = RingtoneFileUtils::RemoveDirectory(filePath);
    EXPECT_EQ(ret, E_SUCCESS);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_Mkdir_Test_001, TestSize.Level0)
{
    const string path = "ringtoneFileUtils_RemoveDirectory_Test_001";
    std::shared_ptr<int> errCodePtr;
    auto ret = RingtoneFileUtils::Mkdir(path);
    EXPECT_EQ(ret, true);
}
HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_Mkdir_Test_002, TestSize.Level0)
{
    const string path = "/data/local/tmp/test";
    std::shared_ptr<int> errCodePtr;
    auto ret = RingtoneFileUtils::Mkdir(path);
    EXPECT_EQ(ret, true);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_IsDirectory_Test_001, TestSize.Level0)
{
    const string path = "ringtoneFileUtils_RemoveDirectory_Test_001";
    std::shared_ptr<int> errCodePtr;
    auto ret = RingtoneFileUtils::IsDirectory(path, errCodePtr);
    EXPECT_EQ(ret, true);
    const string pathDir = "/data/ringtone/ringtoneFileUtils_RemoveDirectory_Test_001";
    ret = RingtoneFileUtils::IsDirectory(pathDir, errCodePtr);
    EXPECT_EQ(ret, false);
    std::shared_ptr<int> errCode = std::make_shared<int>(1);
    ret = RingtoneFileUtils::IsDirectory(pathDir, errCode);
    EXPECT_EQ(ret, false);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_CreateDirectory_Test_001, TestSize.Level0)
{
    string dirPath = "/data/test/isdirempty_002";
    string subPath = dirPath + "/isdirempty_002";
    EXPECT_EQ(RingtoneFileUtils::CreateDirectory(subPath), true);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_MoveFile_Test_001, TestSize.Level0)
{
    string oldPath = "/data/local/tmp/test/movefile_001.ogg";
    string newPath = "/data/local/tmp/test/movefile_001_move.ogg";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(oldPath), E_SUCCESS);
    EXPECT_EQ(RingtoneFileUtils::MoveFile(oldPath, newPath), true);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_CopyFileUtil_Test_001, TestSize.Level0)
{
    string oldPath = "/data/local/tmp/test/movefile_001.ogg";
    string newPath = "/data/local/tmp/test/movefile_001_move.ogg";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(oldPath), E_SUCCESS);
    EXPECT_EQ(RingtoneFileUtils::CopyFileUtil(oldPath, newPath), true);
    const string filePath("a", 5200);
    // 超长路径不存在，拷贝应失败
    EXPECT_FALSE(RingtoneFileUtils::CopyFileUtil(filePath, newPath));
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_GetSanboxPath_Test_001, TestSize.Level0)
{
    string uri1 = "/data/app/el2/100/base/com.ohos.ringtonelibrary.ringtonelibrarydata/files/Ringtone";
    string uri2 = "/data/local/tmp/test";
    int32_t result = GetAppSandboxPathFromUri(uri1);
    EXPECT_EQ(result, E_OK);
    result = GetAppSandboxPathFromUri(uri2);
    EXPECT_EQ(result, E_INVALID_URI);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_OpenVibrateFile_Test_001, TestSize.Level0)
{
    string vibratePath1 = "vibrate/audio.json";
    string mode = "O_WR";
    EXPECT_EQ(RingtoneFileUtils::OpenVibrateFile(vibratePath1, mode), E_ERR);
    const string vibratePath2 = "ringtone/audio.mp3";
    EXPECT_EQ(RingtoneFileUtils::OpenVibrateFile(vibratePath2, mode), E_INVALID_PATH);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_OpenVibrateFile_Test_002, TestSize.Level0)
{
    string vibratePath1 = "";
    string mode1 = "O_RDONLY";
    EXPECT_EQ(RingtoneFileUtils::OpenVibrateFile(vibratePath1, mode1), E_ERR);
    string vibratePath2 = "vibrate/audio.json";
    string mode2 = "";
    EXPECT_EQ(RingtoneFileUtils::OpenVibrateFile(vibratePath2, mode2), E_ERR);
    string vibratePath3 = "vibrate/audio.json";
    string mode3 = "O_RDWR";
    EXPECT_EQ(RingtoneFileUtils::OpenVibrateFile(vibratePath3, mode3), E_ERR);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_ParseFromUri_Test_002, TestSize.Level0)
{
    string path1 = "content://test";
    bool isTitle = false;
    string fileName1 = RingtoneFileUtils::GetFileNameFromPathOrUri(path1, isTitle);
    EXPECT_TRUE(fileName1.empty());
    string path2 = "content://title/test&data";
    string fileName2 = RingtoneFileUtils::GetFileNameFromPathOrUri(path2, isTitle);
    EXPECT_FALSE(fileName2.empty());
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_GetFileExtension_Test_001, TestSize.Level0)
{
    string path1 = "ringtone/audio.mp3";
    string extension = "mp3";
    string str1 = RingtoneFileUtils::GetFileExtension(path1);
    EXPECT_EQ(str1, extension);
    string path2 = "ringtone/audio";
    string str2 = RingtoneFileUtils::GetFileExtension(path2);
    EXPECT_EQ(str2, "");
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_UrlDecode_Test_001, TestSize.Level0)
{
    // Then: 正常解码分支，%20 解码为空格，断言精确解码结果
    EXPECT_EQ(RingtoneFileUtils::UrlDecode("a%20b"), "a b");
    EXPECT_EQ(RingtoneFileUtils::UrlDecode("%E9%93%83"), "\xe9\x93\x83");
    // Then: 非法转义分支，sscanf 解析失败时返回原串
    EXPECT_EQ(RingtoneFileUtils::UrlDecode("%"), "%");
    // Then: 无转义字符时原样返回
    EXPECT_EQ(RingtoneFileUtils::UrlDecode("plain.ogg"), "plain.ogg");
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_MoveDirectory_Test_001, TestSize.Level0)
{
    string srcDir = "/data/test/moveDirectory/src";
    string dstDir = "/data/test/moveDirectory/dst";
    int32_t result = RingtoneFileUtils::MoveDirectory(srcDir, dstDir);
    EXPECT_EQ(result, E_FAIL);

    EXPECT_TRUE(RingtoneFileUtils::CreateDirectory(srcDir));
    result = RingtoneFileUtils::MoveDirectory(srcDir, dstDir);
    EXPECT_EQ(result, E_FAIL);

    EXPECT_TRUE(RingtoneFileUtils::CreateDirectory(dstDir));
    result = RingtoneFileUtils::MoveDirectory(srcDir, dstDir);
    EXPECT_EQ(result, E_SUCCESS);

    string fileUri = "/data/test/moveDirectory/src/test.ogg";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(fileUri), E_SUCCESS);
    result = RingtoneFileUtils::MoveDirectory(srcDir, dstDir);
    EXPECT_EQ(result, E_SUCCESS);

    // 单测进程中不存在应用沙箱目录 /data/storage/el2/base/files，迁移应失败
    EXPECT_FALSE(RingtoneFileUtils::MoveRingtoneFolder());
    // 目录访问/创建接口为 void，验证调用后目录状态可被查询（不依赖异常机制）
    RingtoneFileUtils::AccessRingtoneDir();
    RingtoneFileUtils::CheckAndCreateCustomRingtoneDir();
    EXPECT_FALSE(RingtoneFileUtils::IsFileExists("/data/test/moveDirectory/src/test.ogg"));
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_GetFileExtension_Test_002, TestSize.Level0)
{
    string path = "";
    string result = RingtoneFileUtils::GetFileExtension(path);
    EXPECT_EQ(result, "");
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneUtils_ReplaceAll_Test_001, TestSize.Level0)
{
    string str = "";
    string oldValue = "old";
    string newValue = "new";
    string result = RingtoneUtils::ReplaceAll(str, oldValue, newValue);
    EXPECT_EQ(result, "");

    str = "test";
    result = RingtoneUtils::ReplaceAll(str, oldValue, newValue);
    EXPECT_EQ(result, "test");

    oldValue = "est";
    newValue = "ese";
    result = RingtoneUtils::ReplaceAll(str, oldValue, newValue);
    EXPECT_EQ(result, "tese");

    str = "test";
    oldValue = "t";
    newValue = "o";
    result = RingtoneUtils::ReplaceAll(str, oldValue, newValue);
    EXPECT_EQ(result, "oeso");

    str = "test";
    oldValue = "est";
    newValue = "est1";
    result = RingtoneUtils::ReplaceAll(str, oldValue, newValue);
    EXPECT_EQ(result, "test1");

    str = "test";
    oldValue = "est";
    newValue = "";
    result = RingtoneUtils::ReplaceAll(str, oldValue, newValue);
    EXPECT_EQ(result, "t");
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneUtils_IsNumber_Test_001, TestSize.Level0)
{
    string str = "";
    bool result = RingtoneUtils::IsNumber(str);
    EXPECT_FALSE(result);

    string longStr(MAX_SIZE + 1, '1');
    result = RingtoneUtils::IsNumber(longStr);
    EXPECT_FALSE(result);

    str = "123abc123";
    result = RingtoneUtils::IsNumber(str);
    EXPECT_FALSE(result);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_Mkdir_Test_003, TestSize.Level0)
{
    // Given: 先创建目录，第二次创建触发 EEXIST 分支，errCodePtr 捕获 errno
    const string path = "/data/local/tmp/ringtone_file_utils_mkdir_test_003";
    auto ret = RingtoneFileUtils::Mkdir(path);
    EXPECT_EQ(ret, true);
    std::shared_ptr<int> errCodePtr = std::make_shared<int>(0);
    ret = RingtoneFileUtils::Mkdir(path, errCodePtr);
    // Then: 目录已存在按成功处理，且 errCodePtr 记录 EEXIST
    EXPECT_EQ(ret, true);
    EXPECT_EQ(*errCodePtr, EEXIST);

    // Given: 父目录不存在的深层路径，mkdir 返回 ENOENT
    const string deepPath = "/data/local/tmp/ringtone_file_utils_mkdir_test_003/no_parent_dir/sub";
    *errCodePtr = 0;
    ret = RingtoneFileUtils::Mkdir(deepPath, errCodePtr);
    // Then: 创建失败返回 false，且 errCodePtr 记录 ENOENT
    EXPECT_EQ(ret, false);
    EXPECT_EQ(*errCodePtr, ENOENT);

    system(("rm -rf " + path).c_str());
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_OpenVibrateFile_Test_003, TestSize.Level1)
{
    std::string filePath(PATH_MAX + 1, 'a');
    std::string mode = RINGTONE_FILEMODE_READONLY;
    int32_t result = RingtoneFileUtils::OpenVibrateFile(filePath, mode);
    EXPECT_EQ(result, -209);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_OpenVibrateFile_Test_004, TestSize.Level1)
{
    // Given: 预置真实存在的 json 振动文件
    std::string dir = "/data/local/tmp/ringtone_file_utils_test";
    std::string filePath = dir + "/vibrate_file.json";
    std::string mode = RINGTONE_FILEMODE_READONLY;
    system(("mkdir -p " + dir).c_str());
    {
        std::ofstream ofs(filePath);
        ofs << "{}";
    }

    // When/Then: 真实存在的 json 文件以只读方式打开应返回有效文件描述符
    int32_t fd = RingtoneFileUtils::OpenVibrateFile(filePath, mode);
    EXPECT_GE(fd, 0);
    if (fd >= 0) {
        close(fd);
    }

    // When/Then: 不存在的路径（非真实路径）返回 E_ERR
    int32_t result = RingtoneFileUtils::OpenVibrateFile("/path/to/vibrate_file_not_exist.json", mode);
    EXPECT_EQ(result, E_ERR);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneUtils_MoveEL2DBToEL1DB_Test_001, TestSize.Level1)
{
    std::shared_ptr<RingtoneUtils> ringtoneutils = std::make_shared<RingtoneUtils>();
    EXPECT_NE(ringtoneutils, nullptr);
    bool ret = ringtoneutils->MoveEL2DBToEL1DB();
    EXPECT_EQ(ret, true);
    ret = ringtoneutils->SetMoveEL2DBToEL1();
    EXPECT_EQ(ret, true);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneUtils_GetFreeSize_Test_001, TestSize.Level1)
{
    system("mkdir /data/storage/el2/base");
    int64_t freeSize = RingtoneUtils::GetFreeSize();
    EXPECT_GT(freeSize, 0);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneUtils_CheckRemainSpaceMeetCondition_Test_001, TestSize.Level1)
{
    bool result = RingtoneUtils::CheckRemainSpaceMeetCondition();
    EXPECT_TRUE(result);
}

HWTEST_F(RingtoneFileUtilsTest, ringtonexcollie_CancelXCollieTimer_Test_001, TestSize.Level1)
{
    // 空 tag 会使 XCollie::SetTimer 返回 INVALID_ID，取消分支不生效；使用非空 tag 保证定时器创建成功
    std::string tag = "ringtonexcollie_CancelXCollieTimer_Test_001";
    std::shared_ptr<RingtoneXCollie> ringtonexcollie = std::make_shared<RingtoneXCollie>(tag);
    EXPECT_NE(ringtonexcollie, nullptr);
    // Given: 构造后尚未取消，isCanceled_ 初始为 false
    EXPECT_FALSE(ringtonexcollie->isCanceled_);
    // When: 首次调用取消；Then: isCanceled_ 由 false 变为 true（状态副作用断言）
    ringtonexcollie->CancelXCollieTimer();
    EXPECT_TRUE(ringtonexcollie->isCanceled_);
    // When: 重复调用取消（幂等分支）；Then: 状态保持 true
    ringtonexcollie->CancelXCollieTimer();
    EXPECT_TRUE(ringtonexcollie->isCanceled_);
    // Given: id_ 置为 INVALID_ID(-1) 且复位取消标记；When: 调用取消
    ringtonexcollie->id_ = -1;
    ringtonexcollie->isCanceled_ = false;
    // Then: INVALID_ID 守卫分支不执行取消，isCanceled_ 保持 false
    ringtonexcollie->CancelXCollieTimer();
    EXPECT_FALSE(ringtonexcollie->isCanceled_);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneUtils_CopyFileFromFd_Test_001, TestSize.Level1)
{
    string oldPath = "/data/local/tmp/test/copy_file_utils1.ogg";
    string newPath = "/data/local/tmp/test/copy_file_utils2.ogg";
    EXPECT_EQ(RingtoneFileUtils::CreateFile(oldPath), E_SUCCESS);
    int32_t fd = RingtoneFileUtils::OpenFile(oldPath, RINGTONE_FILEMODE_READONLY);
    EXPECT_GT(fd, 0);
    EXPECT_EQ(RingtoneFileUtils::CopyFileFromFd(fd, newPath), E_OK);

    RingtoneFileUtils::DeleteFile(oldPath);
    RingtoneFileUtils::DeleteFile(newPath);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneUtils_CheckFileSize_Test_001, TestSize.Level1)
{
    uint64_t maxFileSize = 1024 * 1024 * 100;
    string oldPath = "/data/local/tmp/test/check_file_size_utils1.ogg";
    EXPECT_EQ(RingtoneFileUtils::CheckFileSize(-1, maxFileSize), false);
    EXPECT_EQ(RingtoneFileUtils::CreateFile(oldPath), E_SUCCESS);
    int32_t fd = RingtoneFileUtils::OpenFile(oldPath, RINGTONE_FILEMODE_READONLY);
    EXPECT_GT(fd, 0);
    EXPECT_EQ(RingtoneFileUtils::CheckFileSize(fd, maxFileSize), true);

    RingtoneFileUtils::DeleteFile(oldPath);
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_UTCTimeSeconds_Test_001, TestSize.Level0)
{
    // Given: 固定时钟，纳秒部分非零（秒值应为截断取整而非四舍五入）
    const time_t fixedSec = 1700000000; // 2023-11-14 22:13:20 UTC
    {
        MockClockGuard guard({fixedSec, 123456789});
        // When/Then: 返回值精确等于注入时钟的秒数，纳秒被截断
        EXPECT_EQ(RingtoneFileUtils::UTCTimeSeconds(), static_cast<int64_t>(fixedSec));
    }
    {
        // Given: 边界值，tv_sec 为 0 且纳秒接近 1 秒
        MockClockGuard guard({0, 999999999});
        // When/Then: 不因纳秒进位，返回 0
        EXPECT_EQ(RingtoneFileUtils::UTCTimeSeconds(), 0);
    }
    {
        // Given: Unix 纪元前 1 秒
        MockClockGuard guard({-1, 0});
        // When/Then: 原样返回负秒值
        EXPECT_EQ(RingtoneFileUtils::UTCTimeSeconds(), -1);
    }
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_StrCreateTimeByMilliseconds_Test_001, TestSize.Level0)
{
    // Given: 非法时间戳（0 与负数）
    // When/Then: 返回空字符串
    EXPECT_EQ(RingtoneFileUtils::StrCreateTimeByMilliseconds("%Y-%m-%d %H:%M:%S", 0), "");
    EXPECT_EQ(RingtoneFileUtils::StrCreateTimeByMilliseconds("%Y-%m-%d %H:%M:%S", -1), "");
    // Given: 固定毫秒时间戳，期望值按相同时区规则（localtime）计算
    const int64_t milliSeconds = 1700000000000; // 2023-11-14 22:13:20 UTC
    time_t seconds = static_cast<time_t>(milliSeconds / 1000);
    struct tm tmInfo;
    ASSERT_NE(localtime_r(&seconds, &tmInfo), nullptr);
    char expected[64] = {0};
    strftime(expected, sizeof(expected), "%Y-%m-%d %H:%M:%S", &tmInfo);
    // When: 格式化时间
    auto strTime = RingtoneFileUtils::StrCreateTimeByMilliseconds("%Y-%m-%d %H:%M:%S", milliSeconds);
    // Then: 与本地时区期望值一致
    EXPECT_EQ(strTime, string(expected));
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_RemoveRingtoneFolder_Test_001, TestSize.Level0)
{
    // Given: 预置目录及子文件
    const string dirPath = "/data/local/tmp/test/remove_ringtone_folder";
    const string subDir = dirPath + "/sub";
    EXPECT_TRUE(RingtoneFileUtils::CreateDirectory(subDir));
    EXPECT_EQ(RingtoneFileUtils::CreateFile(subDir + "/tone.ogg"), E_SUCCESS);
    // When: 删除该目录
    RingtoneFileUtils::RemoveRingtoneFolder(dirPath);
    // Then: 目录连同内容被删除
    EXPECT_FALSE(RingtoneFileUtils::IsFileExists(dirPath));
    // When: 空路径调用应安全跳过；Then: 目录仍保持被删除状态
    RingtoneFileUtils::RemoveRingtoneFolder("");
    EXPECT_FALSE(RingtoneFileUtils::IsFileExists(dirPath));
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_IsTargetExtension_Test_001, TestSize.Level0)
{
    // When/Then: 音频/视频扩展名为目标扩展名
    EXPECT_TRUE(RingtoneFileUtils::IsTargetExtension("tone.mp3"));
    EXPECT_TRUE(RingtoneFileUtils::IsTargetExtension("tone.ogg"));
    EXPECT_TRUE(RingtoneFileUtils::IsTargetExtension("tone.mp4"));
    // When/Then: 文本/无扩展名/空路径非目标扩展名
    EXPECT_FALSE(RingtoneFileUtils::IsTargetExtension("tone.txt"));
    EXPECT_FALSE(RingtoneFileUtils::IsTargetExtension("/path/noext"));
    EXPECT_FALSE(RingtoneFileUtils::IsTargetExtension(""));
}

HWTEST_F(RingtoneFileUtilsTest, ringtoneFileUtils_CreatePreloadFolder_Test_001, TestSize.Level0)
{
    // Given: 不含 RINGTONE_CUSTOMIZED_BASE_PATH 前缀的路径
    const string wrongBase = "/data/local/tmp/test/preload_wrong_base";
    // When: 创建预置目录
    int32_t ret = RingtoneFileUtils::CreatePreloadFolder(wrongBase);
    // Then: 基础目录校验失败，返回 E_ERR
    EXPECT_EQ(ret, E_ERR);
    // Given: 基于定制铃声基础目录的子目录（基础目录已确保存在）
    system(("mkdir -p " + RINGTONE_CUSTOMIZED_BASE_PATH).c_str());
    const string preloadDir = RINGTONE_CUSTOMIZED_BASE_PATH + "/preload_test/sub";
    // When: 递归创建深层子目录
    ret = RingtoneFileUtils::CreatePreloadFolder(preloadDir);
    // Then: 创建成功且目录存在；已存在时重复创建仍返回成功
    EXPECT_EQ(ret, E_SUCCESS);
    EXPECT_TRUE(RingtoneFileUtils::IsFileExists(preloadDir));
    EXPECT_EQ(RingtoneFileUtils::CreatePreloadFolder(preloadDir), E_SUCCESS);
    // 清理
    system(("rm -rf " + RINGTONE_CUSTOMIZED_BASE_PATH + "/preload_test").c_str());
}

} // namespace Media
} // namespace OHOS
