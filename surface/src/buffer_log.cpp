/*
 * Copyright (c) 2021-2022 Huawei Device Co., Ltd.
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

#include "buffer_log.h"
#include <parameter.h>
#include <parameters.h>

namespace OHOS {
    bool SurfaceLogManager::debugSurface_ = false;

    SurfaceLogManager::SurfaceLogManager()
    {
        WatchParameter(DEBUG_GRAPHIC_LOG_FLAG, OnLogFlagChanged, nullptr);
    }

    SurfaceLogManager& SurfaceLogManager::GetInstance()
    {
        static SurfaceLogManager instance;
        return instance;
    }


    void SurfaceLogManager::OnLogFlagChanged(const char* key, const char* value, void* context)
    {
        if (strcmp(key, DEBUG_GRAPHIC_LOG_FLAG) != 0) {
            return;
        }
        std::string flag = std::string(value);
        if (flag.length() > INPUT_FLAG_MIN_LENGTH && flag.length() <= INPUT_FLAG_MAX_LENGTH
            && (flag.substr(0, INPUT_FLAG_MIN_LENGTH) == "0x" || flag.substr(0, INPUT_FLAG_MIN_LENGTH) == "0X")) {
            uint32_t logFlag = static_cast<uint32_t>(std::stoul(flag.substr(2), nullptr, NUMERICAL_BASE));
            debugSurface_ = logFlag & 0x20;
            BLOGI("The value of debugSurface_: %{public}s", debugSurface_ ? "true" : "false");
        }
    }
}