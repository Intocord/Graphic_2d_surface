/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#include "image_cache_cleaner.h"

namespace OHOS {

namespace {
constexpr int32_t WAIT_FENCE_TIME_OUT = 3000; // 3000ms
}

ImageCacheCleaner& ImageCacheCleaner::GetInstance()
{
    static ImageCacheCleaner instance;
    return instance;
}

void ImageCacheCleaner::SetReleaseFence(uint32_t sequenceNumber, const sptr<SyncFence>& releaseFence)
{
    if (releaseFence == nullptr || !releaseFence->IsValid()) {
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    releaseFences_[sequenceNumber] = releaseFence;
}

void ImageCacheCleaner::CleanCache(uint32_t sequenceNumber)
{
    sptr<SyncFence> fence;
    std::function<void(uint32_t)> cleanupCopy;
    std::function<void(uint32_t)> uniCleanupCopy;
    
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = releaseFences_.find(sequenceNumber);
        if (it != releaseFences_.end()) {
            fence = it->second;
            releaseFences_.erase(it);
        }
        cleanupCopy = cleanupCallback_;
        uniCleanupCopy = uniCleanupCallback_;
    }

    // Wait for release fence if it exists
    if (fence != nullptr && fence->IsValid()) {
        fence->Wait(WAIT_FENCE_TIME_OUT);
    }
    
    // Execute callbacks outside the lock
    if (cleanupCopy) {
        cleanupCopy(sequenceNumber);
    }
    if (uniCleanupCopy) {
        uniCleanupCopy(sequenceNumber);
    }
}

void ImageCacheCleaner::SetCleanupCallback(std::function<void(uint32_t)> callback, bool isForUniRedraw)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (isForUniRedraw) {
        uniCleanupCallback_ = std::move(callback);
    } else {
        cleanupCallback_ = std::move(callback);
    }
}

} // namespace OHOS