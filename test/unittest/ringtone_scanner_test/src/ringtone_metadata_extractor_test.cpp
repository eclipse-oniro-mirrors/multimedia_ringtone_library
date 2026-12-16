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

#include "ringtone_metadata_extractor_test.h"

#include <fstream>
#include <string>

#include "ability_context_impl.h"
#include "ringtone_data_manager.h"
#include "ringtone_errno.h"
#include "ringtone_log.h"
#define private public
#include "ringtone_metadata_extractor.h"
#undef private
#include "ringtone_scanner_db.h"
#include "ringtone_unittest_utils.h"

using namespace std;
using namespace OHOS;
using namespace testing::ext;

namespace OHOS {
namespace Media {
namespace {
const std::string TEST_TMP_DIR = "/data/local/tmp/ringtone_metadata_extractor_test";
// 预置测试资源：在用例内创建非音频内容的临时文件，保证被测行为可确定复现
void PrepareResourceFile(const std::string &path)
{
    system(("mkdir -p " + TEST_TMP_DIR).c_str());
    std::ofstream ofs(path);
    ofs << "not an audio file" << std::endl;
}
}

void RingtoneMetadataExtractorTest::SetUpTestCase()
{
    auto stageContext = std::make_shared<AbilityRuntime::ContextImpl>();
    auto abilityContextImpl = std::make_shared<OHOS::AbilityRuntime::AbilityContextImpl>();
    abilityContextImpl->SetStageContext(stageContext);
    auto ret = RingtoneDataManager::GetInstance()->Init(abilityContextImpl);
    EXPECT_EQ(ret, E_OK);
}

void RingtoneMetadataExtractorTest::TearDownTestCase()
{
    auto dataManager = RingtoneDataManager::GetInstance();
    EXPECT_NE(dataManager, nullptr);
    dataManager->ClearRingtoneDataMgr();
}

// SetUp:Execute before each test case
void RingtoneMetadataExtractorTest::SetUp() {}

void RingtoneMetadataExtractorTest::TearDown(void) {}

HWTEST_F(RingtoneMetadataExtractorTest, metadataExtractor_Extract_test_001, TestSize.Level0)
{
    // Given: 预置真实存在的非音频文件，行为可确定复现
    const std::string resPath = TEST_TMP_DIR + "/extract_test_001.ogg";
    PrepareResourceFile(resPath);
    unique_ptr<RingtoneMetadata> data = make_unique<RingtoneMetadata>();
    data->SetMediaType(static_cast<RingtoneMediaType>(RINGTONE_MEDIA_TYPE_AUDIO));
    data->SetData(resPath);
    int32_t ret = RingtoneMetadataExtractor::Extract(data);
    // 真机 AVMetadataHelper::SetSource 对真实存在的文件返回 0，整体提取应返回 E_OK
    EXPECT_EQ(ret, E_OK);
}

HWTEST_F(RingtoneMetadataExtractorTest, metadataExtractor_Extract_test_002, TestSize.Level0)
{
    // Given: 不存在的路径，PathToRealPath 失败，行为可确定复现
    const std::string resPath = TEST_TMP_DIR + "/extract_test_002_not_exist.ogg";
    unique_ptr<RingtoneMetadata> data = make_unique<RingtoneMetadata>();
    data->SetMediaType(static_cast<RingtoneMediaType>(RINGTONE_MEDIA_TYPE_INVALID));
    data->SetData(resPath);
    int32_t ret = RingtoneMetadataExtractor::Extract(data);
    // 路径不存在（非真实路径），应返回 E_AVMETADATA
    EXPECT_EQ(ret, E_AVMETADATA);
}

HWTEST_F(RingtoneMetadataExtractorTest, metadataExtractor_FillExtractedMetadata_test_001, TestSize.Level0)
{
    // Given: 直接构造空的提取结果与元数据对象（确定性输入，无外部资源依赖）
    unique_ptr<RingtoneMetadata> data = make_unique<RingtoneMetadata>();
    const int modifiedTime = 11;
    data->SetMediaType(static_cast<RingtoneMediaType>(RINGTONE_MEDIA_TYPE_AUDIO));
    data->SetData(TEST_TMP_DIR + "/fill_extracted_test_001.ogg");
    data->SetDateModified(static_cast<int64_t>(modifiedTime));
    unordered_map<int32_t, std::string> resultMap;
    resultMap = { { Media::AV_KEY_DURATION, "" }, { Media::AV_KEY_DATE_TIME_FORMAT, "" },
        { Media::AV_KEY_MIME_TYPE, "" }, { Media::AV_KEY_TITLE, "" } };
    RingtoneMetadataExtractor::FillExtractedMetadata(resultMap, data);
    // Then: 空结果不写 title/mime，dateTaken 回退为 dateModified/1000
    EXPECT_EQ(data->GetTitle(), "");
    EXPECT_EQ(data->GetMimeType(), "");
    EXPECT_EQ(data->GetDateTaken(), static_cast<int64_t>(modifiedTime) / 1000);
}

HWTEST_F(RingtoneMetadataExtractorTest, metadataExtractor_FillExtractedMetadata_test_002, TestSize.Level0)
{
    // Given: 构造非空的提取结果（确定性输入）
    unique_ptr<RingtoneMetadata> data = make_unique<RingtoneMetadata>();
    const int modifiedTime = 13;
    data->SetMediaType(static_cast<RingtoneMediaType>(RINGTONE_MEDIA_TYPE_AUDIO));
    data->SetData(TEST_TMP_DIR + "/fill_extracted_test_002.ogg");
    data->SetDateModified(static_cast<int64_t>(modifiedTime));
    unordered_map<int32_t, std::string> resultMap;
    resultMap = { { Media::AV_KEY_DURATION, "a" }, { Media::AV_KEY_DATE_TIME_FORMAT, "a" },
        { Media::AV_KEY_MIME_TYPE, "a" }, { Media::AV_KEY_TITLE, "a" } };
    RingtoneMetadataExtractor::FillExtractedMetadata(resultMap, data);
    EXPECT_EQ(data->GetTitle(), "a");
    EXPECT_EQ(data->GetMimeType(), "a");
    const string timeKey = "2021-10-1 15:00:00";
    resultMap = { { Media::AV_KEY_DURATION, "a" }, { Media::AV_KEY_DATE_TIME_FORMAT,  timeKey},
        { Media::AV_KEY_MIME_TYPE, "a" }, { Media::AV_KEY_TITLE, "a" } };
    RingtoneMetadataExtractor::FillExtractedMetadata(resultMap, data);
    EXPECT_EQ(data->GetTitle(), "a");
}

HWTEST_F(RingtoneMetadataExtractorTest, metadataExtractor_ExtractAudioMetadata_test_001, TestSize.Level0)
{
    // Given: 预置真实存在的非音频文件
    const std::string resPath = TEST_TMP_DIR + "/extract_audio_test_001.ogg";
    PrepareResourceFile(resPath);
    unique_ptr<RingtoneMetadata> data = make_unique<RingtoneMetadata>();
    data->SetMediaType(static_cast<RingtoneMediaType>(RINGTONE_MEDIA_TYPE_AUDIO));
    data->SetData(resPath);
    // 真机 AVMetadataHelper::SetSource 对真实存在的文件返回 0，应返回 E_OK
    int32_t ret = RingtoneMetadataExtractor::ExtractAudioMetadata(data);
    EXPECT_EQ(ret, E_OK);
    // When: 路径不存在（非真实路径） Then: 返回 E_AVMETADATA
    data->SetData(TEST_TMP_DIR + "/extract_audio_test_001_not_exist.ogg");
    ret = RingtoneMetadataExtractor::ExtractAudioMetadata(data);
    EXPECT_EQ(ret, E_AVMETADATA);
}

HWTEST_F(RingtoneMetadataExtractorTest, metadataExtractor_FillExtractedMetadata_test_003, TestSize.Level0)
{
    // Given: 构造含负数时长与越界时间的提取结果（确定性输入）
    unique_ptr<RingtoneMetadata> data = make_unique<RingtoneMetadata>();
    unordered_map<int32_t, std::string> resultMap;
    const string timeKey = "1600-01-01 00:00:00";
    resultMap = { { Media::AV_KEY_DURATION, "-123456" }, { Media::AV_KEY_DATE_TIME_FORMAT,  timeKey},
        { Media::AV_KEY_MIME_TYPE, "a" }, { Media::AV_KEY_TITLE, "a" } };
    RingtoneMetadataExtractor::FillExtractedMetadata(resultMap, data);
    // Then: 非空 title/mime 被写入，负数时长被解析写入
    EXPECT_EQ(data->GetTitle(), "a");
    EXPECT_EQ(data->GetMimeType(), "a");
    EXPECT_EQ(data->GetDuration(), -123456);
}

} // namespace Media
} // namespace OHOS
