#include <jni.h>
#include <string>
#include <atomic>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <oboe/Oboe.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <mutex>

#ifndef JNIEXPORT
#define JNIEXPORT
#endif

#ifndef JNICALL
#define JNICALL
#endif

namespace {

AAssetManager* gAssetManager = nullptr;
jobject gAssetManagerGlobalRef = nullptr;
std::mutex gAssetManagerMutex;

constexpr int kMaxLayers = 6;
constexpr int kMaxEvents = 64; // power of two

enum class EventType : uint8_t {
    Crossfade,
    StartTransport,
    StopTransport,
    PauseTransport,
    ResumeTransport
};

struct Event {
    EventType type;
    int32_t layer;
    float value;
};

class LockFreeEventQueue {
public:
    LockFreeEventQueue() {
        std::memset(buffer_.data(), 0, sizeof(buffer_));
        head_.store(0, std::memory_order_relaxed);
        tail_.store(0, std::memory_order_relaxed);
    }

    bool push(const Event& event) {
        uint32_t currentTail = tail_.load(std::memory_order_relaxed);
        uint32_t nextTail = (currentTail + 1) & kQueueMask;
        if (nextTail == head_.load(std::memory_order_acquire)) {
            return false; // full
        }
        buffer_[currentTail & kQueueMask] = event;
        tail_.store(nextTail, std::memory_order_release);
        return true;
    }

    bool pop(Event& event) {
        uint32_t currentHead = head_.load(std::memory_order_relaxed);
        if (currentHead == tail_.load(std::memory_order_acquire)) {
            return false; // empty
        }
        event = buffer_[currentHead & kQueueMask];
        head_.store(currentHead + 1, std::memory_order_release);
        return true;
    }

private:
    static constexpr uint32_t kQueueMask = kMaxEvents - 1;
    std::array<Event, kMaxEvents> buffer_;
    std::atomic<uint32_t> head_;
    std::atomic<uint32_t> tail_;
};

struct AudioSample {
    int sampleRate = 0;
    int channels = 1;
    uint32_t loopStartFrame = 0;
    uint32_t loopEndFrame = 0;
    std::vector<float> pcm;
};

std::shared_ptr<AudioSample> DecodeWav(
        const std::vector<uint8_t>& data,
        float loopStartSeconds,
        float loopEndSeconds) {
    if (data.size() < 44) return nullptr;
    if (std::memcmp(data.data(), "RIFF", 4) != 0 ||
        std::memcmp(data.data() + 8, "WAVE", 4) != 0) {
        return nullptr;
    }

    size_t pos = 12;
    bool foundFmt = false;
    bool foundData = false;
    uint16_t audioFormat = 0;
    uint16_t numChannels = 1;
    uint32_t sampleRate = 0;
    uint16_t bitsPerSample = 16;
    const uint8_t* pcmData = nullptr;
    size_t pcmDataSize = 0;

    while (pos + 8 <= data.size()) {
        char chunkId[4];
        uint32_t chunkSize;
        std::memcpy(chunkId, data.data() + pos, 4);
        std::memcpy(&chunkSize, data.data() + pos + 4, 4);
        if (chunkSize > data.size() - pos - 8) break;
        pos += 8;

        if (std::memcmp(chunkId, "fmt ", 4) == 0) {
            if (chunkSize < 16) return nullptr;
            std::memcpy(&audioFormat, data.data() + pos, 2);
            std::memcpy(&numChannels, data.data() + pos + 2, 2);
            std::memcpy(&sampleRate, data.data() + pos + 4, 4);
            std::memcpy(&bitsPerSample, data.data() + pos + 14, 2);
            foundFmt = true;
        } else if (std::memcmp(chunkId, "data", 4) == 0) {
            pcmData = data.data() + pos;
            pcmDataSize = chunkSize;
            foundData = true;
            break;
        }

        pos += chunkSize;
        if (chunkSize % 2 == 1) pos++;
    }

    if (!foundFmt || !foundData || audioFormat != 1) return nullptr;
    if (numChannels != 1 && numChannels != 2) return nullptr;
    if (pcmDataSize == 0) return nullptr;

    auto sample = std::make_shared<AudioSample>();
    sample->sampleRate = sampleRate;
    sample->channels = numChannels;

    uint32_t totalFrames = (uint32_t)(pcmDataSize / ((bitsPerSample / 8) * numChannels));
    if (totalFrames == 0) return nullptr;

    float loopStart = loopStartSeconds > 0.0f ? loopStartSeconds * sampleRate : 0.0f;
    float loopEnd = loopEndSeconds > 0.0f ? loopEndSeconds * sampleRate : (float)totalFrames;
    if (loopEnd <= loopStart) loopEnd = (float)totalFrames;
    if (loopStart >= totalFrames) loopStart = 0.0f;
    if (loopEnd > totalFrames) loopEnd = (float)totalFrames;
    sample->loopStartFrame = (uint32_t)loopStart;
    sample->loopEndFrame = (uint32_t)loopEnd;

    sample->pcm.reserve((size_t)totalFrames * numChannels);
    for (uint32_t i = 0; i < totalFrames; ++i) {
        for (int c = 0; c < numChannels; ++c) {
            float val = 0.0f;
            if (bitsPerSample == 16) {
                int16_t pcm;
                size_t offset = ((size_t)i * numChannels + c) * 2;
                std::memcpy(&pcm, pcmData + offset, 2);
                val = pcm / 32768.0f;
            } else if (bitsPerSample == 8) {
                uint8_t pcm = pcmData[((size_t)i * numChannels + c)];
                val = (pcm - 128) / 128.0f;
            } else if (bitsPerSample == 32) {
                float pcm;
                size_t offset = ((size_t)i * numChannels + c) * 4;
                std::memcpy(&pcm, pcmData + offset, 4);
                val = pcm;
            } else if (bitsPerSample == 24) {
                uint8_t b0 = pcmData[((size_t)i * numChannels + c) * 3];
                uint8_t b1 = pcmData[((size_t)i * numChannels + c) * 3 + 1];
                uint8_t b2 = pcmData[((size_t)i * numChannels + c) * 3 + 2];
                int32_t pcm = b0 | (b1 << 8) | (b2 << 16);
                if (pcm & 0x800000) pcm |= 0xFF000000;
                val = pcm / 8388608.0f;
            } else {
                return nullptr;
            }
            sample->pcm.push_back(val);
        }
    }

    return sample;
}

class OboeAudioEngine : public oboe::AudioStreamDataCallback {
public:
    OboeAudioEngine() {
        for (int i = 0; i < kMaxLayers; ++i) {
            gain_[i].store(1.0f, std::memory_order_relaxed);
            pan_[i].store(0.0f, std::memory_order_relaxed); // -1 left to +1 right
            reverbSend_[i].store(0.0f, std::memory_order_relaxed);
            fadeTarget_[i].store(1.0f, std::memory_order_relaxed);
            crossfadeTarget_[i].store(1.0f, std::memory_order_relaxed);
        }
        isPlaying_.store(false, std::memory_order_relaxed);
        isPaused_.store(false, std::memory_order_relaxed);
        stopRequested_.store(false, std::memory_order_relaxed);
    }

    ~OboeAudioEngine() {
        close();
    }

    bool open() {
        oboe::AudioStreamBuilder builder;
        builder.setDirection(oboe::Direction::Output)
            ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
            ->setSharingMode(oboe::SharingMode::Exclusive)
            ->setFormat(oboe::AudioFormat::Float)
            ->setChannelCount(oboe::ChannelCount::Stereo)
            ->setSampleRate(48000)
            ->setDataCallback(this);
        oboe::Result result = builder.openStream(stream_);
        return result == oboe::Result::OK && stream_ != nullptr;
    }

    bool start() {
        if (!stream_) return false;
        if (isPlaying_.load(std::memory_order_acquire) && !isPaused_.load(std::memory_order_acquire)) {
            return true;
        }
        isPlaying_.store(true, std::memory_order_release);
        isPaused_.store(false, std::memory_order_release);
        stopRequested_.store(false, std::memory_order_release);
        return stream_->requestStart() == oboe::Result::OK;
    }

    bool pause() {
        if (!stream_) return false;
        if (isPaused_.load(std::memory_order_acquire)) return true;
        isPaused_.store(true, std::memory_order_release);
        return stream_->requestPause() == oboe::Result::OK;
    }

    bool resume() {
        if (!stream_) return false;
        if (!isPaused_.load(std::memory_order_acquire)) return true;
        isPaused_.store(false, std::memory_order_release);
        return stream_->requestStart() == oboe::Result::OK;
    }

    bool stop() {
        if (!stream_) return false;
        if (!isPlaying_.load(std::memory_order_acquire) && !isPaused_.load(std::memory_order_acquire) && stopRequested_.load(std::memory_order_acquire)) {
            return true;
        }
        stopRequested_.store(true, std::memory_order_release);
        isPlaying_.store(false, std::memory_order_release);
        isPaused_.store(false, std::memory_order_release);
        return stream_->requestStop() == oboe::Result::OK;
    }

    bool close() {
        if (stream_) {
            oboe::Result result = stream_->close();
            stream_.reset();
            return result == oboe::Result::OK;
        }
        return true;
    }

    // Parameter setters may be called from any non-audio thread.
    void setGain(int layer, float value) {
        if (layer >= 0 && layer < kMaxLayers) {
            gain_[layer].store(value, std::memory_order_release);
        }
    }

    void setPan(int layer, float value) {
        if (layer >= 0 && layer < kMaxLayers) {
            pan_[layer].store(value, std::memory_order_release);
        }
    }

    void setReverbSend(int layer, float value) {
        if (layer >= 0 && layer < kMaxLayers) {
            reverbSend_[layer].store(value, std::memory_order_release);
        }
    }

    void setFadeTarget(int layer, float value) {
        if (layer >= 0 && layer < kMaxLayers) {
            fadeTarget_[layer].store(value, std::memory_order_release);
        }
    }

    void setCrossfadeTarget(int layer, float value) {
        if (layer >= 0 && layer < kMaxLayers) {
            crossfadeTarget_[layer].store(value, std::memory_order_release);
        }
    }

    bool loadLayerAsset(int layer, const std::string& assetPath,
                        float loopStartSeconds, float loopEndSeconds) {
        if (layer < 0 || layer >= kMaxLayers) return false;
        if (isPlaying_.load(std::memory_order_acquire)) return false;

        std::lock_guard<std::mutex> lock(loadMutex_);
        std::lock_guard<std::mutex> assetLock(gAssetManagerMutex);
        if (!gAssetManager) return false;

        AAsset* asset = AAssetManager_open(gAssetManager, assetPath.c_str(), AASSET_MODE_BUFFER);
        if (!asset) return false;

        const void* buffer = AAsset_getBuffer(asset);
        off_t length = AAsset_getLength(asset);
        if (!buffer || length <= 0) {
            AAsset_close(asset);
            return false;
        }

        std::vector<uint8_t> wavData(length);
        std::memcpy(wavData.data(), buffer, length);
        AAsset_close(asset);

        auto sample = DecodeWav(wavData, loopStartSeconds, loopEndSeconds);
        if (!sample) return false;

        samples_[layer] = sample;
        sourcePos_[layer] = 0.0;
        return true;
    }

    bool queueCrossfade(int layer, float target) {
        Event e{EventType::Crossfade, layer, target};
        return eventQueue_.push(e);
    }

    bool queueStartTransport() {
        Event e{EventType::StartTransport, 0, 0.0f};
        return eventQueue_.push(e);
    }

    bool queueStopTransport() {
        Event e{EventType::StopTransport, 0, 0.0f};
        return eventQueue_.push(e);
    }

    bool queuePauseTransport() {
        Event e{EventType::PauseTransport, 0, 0.0f};
        return eventQueue_.push(e);
    }

    bool queueResumeTransport() {
        Event e{EventType::ResumeTransport, 0, 0.0f};
        return eventQueue_.push(e);
    }

    oboe::DataCallbackResult onAudioReady(oboe::AudioStream *audioStream, void *audioData, int32_t numFrames) override {
        // Process queued events without locks.
        Event event;
        while (eventQueue_.pop(event)) {
            switch (event.type) {
                case EventType::Crossfade:
                    if (event.layer >= 0 && event.layer < kMaxLayers) {
                        crossfadeTarget_[event.layer].store(event.value, std::memory_order_release);
                    }
                    break;
                case EventType::StartTransport:
                    isPlaying_.store(true, std::memory_order_release);
                    isPaused_.store(false, std::memory_order_release);
                    stopRequested_.store(false, std::memory_order_release);
                    break;
                case EventType::StopTransport:
                    stopRequested_.store(true, std::memory_order_release);
                    isPlaying_.store(false, std::memory_order_release);
                    isPaused_.store(false, std::memory_order_release);
                    break;
                case EventType::PauseTransport:
                    isPaused_.store(true, std::memory_order_release);
                    break;
                case EventType::ResumeTransport:
                    isPaused_.store(false, std::memory_order_release);
                    break;
            }
        }

        float *floatData = static_cast<float *>(audioData);

        bool playing = isPlaying_.load(std::memory_order_acquire);
        bool paused = isPaused_.load(std::memory_order_acquire);

        int streamSampleRate = audioStream->getSampleRate();
        int streamChannels = audioStream->getChannelCount();

        if (!playing || paused) {
            std::memset(floatData, 0, sizeof(float) * numFrames * streamChannels);
            return oboe::DataCallbackResult::Continue;
        }

        if (streamChannels != 2) {
            std::memset(floatData, 0, sizeof(float) * numFrames * streamChannels);
            return oboe::DataCallbackResult::Continue;
        }

        for (int frame = 0; frame < numFrames; ++frame) {
            float outLeft = 0.0f;
            float outRight = 0.0f;

            for (int layer = 0; layer < kMaxLayers; ++layer) {
                auto sample = samples_[layer];
                if (!sample || sample->pcm.empty()) continue;

                double srcPos = sourcePos_[layer];
                double ratio = (double)sample->sampleRate / streamSampleRate;
                uint32_t i0 = (uint32_t)srcPos;
                double frac = srcPos - i0;

                uint32_t loopStart = sample->loopStartFrame;
                uint32_t loopEnd = sample->loopEndFrame;
                if (loopEnd == 0) loopEnd = (uint32_t)(sample->pcm.size() / sample->channels);
                if (i0 >= loopEnd) i0 = loopStart;
                uint32_t i1 = i0 + 1;
                if (i1 >= loopEnd) i1 = loopStart;

                float gain = gain_[layer].load(std::memory_order_relaxed);
                float panValue = pan_[layer].load(std::memory_order_relaxed);
                float panNorm = (panValue + 1.0f) * 0.5f;
                float leftPanGain = std::sqrt(1.0f - panNorm);
                float rightPanGain = std::sqrt(panNorm);
                float leftGain = gain * leftPanGain;
                float rightGain = gain * rightPanGain;

                if (sample->channels == 1) {
                    float s0 = sample->pcm[i0];
                    float s1 = sample->pcm[i1];
                    float mono = s0 + (s1 - s0) * (float)frac;
                    outLeft += mono * leftGain;
                    outRight += mono * rightGain;
                } else {
                    size_t base0 = (size_t)i0 * 2;
                    size_t base1 = (size_t)i1 * 2;
                    float l0 = sample->pcm[base0];
                    float r0 = sample->pcm[base0 + 1];
                    float l1 = sample->pcm[base1];
                    float r1 = sample->pcm[base1 + 1];
                    float left = l0 + (l1 - l0) * (float)frac;
                    float right = r0 + (r1 - r0) * (float)frac;
                    outLeft += left * leftGain;
                    outRight += right * rightGain;
                }

                sourcePos_[layer] = srcPos + ratio;
                if (sourcePos_[layer] >= loopEnd) {
                    double over = sourcePos_[layer] - loopEnd;
                    sourcePos_[layer] = loopStart + over;
                }
                if (sourcePos_[layer] < loopStart) {
                    sourcePos_[layer] = loopStart;
                }
            }

            floatData[frame * 2] = outLeft;
            floatData[frame * 2 + 1] = outRight;
        }

        return oboe::DataCallbackResult::Continue;
    }

private:
    std::shared_ptr<oboe::AudioStream> stream_;
    std::array<std::atomic<float>, kMaxLayers> gain_;
    std::array<std::atomic<float>, kMaxLayers> pan_;
    std::array<std::atomic<float>, kMaxLayers> reverbSend_;
    std::array<std::atomic<float>, kMaxLayers> fadeTarget_;
    std::array<std::atomic<float>, kMaxLayers> crossfadeTarget_;
    std::atomic<bool> isPlaying_;
    std::atomic<bool> isPaused_;
    std::atomic<bool> stopRequested_;
    LockFreeEventQueue eventQueue_;
    std::array<std::shared_ptr<AudioSample>, kMaxLayers> samples_;
    std::array<double, kMaxLayers> sourcePos_{};
    std::mutex loadMutex_;
};

OboeAudioEngine* gEngine = nullptr;

} // namespace

void EnsureEngine() {
    if (!gEngine) {
        auto* engine = new OboeAudioEngine();
        if (engine->open()) {
            gEngine = engine;
        } else {
            delete engine;
        }
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_start(JNIEnv* env, jobject thiz) {
    (void)env;
    (void)thiz;
    EnsureEngine();
    return gEngine ? static_cast<jboolean>(gEngine->start()) : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_stop(JNIEnv* env, jobject thiz) {
    (void)env;
    (void)thiz;
    if (gEngine) {
        gEngine->stop();
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_pause(JNIEnv* env, jobject thiz) {
    (void)env;
    (void)thiz;
    if (gEngine) {
        gEngine->pause();
        return JNI_TRUE;
    }
    return JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_resume(JNIEnv* env, jobject thiz) {
    (void)env;
    (void)thiz;
    EnsureEngine();
    return gEngine ? static_cast<jboolean>(gEngine->resume()) : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_setGain(JNIEnv* env, jobject thiz, jint layer, jfloat value) {
    (void)env;
    (void)thiz;
    EnsureEngine();
    if (gEngine) gEngine->setGain(layer, value);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_setPan(JNIEnv* env, jobject thiz, jint layer, jfloat value) {
    (void)env;
    (void)thiz;
    EnsureEngine();
    if (gEngine) gEngine->setPan(layer, value);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_setReverbSend(JNIEnv* env, jobject thiz, jint layer, jfloat value) {
    (void)env;
    (void)thiz;
    EnsureEngine();
    if (gEngine) gEngine->setReverbSend(layer, value);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_setFadeTarget(JNIEnv* env, jobject thiz, jint layer, jfloat value) {
    (void)env;
    (void)thiz;
    EnsureEngine();
    if (gEngine) gEngine->setFadeTarget(layer, value);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_setCrossfadeTarget(JNIEnv* env, jobject thiz, jint layer, jfloat value) {
    (void)env;
    (void)thiz;
    EnsureEngine();
    if (gEngine) gEngine->setCrossfadeTarget(layer, value);
}

extern "C" JNIEXPORT void JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_nativeSetAssetManager(
        JNIEnv* env, jobject thiz, jobject assetManager) {
    (void)thiz;
    std::lock_guard<std::mutex> lock(gAssetManagerMutex);

    if (gAssetManagerGlobalRef) {
        env->DeleteGlobalRef(gAssetManagerGlobalRef);
        gAssetManagerGlobalRef = nullptr;
    }

    if (assetManager) {
        gAssetManagerGlobalRef = env->NewGlobalRef(assetManager);
        if (gAssetManagerGlobalRef) {
            gAssetManager = AAssetManager_fromJava(env, gAssetManagerGlobalRef);
        } else {
            gAssetManager = nullptr;
        }
    } else {
        gAssetManager = nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_example_worshippads_audio_NativeAudioEngine_nativeLoadLayerAsset(
        JNIEnv* env, jobject thiz, jint layer, jstring assetPath,
        jfloat loopStartSeconds, jfloat loopEndSeconds) {
    (void)thiz;
    if (!gAssetManager) return JNI_FALSE;

    EnsureEngine();
    if (!gEngine) return JNI_FALSE;

    const char* path = env->GetStringUTFChars(assetPath, nullptr);
    if (!path) return JNI_FALSE;

    std::string assetPathStr(path);
    env->ReleaseStringUTFChars(assetPath, path);

    return gEngine->loadLayerAsset(
            layer, assetPathStr, loopStartSeconds, loopEndSeconds)
            ? JNI_TRUE : JNI_FALSE;
}
