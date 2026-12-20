#pragma once

#include <JuceHeader.h>
#include <array>
#include <memory>
#include <thread>
#include "BS1770LoudnessMatch.h"
#include "DiodeBridgeCompressor.h"
#include "MultiKey.h"
#include "AgentHistory.h"

namespace db5035 { class AgentEndpoint; class DisplayReader; }

class DB5035AudioProcessor final : public juce::AudioProcessor,
                                   private juce::VST3ClientExtensions,
                                   private juce::AudioProcessorValueTreeState::Listener,
                                   private juce::ValueTree::Listener,
                                   private juce::AsyncUpdater
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;

    DB5035AudioProcessor();
    ~DB5035AudioProcessor() override;
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return this; }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    APVTS& getValueTreeState() { return parameters; }
    juce::UndoManager& getUndoManager() { return undoManager; }
    DiodeBridgeCompressorMeters getMeters() const;
    DiodeBridgeCompressorMeters consumeMeterPeaks();
    void selectCompareSlot (int slotIndex);
    void copyActiveCompareSlotToOther();
    int getActiveCompareSlot() const { return activeCompareSlot; }
    int getVuMode() const { return vuMode; }
    void setVuMode (int mode);
    int getUiStyle() const { return uiStyle; }
    void setUiStyle (int style);
    bool hasMatchData() const noexcept;
    bool isMatchMeasuring() const noexcept
    {
        return isLoudnessMeasurementEnabled()
            && ! matchResetRequested.load (std::memory_order_acquire)
            && matchMeasuring.load (std::memory_order_relaxed);
    }
    float getMatchGainDb() const noexcept { return matchGainDb.load (std::memory_order_relaxed); }
    bool isLoudnessMeasurementEnabled() const noexcept;
    bool applyLoudnessMatch();
    db5035::MultiKey& sidechainKeys() { return multiKey; }
    void setSidechainListen (bool on) noexcept { listen.store (on, std::memory_order_relaxed); }
    bool isSidechainListening() const noexcept { return listen.load (std::memory_order_relaxed); }
    bool setAgentEnabled (bool enable);
    bool isAgentEnabled() const noexcept { return agentRead->load (std::memory_order_relaxed) >= 0.5f; }
    bool isAgentTransitionPending() const noexcept { return agentJob.joinable(); } // message thread
    juce::String agentInstance() const;

    static APVTS::ParameterLayout createParameterLayout();

private:
    friend struct DB5035ProcessorTestAccess;
    static constexpr size_t compareParameterCount = 10;
    struct CompareSnapshot : std::array<float, compareParameterCount>
    {
        juce::String keys;
    };

    DiodeBridgeCompressorParameters readParameters() const;
    int readOversamplingIndex() const;
    int getOversamplingFactor() const;
    void prepareOversampling (int oversamplingIndex, int samplesPerBlock, int mainChannels, int sidechainChannels);
    void processOversampledBlock (juce::AudioBuffer<float>& mainBuffer,
                                  const juce::AudioBuffer<float>* sidechain,
                                  bool measureMatch, juce::AudioBuffer<float>* filteredKey);
    void renderListen (juce::AudioBuffer<float>& main, bool external);
    void resetListen() noexcept;
    void processBlockInternal (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages, bool forceHostBypass);
    void processMatchBuffers (const juce::AudioBuffer<float>& dry, const juce::AudioBuffer<float>& wet) noexcept;
    void resetMatchAccumulator() noexcept;
    void prepareMatchMeasurement();
    void updateMatchResult() noexcept;
    bool readHostBypass() const;
    void prepareLatencyMatchedBypass (int maximumChannels, int maximumBlockSize);
    void processLatencyMatchedDry (juce::AudioBuffer<float>& buffer, bool writeDelayedSignalToOutput);
    void publishBypassMeters (float inputDb, float outputDb);
    static float measurePeakDb (const juce::AudioBuffer<float>& buffer);
    void initialiseCompareSlotsFromCurrent();
    void captureActiveCompareSlot();
    CompareSnapshot captureCompareSnapshot() const;
    void applyCompareSnapshot (const CompareSnapshot& snapshot);
    juce::ValueTree createCompareStateTree() const;
    void restoreCompareStateTree (const juce::ValueTree& state);
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override;
    void handleAsyncUpdate() override;
    bool syncAgentEndpoint();

    db5035::MultiKey multiKey;
    juce::UndoManager undoManager;
    APVTS parameters;
    std::unique_ptr<juce::PropertiesFile> uiPreferences;
    DiodeBridgeCompressor compressor;
    CompareSnapshot compareSlotA {};
    CompareSnapshot compareSlotB {};
    int activeCompareSlot = 0;
    bool compareSlotsInitialised = false;
    std::unique_ptr<juce::dsp::Oversampling<float>> mainOversampler;
    juce::AudioBuffer<float> oversampledMainBuffer;
    juce::AudioBuffer<float> oversampledSidechainBuffer;
    std::atomic<bool> listen { false };
    juce::SmoothedValue<float> listenMix;
    juce::AudioBuffer<float> detectorTap, listenDelay, listenOutput;
    std::unique_ptr<juce::dsp::Oversampling<float>> listenOversampler;
    int listenCursor = 0;
    bool wasExternalListen = false;
    juce::AudioBuffer<float> matchDryBuffer;
    juce::AudioBuffer<float> matchWetBuffer;
    juce::AudioBuffer<float> oversampledMatchDryBuffer;
    juce::AudioBuffer<float> oversampledMatchWetBuffer;
    juce::AudioBuffer<float> bypassDelayBuffer;
    int bypassDelayWritePosition = 0;
    int bypassDelaySamples = 0;
    double preparedSampleRate = 44100.0;
    int preparedBlockSize = 0;
    int preparedMainChannels = 0;
    int preparedSidechainChannels = 0;
    int activeOversamplingIndex = 0;
    bool wasHostBypassed = false;
    db5035::BS1770LoudnessMatch loudnessMatch;
    bool matchNeedsPrepare = true; // Audio-thread only; deferred while OFF.
    std::atomic<float> matchGainDb { 0.0f };
    std::atomic<bool> matchReady { false };
    std::atomic<bool> matchMeasuring { false };
    std::atomic<bool> matchResetRequested { true };
    std::atomic<bool> resetMatchOnNextPlaybackBlock { true };
    bool lastTransportPlaying = false;
    int64_t lastTransportSample = -1;
    int lastTransportBlockSize = 0;
    bool lastMatchEligible = false;
    std::atomic<float> inputMeterDb { -80.0f };
    std::atomic<float> outputMeterDb { -80.0f };
    std::atomic<float> gainReductionDb { 0.0f };
    std::atomic<float> pendingInputMeterPeakDb { -80.0f };
    std::atomic<float> pendingOutputMeterPeakDb { -80.0f };
    std::atomic<float> pendingGainReductionPeakDb { 0.0f };
    int vuMode = 0;
    int uiStyle = 0;
    db5035::AgentHistory agentHistory;
    friend class db5035::DisplayReader;
    int32_t queryIAudioProcessor (const Steinberg::TUID, void**) override;
    void detachDisplay() noexcept;
    std::atomic<db5035::DisplayReader*> displayReader { nullptr };
    const std::atomic<float>* agentRead = nullptr;
    juce::ValueTree agentReadNode;
    // The message thread never waits for file or socket I/O. Only the job
    // accesses agentEndpoint between launch and completion.
    std::thread agentJob;
    std::atomic<bool> agentJobDone { false };
    bool openingAgent = false;
    std::unique_ptr<db5035::AgentEndpoint> agentEndpoint;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DB5035AudioProcessor)
};
