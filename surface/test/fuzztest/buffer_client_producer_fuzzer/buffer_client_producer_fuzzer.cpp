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

#include "buffer_client_producer_fuzzer.h"

#include <chrono>
#include <thread>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>
#include <errno.h>
#include <iservice_registry.h>
#include <surface.h>
#include <buffer_extra_data_impl.h>
#include <buffer_client_producer.h>
#include <buffer_queue_producer.h>
#include "data_generate.h"
#include "sync_fence.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"

namespace OHOS {
namespace {
static inline BufferFlushConfigWithDamages flushConfig = {
    .damages = {
        {
            .w = 0x100,
            .h = 0x100,
        }
    },
};
static inline sptr<IRemoteObject> robj = nullptr;
static inline sptr<IBufferProducer> bufferClientProducer_ = nullptr;
static inline std::vector<uint32_t> deletingBuffers;
static inline pid_t pid = 0;
static inline int pipeFd[2] = {};
static inline int pipe1Fd[2] = {};
static inline int32_t systemAbilityID = 345135;
static inline sptr<BufferExtraData> bedata = new BufferExtraDataImpl;
}
void InitNativeTokenInfo()
{
    uint64_t tokenId;
    const char *perms[2];
    perms[0] = "ohos.permission.DISTRIBUTED_DATASYNC";
    perms[1] = "ohos.permission.CAMERA";
    NativeTokenInfoParams infoInstance = {
        .dcapsNum = 0,
        .permsNum = 2,
        .aclsNum = 0,
        .dcaps = NULL,
        .perms = perms,
        .acls = NULL,
        .processName = "dcamera_client_demo",
        .aplStr = "system_basic",
    };
    tokenId = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId);
    (void)Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));  // wait 50ms
}
void Init()
{
    if (pipe(pipeFd) < 0) {
        exit(1);
    }
    if (pipe(pipe1Fd) < 0) {
        exit(0);
    }
    pid = fork();
    if (pid < 0) {
        exit(1);
    }
    if (pid == 0) {
        InitNativeTokenInfo();
        sptr<BufferQueue> bq = new BufferQueue("test");
        sptr<BufferQueueProducer> bqp = new BufferQueueProducer(bq);
        sptr<IBufferConsumerListener> listener = new BufferConsumerListener();
        bq->RegisterConsumerListener(listener);
        auto sam = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
        sam->AddSystemAbility(systemAbilityID, bqp);
        close(pipeFd[1]);
        close(pipe1Fd[0]);
        char buf[10] = "start";
        write(pipe1Fd[1], buf, sizeof(buf));
        sleep(0);
        read(pipeFd[0], buf, sizeof(buf));
        sam->RemoveSystemAbility(systemAbilityID);
        close(pipeFd[0]);
        close(pipe1Fd[1]);
        exit(0);
    } else {
        close(pipeFd[0]);
        close(pipe1Fd[1]);
        char buf[10];
        read(pipe1Fd[0], buf, sizeof(buf));
        auto sam = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
        robj = sam->GetSystemAbility(systemAbilityID);
        bufferClientProducer_ = iface_cast<IBufferProducer>(robj);
    }
}

void BufferClientProducerFuzzTest()
{
    // get data
    std::string name = GetStringFromData(STR_LEN);
    uint32_t queueSize = GetData<uint32_t>();
    uint64_t usage = GetData<uint64_t>();
    GraphicTransformType transform = GetData<GraphicTransformType >();
    uint32_t sequence = GetData<uint32_t>();
    std::vector<GraphicHDRMetaData> metaData;
    for (int i = 0; i < 10; i++) { // add 10 elements to the vector
        GraphicHDRMetaData hDRMetaData = GetData<GraphicHDRMetaData>();
        metaData.push_back(hDRMetaData);
    }
    GraphicHDRMetadataKey key = GetData<GraphicHDRMetadataKey>();
    std::vector<uint8_t> metaDataSet;
    for (int i = 0; i < 10; i++) { // add 10 elements to the vector
        uint8_t metaDataElement = GetData<uint8_t>();
        metaDataSet.push_back(metaDataElement);
    }
    std::string result = GetStringFromData(STR_LEN);
    uint32_t reserveInts = GetData<uint32_t>() % 0x100000; // no more than 0x100000
    OHSurfaceSource sourceType = GetData<OHSurfaceSource>();
    std::string appFrameworkType = GetStringFromData(STR_LEN);

    // test
    bufferClientProducer_->SetQueueSize(queueSize);
    bufferClientProducer_->SetDefaultUsage(usage);
    bufferClientProducer_->SetTransform(transform);
    bufferClientProducer_->SetMetaData(sequence, metaData);
    bufferClientProducer_->SetMetaDataSet(sequence, key, metaDataSet);
    bufferClientProducer_->GoBackground();
    GraphicExtDataHandle *handle = AllocExtDataHandle(reserveInts);
    sptr<SurfaceTunnelHandle> tunnelHandle = new SurfaceTunnelHandle();
    tunnelHandle->SetHandle(handle);
    bufferClientProducer_->SetTunnelHandle(handle);
    FreeExtDataHandle(handle);
    bufferClientProducer_->SetSurfaceSourceType(sourceType);
    bufferClientProducer_->SetSurfaceAppFrameworkType(appFrameworkType);
    ScalingMode mode = GetData<ScalingMode>();
    bufferClientProducer_->SetScalingMode(mode);
    bufferClientProducer_->SetScalingMode(sequence, mode);
    bool bufferHold = GetData<bool>();
    bufferClientProducer_->SetBufferHold(bufferHold);
    int64_t time = 0;
    GraphicPresentTimestampType timestampType = GetData<GraphicPresentTimestampType>();
    bufferClientProducer_->GetPresentTimestamp(sequence, timestampType, time);
}

bool DoSomethingInterestingWithMyAPI(const uint8_t* data, size_t size)
{
    if (data == nullptr) {
        return false;
    }
    // initialize
    g_data = data;
    g_size = size;
    g_pos = 0;

    BufferRequestConfig requestConfig = GetData<BufferRequestConfig>();
    OnDeleteBufferFunc deleteBufferFunc;
    sptr<OHOS::SurfaceBuffer> buffer = new SurfaceBufferImpl(GetData<uint32_t>());
    OnReleaseFunc onBufferRelease = nullptr;
    sptr<IProducerListener> listener = new BufferReleaseProducerListener(onBufferRelease);
    bufferClientProducer_->RegisterReleaseListener(listener);
    sptr<BufferExtraData> bedata = new BufferExtraDataImpl;
    BufferClientProducer::RequestBufferReturnValue retval;
    bufferClientProducer_->RequestBuffer(requestConfig, bedata, retval);
    std::vector<sptr<BufferExtraData>> bedatas;
    std::vector<BufferClientProducer::RequestBufferReturnValue> retvalues;
    size = GetData<uint8_t>();
    retvalues.resize(size);
    for (size_t i = 0; i < size; i++) {
        bedatas.emplace_back(new BufferExtraDataImpl);
    }
    bufferClientProducer_->RequestBuffers(requestConfig, bedatas, retvalues);
    ProducerInitInfo info;
    bufferClientProducer_->GetProducerInitInfo(info);
    uint32_t sequence = GetData<uint32_t>();
    bufferClientProducer_->CancelBuffer(sequence, bedata);
    sptr<SyncFence> syncFence = SyncFence::INVALID_FENCE;
    bufferClientProducer_->FlushBuffer(sequence, bedata, syncFence, flushConfig);
    std::vector<uint32_t> sequences;
    for (size_t i = 0; i < retvalues.size(); i++) {
        sequences.emplace_back(GetData<uint32_t>());
    }
    std::vector<sptr<SyncFence>> syncFences;
    for (size_t i = 0; i < retvalues.size(); i++) {
        syncFences.emplace_back(new SyncFence(GetData<uint32_t>()));
    }
    std::vector<BufferFlushConfigWithDamages> flushConfigs;
    flushConfigs.resize(sequences.size());
    bufferClientProducer_->FlushBuffers(sequences, bedatas, syncFences, flushConfigs);
    bool cleanAll = GetData<bool>();
    bufferClientProducer_->CleanCache(cleanAll);
    bufferClientProducer_->AttachBufferToQueue(buffer);
    bufferClientProducer_->DetachBufferFromQueue(buffer);
    int32_t timeout = GetData<int32_t>();
    bufferClientProducer_->AttachBuffer(buffer, timeout);
    bufferClientProducer_->DetachBuffer(buffer);
    bufferClientProducer_->GetUniqueId();
    float matrix[16] = {0};
    bool isUseNewMatrix = GetData<bool>();
    bufferClientProducer_->GetLastFlushedBuffer(buffer, syncFence, matrix, isUseNewMatrix);
    bufferClientProducer_->AttachBufferToQueue(buffer);
    bufferClientProducer_->DetachBufferFromQueue(buffer);
    bufferClientProducer_->GetQueueSize();
    uint32_t queueSize = GetData<uint32_t>();
    bufferClientProducer_->SetQueueSize(queueSize);
    bufferClientProducer_->GetNativeSurface();
    std::string name = "";
    bufferClientProducer_->GetName(name);
    uint64_t uniqueId = 0;
    bufferClientProducer_->GetNameAndUniqueId(name, uniqueId);
    bufferClientProducer_->GetDefaultWidth();
    bufferClientProducer_->GetDefaultHeight();
    uint64_t usage = GetData<uint64_t>();
    bufferClientProducer_->SetDefaultUsage(usage);
    bufferClientProducer_->GetDefaultUsage();
    bufferClientProducer_->Connect();
    bufferClientProducer_->Disconnect();
    GraphicTransformType transformType = GetData<GraphicTransformType>();
    bufferClientProducer_->SetTransform(transformType);
    bufferClientProducer_->GetTransform(transformType);
    GraphicTransformType hint;
    std::vector<BufferVerifyAllocInfo> allocInfos;
    std::vector<bool> supporteds;
    bufferClientProducer_->IsSupportedAlloc(allocInfos, supporteds);
    bufferClientProducer_->SetTransformHint(transformType);
    bufferClientProducer_->GetTransformHint(hint);
    OHSurfaceSource sourceType;
    bufferClientProducer_->GetSurfaceSourceType(sourceType);
    float brightness = GetData<float>();
    bufferClientProducer_->SetHdrWhitePointBrightness(brightness);
    BufferClientProducerFuzzTest();
    bufferClientProducer_->UnRegisterReleaseListener();
    return true;
}
}
/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* Run your code on data */
    OHOS::DoSomethingInterestingWithMyAPI(data, size);
    return 0;
}


