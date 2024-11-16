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
#ifndef IMAGE_CACHE_CLEANER_H
#define IMAGE_CACHE_CLEANER_H
#include <functional>
#include <mutex>
#include <unordered_map>
#include "sync_fence.h"

namespace OHOS {
class ImageCacheCleaner {
public:
    static ImageCacheCleaner& GetInstance();
    
    /*
     * @brief Set release fence for a specific buffer
     * @param sequenceNumber The sequence number of the buffer
     * @param releaseFence The release fence to be set
     */
    void SetReleaseFence(uint32_t sequenceNumber, const sptr<SyncFence>& releaseFence);

    /*
     * @brief Clean cache immediately for the specified buffer
     * @param sequenceNumber The sequence number of the buffer to be cleaned
     */
    void CleanCache(uint32_t sequenceNumber);
    
    /*
     * @brief Set callback function for cache cleanup
     * @param callback The callback function to be called when cleaning cache
     */
    void SetCleanupCallback(std::function<void(uint32_t)> callback, bool isForUniRedraw);
    
    ImageCacheCleaner(const ImageCacheCleaner&) = delete;
    ImageCacheCleaner& operator=(const ImageCacheCleaner&) = delete;

private:
    ImageCacheCleaner() = default;
    ~ImageCacheCleaner() = default;
    
    std::mutex mutex_;
    std::function<void(uint32_t)> cleanupCallback_;
    std::function<void(uint32_t)> uniCleanupCallback_;
    std::unordered_map<uint32_t, sptr<SyncFence>> releaseFences_;
};
} // namespace OHOS
#endif // IMAGE_CACHE_CLEANER_H