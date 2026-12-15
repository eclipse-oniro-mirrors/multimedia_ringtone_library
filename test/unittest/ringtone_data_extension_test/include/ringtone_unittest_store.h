/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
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

#ifndef RINGTONE_UNITTEST_STORE_H
#define RINGTONE_UNITTEST_STORE_H

#include <memory>

namespace OHOS {
namespace Media {
class RingtoneUnistore;

// g_uniStore 定义于编入测试目标的 ringtone_data_manager.cpp（隐藏符号，测试目标内静态解析），
// 本套件各测试文件通过该头文件共享同名全局变量引用
extern std::shared_ptr<RingtoneUnistore> g_uniStore;
} // namespace Media
} // namespace OHOS
#endif // RINGTONE_UNITTEST_STORE_H
