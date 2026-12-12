#pragma once
#include <JuceHeader.h>

namespace db5035
{
struct KeyRoute
{
    juce::String id, label;
    int role = 0;
    float db = 0.0f;
    bool online = false;
    bool enabled = false;
    static constexpr float silence = -100.0f;
    juce::String displayName() const;
};

struct KeyMix
{
    static constexpr size_t limit = 64;
    std::vector<KeyRoute> sources;
    bool includeHost = true;
    int activeCount() const noexcept;
    void dawOnly() noexcept;
    bool update (const KeyRoute& item, bool enabled, float db);
    juce::String encode() const;
    static KeyMix decode (const juce::String&);
};

// Owns the receiver for one processor. The delay is needed only in Multi mode.
class MultiKey final : private juce::Timer
{
public:
    MultiKey();
    ~MultiKey() override;
    KeyMix mix() const;
    void setMix (const KeyMix&, juce::UndoManager* = nullptr);
    static std::vector<KeyRoute> discover();
    int count() const noexcept { return selected.load(); }
    bool receiving() const noexcept { return hasAudio.load(); }
    void plan (int latency, bool offline) noexcept;
    void prepare (int size);
    void reset() noexcept;
    const juce::AudioBuffer<float>* process (juce::AudioBuffer<float>& main, const juce::AudioBuffer<float>* host,
                                             bool enabled, int64_t position, int rate) noexcept;
private:
    void timerCallback() override;
    struct Registry;
    std::unique_ptr<Registry> registry;
    std::atomic<int> selected { 0 }, request { 0 };
    std::atomic<bool> hasAudio { false };
    juce::AudioBuffer<float> delay, key, scratch;
    int cursor = 0;
    int64_t expected = INT64_MIN;
    bool active = false;
};
}
