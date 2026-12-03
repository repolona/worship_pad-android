#include <jni.h>
#include <string>
#include <atomic>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <oboe/Oboe.h>

#ifndef JNIEXPORT
#define JNIEXPORT
#endif

#ifndef JNICALL
#define JNICALL
#endif

namespace {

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
        isPlaying_.store(true, std::memory_order_release);
        isPaused_.store(false, std::memory_order_release);
        stopRequested_.store(false, std::memory_order_release);
        return stream_->requestStart() == oboe::Result::OK;
    }

    bool pause() {
        if (!stream_) return false;
        isPaused_.store(true, std::memory_order_release);
        return stream_->requestPause() == oboe::Result::OK;
    }

    bool stop() {
        if (!stream_) return false;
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

        float *floatData = static_cast<float*>(audioData);
        int32_t channels = 2; // stereo
        std::memset(floatData, 0, sizeof(float) * numFrames * channels);

        bool playing = isPlaying_.load(std::memory_order_acquire);
        bool paused = isPaused_.load(std::memory_order_acquire);

        if (!playing || paused) {
            // Output silence if not playing or paused.
            return oboe::DataCallbackResult::Continue;
        }

        // In a full implementation, we would render up to 6 pad layers here:
        // read preloaded sample data, apply per-layer gain, pan, reverb send,
        // fade/crossfade envelopes, and mix into a stereo buffer.
        //
        // This scaffold only verifies that all parameter atomics are live.
        for (int i = 0; i < kMaxLayers; ++i) {
            volatile float g = gain_[i].load(std::memory_order_relaxed);
            volatile float p = pan_[i].load(std::memory_order_relaxed);
            volatile float r = reverbSend_[i].load(std::memory_order_relaxed);
            volatile float ft = fadeTarget_[i].load(std::memory_order_relaxed);
            volatile float ct = crossfadeTarget_[i].load(std::memory_order_relaxed);
            (void)g;
            (void)p;
            (void)r;
            (void)ft;
            (void)ct;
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
};

OboeAudioEngine* gEngine = nullptr;

} // namespace

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_worshippads_MainActivity_stringFromJNI(JNIEnv *env, jobject /* this */) {
    static OboeAudioEngine engine; // constructed once, outside the audio callback
    if (!gEngine) {
        gEngine = &engine;
        engine.open();
        engine.start();
    }
    std::string hello = "Oboe native stub active";
    return env->NewStringUTF(hello.c_str());
}
