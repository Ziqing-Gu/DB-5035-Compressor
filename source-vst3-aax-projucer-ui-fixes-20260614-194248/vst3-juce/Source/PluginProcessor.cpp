#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AgentEndpoint.h"

namespace ParamID
{
    constexpr auto hostBypass = "hostBypass";
    constexpr auto compIn = "compIn";
    constexpr auto threshold = "threshold";
    constexpr auto ratio = "ratio";
    constexpr auto externalSidechain = "externalSidechain";
    constexpr auto sidechainHPF = "sidechainHPF";
    constexpr auto makeupGain = "makeupGain";
    constexpr auto timing = "timing";
    constexpr auto linkStereo = "linkStereo";
    constexpr auto fastMode = "fastMode";
    constexpr auto blend = "blend";
    constexpr auto oversampling = "oversampling";
    constexpr auto loudnessMeasurement = "loudnessMeasurement";
    constexpr auto agentRead = "agentRead";
}

namespace
{
    constexpr auto compareStateTag = "CompareSlots";
    constexpr auto compareStateActive = "active";
    constexpr auto uiStylePreferenceKey = "uiStyle";
    constexpr auto vuModePreferenceKey = "vuMode";

    void accumulateMeterPeak (std::atomic<float>& destination, float value)
    {
        auto current = destination.load (std::memory_order_relaxed);

        while (value > current
               && ! destination.compare_exchange_weak (current, value,
                                                       std::memory_order_relaxed,
                                                       std::memory_order_relaxed))
        {
        }
    }

    std::unique_ptr<juce::PropertiesFile> createUiPreferences()
    {
        juce::PropertiesFile::Options options;
        options.applicationName = "DB-5035 Qing Compressor";
        options.filenameSuffix = "settings";
        options.folderName = "Codex Audio";
        options.osxLibrarySubFolder = "Application Support";
        options.millisecondsBeforeSaving = 0;
        return std::make_unique<juce::PropertiesFile> (options);
    }

    constexpr std::array<const char*, 10> compareParameterIds
    {{
        ParamID::compIn,
        ParamID::threshold,
        ParamID::ratio,
        ParamID::externalSidechain,
        ParamID::sidechainHPF,
        ParamID::makeupGain,
        ParamID::timing,
        ParamID::fastMode,
        ParamID::blend,
        ParamID::oversampling
    }};

    void copyBlockToBuffer (const juce::dsp::AudioBlock<float>& source, juce::AudioBuffer<float>& destination)
    {
        const auto numChannels = (int) source.getNumChannels();
        const auto numSamples = (int) source.getNumSamples();
        destination.setSize (numChannels, numSamples, false, false, true);

        for (int channel = 0; channel < numChannels; ++channel)
            destination.copyFrom (channel, 0, source.getChannelPointer ((size_t) channel), numSamples);
    }

    void copyBufferToBlock (const juce::AudioBuffer<float>& source, juce::dsp::AudioBlock<float>& destination)
    {
        const auto numChannels = juce::jmin (source.getNumChannels(), (int) destination.getNumChannels());
        const auto numSamples = juce::jmin (source.getNumSamples(), (int) destination.getNumSamples());

        for (int channel = 0; channel < numChannels; ++channel)
            std::copy_n (source.getReadPointer (channel), numSamples, destination.getChannelPointer ((size_t) channel));
    }

    void copyAudioBuffer (const juce::AudioBuffer<float>& source, juce::AudioBuffer<float>& destination)
    {
        destination.setSize (source.getNumChannels(), source.getNumSamples(), false, false, true);

        for (int channel = 0; channel < source.getNumChannels(); ++channel)
            destination.copyFrom (channel, 0, source, channel, 0, source.getNumSamples());
    }

    void stretchDetectorWithoutFiltering (const juce::AudioBuffer<float>& source,
                                          juce::AudioBuffer<float>& destination,
                                          int factor,
                                          int targetNumSamples)
    {
        const auto numChannels = source.getNumChannels();
        destination.setSize (numChannels, targetNumSamples, false, false, true);

        if (numChannels == 0 || source.getNumSamples() == 0 || targetNumSamples == 0)
        {
            destination.clear();
            return;
        }

        const auto safeFactor = juce::jmax (1, factor);

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* out = destination.getWritePointer (channel);
            const auto* in = source.getReadPointer (channel);

            for (int sample = 0; sample < targetNumSamples; ++sample)
                out[sample] = in[juce::jmin (source.getNumSamples() - 1, sample / safeFactor)];
        }
    }
}

DB5035AudioProcessor::DB5035AudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
        .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, &undoManager, "Parameters", createParameterLayout())
{
    uiPreferences = createUiPreferences();
    uiStyle = juce::jlimit (0, 1, uiPreferences->getIntValue (uiStylePreferenceKey, uiStyle));
    vuMode = juce::jlimit (0, 2, uiPreferences->getIntValue (vuModePreferenceKey, vuMode));
    parameters.addParameterListener (ParamID::loudnessMeasurement, this);
    agentRead = parameters.getRawParameterValue (ParamID::agentRead);
    agentReadNode = parameters.state.getChildWithProperty ("id", ParamID::agentRead);
    agentReadNode.addListener (this);
}

DB5035AudioProcessor::~DB5035AudioProcessor()
{
    detachDisplay();
    agentReadNode.removeListener (this);
    if (agentJob.joinable()) agentJob.join();
    cancelPendingUpdate();
    agentEndpoint.reset();
    parameters.removeParameterListener (ParamID::loudnessMeasurement, this);
}

bool DB5035AudioProcessor::setAgentEnabled (bool enable)
{
    // Help is a normal host gesture, not a second switch.
    auto* control = parameters.getParameter (ParamID::agentRead);
    control->beginChangeGesture();
    control->setValueNotifyingHost (enable ? 1.0f : 0.0f);
    control->endChangeGesture();
    return syncAgentEndpoint();
}

void DB5035AudioProcessor::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& key)
{
    // APVTS already flushes automation into the state tree on its own timer.
    // Do not post messages, touch sockets or allocate in the audio callback.
    if (tree == agentReadNode && key == juce::Identifier ("value"))
        triggerAsyncUpdate();
}

void DB5035AudioProcessor::handleAsyncUpdate()
{
    const bool ok = syncAgentEndpoint();
    if (auto* editor = dynamic_cast<DB5035AudioProcessorEditor*> (getActiveEditor()))
        editor->refreshAgentRead (! ok);
}

bool DB5035AudioProcessor::syncAgentEndpoint()
{
    // Message thread. Coalesce automation while a previous transition finishes.
    // The thread is joined only after all blocking work is complete.
    if (agentJob.joinable())
    {
        if (! agentJobDone.load (std::memory_order_acquire)) return true;
        agentJob.join();
        if (openingAgent && ! agentEndpoint && isAgentEnabled())
        {
            parameters.getParameter (ParamID::agentRead)->setValueNotifyingHost (0.0f);
            return false;
        }
    }

    openingAgent = isAgentEnabled();
    if (openingAgent == (agentEndpoint != nullptr)) return true;
    agentJobDone.store (false, std::memory_order_relaxed);
    try
    {
        agentJob = std::thread ([this, enable = openingAgent]
        {
            if (! enable)
                agentEndpoint.reset();
            else
            {
                try
                {
                    auto endpoint = std::make_unique<db5035::AgentEndpoint> (*this, agentHistory);
                    if (endpoint->open()) agentEndpoint = std::move (endpoint);
                }
                catch (...) {} // Failed creation is reported back to the host as OFF.
            }
            agentJobDone.store (true, std::memory_order_release);
            triggerAsyncUpdate();
        });
    }
    catch (const std::system_error&)
    {
        // Fail closed even if the OS cannot start the one-shot worker.
        if (openingAgent) parameters.getParameter (ParamID::agentRead)->setValueNotifyingHost (0.0f);
        else agentEndpoint.reset();
        return false;
    }
    return true;
}

juce::String DB5035AudioProcessor::agentInstance() const
{
    return ! isAgentTransitionPending() && agentEndpoint ? agentEndpoint->id : juce::String {};
}

void DB5035AudioProcessor::parameterChanged (const juce::String& parameterID, float)
{
    if (parameterID != ParamID::loudnessMeasurement)
        return;

    // The actual accumulator reset stays on the audio thread. These atomics
    // immediately invalidate the previous result and request a fresh run for
    // the next block, regardless of whether the change came from the UI,
    // automation, a preset, or restored project state.
    matchReady.store (false, std::memory_order_relaxed);
    matchMeasuring.store (false, std::memory_order_relaxed);
    matchResetRequested.store (true, std::memory_order_release);
}

void DB5035AudioProcessor::setUiStyle (int style)
{
    uiStyle = juce::jlimit (0, 1, style);

    if (uiPreferences != nullptr)
        uiPreferences->setValue (uiStylePreferenceKey, uiStyle);
}

void DB5035AudioProcessor::setVuMode (int mode)
{
    vuMode = juce::jlimit (0, 2, mode);

    if (uiPreferences != nullptr)
        uiPreferences->setValue (vuModePreferenceKey, vuMode);
}

void DB5035AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    agentHistory.resetStream();
    preparedSampleRate = sampleRate;
    preparedBlockSize = samplesPerBlock;
    prepareOversampling (readOversamplingIndex(),
                         samplesPerBlock,
                         juce::jmax (1, getMainBusNumOutputChannels()),
                         juce::jmax (1, getBusCount (true) > 1 ? getChannelCountOfBus (true, 1) : getMainBusNumInputChannels()));
    resetMatchOnNextPlaybackBlock.store (true, std::memory_order_relaxed);
    matchResetRequested.store (true, std::memory_order_release);
}

void DB5035AudioProcessor::releaseResources()
{
    agentHistory.resetStream();
    resetListen();
    multiKey.reset();
    compressor.reset();
    if (mainOversampler != nullptr)
        mainOversampler->reset();

    bypassDelayBuffer.clear();
    bypassDelayWritePosition = 0;
    matchDryBuffer.clear();
    matchWetBuffer.clear();
    oversampledMatchDryBuffer.clear();
    oversampledMatchWetBuffer.clear();
    resetMatchAccumulator();
    matchMeasuring.store (false, std::memory_order_relaxed);
    resetMatchOnNextPlaybackBlock.store (true, std::memory_order_relaxed);
    matchResetRequested.store (true, std::memory_order_release);
    lastTransportPlaying = false;
    lastTransportSample = -1;
    lastTransportBlockSize = 0;
    lastMatchEligible = false;
    wasHostBypassed = false;
}

bool DB5035AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& input = layouts.getChannelSet (true, 0);
    const auto& output = layouts.getChannelSet (false, 0);

    if (input != output)
        return false;

    if (input != juce::AudioChannelSet::mono() && input != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto& sidechain = layouts.getChannelSet (true, 1);

        if (! sidechain.isDisabled()
            && sidechain != juce::AudioChannelSet::mono()
            && sidechain != juce::AudioChannelSet::stereo())
            return false;
    }

    return true;
}

void DB5035AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    processBlockInternal (buffer, midiMessages, false);
}

void DB5035AudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    processBlockInternal (buffer, midiMessages, true);
}

juce::AudioProcessorParameter* DB5035AudioProcessor::getBypassParameter() const
{
    return parameters.getParameter (ParamID::hostBypass);
}

void DB5035AudioProcessor::processBlockInternal (juce::AudioBuffer<float>& buffer,
                                                 juce::MidiBuffer& midiMessages,
                                                 bool forceHostBypass)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto mainBuffer = getBusBuffer (buffer, false, 0);
    const auto totalInputChannels = getBusBuffer (buffer, true, 0).getNumChannels();
    const auto totalOutputChannels = mainBuffer.getNumChannels();

    for (auto channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        mainBuffer.clear (channel, 0, mainBuffer.getNumSamples());

    const auto useSidechain = getBusCount (true) > 1 && getBus (true, 1)->isEnabled();
    auto sidechainBuffer = useSidechain ? getBusBuffer (buffer, true, 1) : juce::AudioBuffer<float>();
    const auto* sidechain = useSidechain ? &sidechainBuffer : nullptr;

    const auto currentParameters = readParameters();

    const auto loudnessMeasurementEnabled = isLoudnessMeasurementEnabled();

    // When measurement is OFF, do not touch the BS.1770 filters, statistics or
    // accumulated history at all. Keep the reset request pending so that the
    // next transition back to ON starts from a completely fresh measurement.
    const auto requestedOversamplingIndex = readOversamplingIndex();
    const auto sidechainChannels = sidechain != nullptr ? sidechain->getNumChannels() : mainBuffer.getNumChannels();
    if (requestedOversamplingIndex != activeOversamplingIndex
        || mainBuffer.getNumSamples() > preparedBlockSize
        || mainBuffer.getNumChannels() > preparedMainChannels
        || sidechainChannels > preparedSidechainChannels)
    {
        prepareOversampling (requestedOversamplingIndex,
                             juce::jmax (mainBuffer.getNumSamples(), preparedBlockSize),
                             juce::jmax (1, mainBuffer.getNumChannels()),
                             juce::jmax (1, sidechainChannels));
        compressor.setParameters (currentParameters);
    }

    const bool multi = currentParameters.externalSidechain && multiKey.count() != 0;
    const int latency = bypassDelaySamples + (multi ? preparedBlockSize : 0);
    if (latency != getLatencySamples()) setLatencySamples (latency);
    multiKey.plan (multi ? latency : 0, isNonRealtime());
    int64_t keyPosition = INT64_MIN;
    int64_t observedSample = INT64_MIN;
    int observedTransport = 0;
    bool transportPlaying = false;
    int64_t transportSample = -1;
    if (loudnessMeasurementEnabled)
    {
        if (matchNeedsPrepare)
            prepareMatchMeasurement();
    }
    if (loudnessMeasurementEnabled || multi)
    {
        if (auto* hostPlayHead = getPlayHead())
        {
            if (auto position = hostPlayHead->getPosition())
            {
                const bool playing = position->getIsPlaying();
                transportPlaying = loudnessMeasurementEnabled && playing;
                observedTransport = db5035::AgentHistory::transportKnown
                                  | (playing ? db5035::AgentHistory::playing : 0);
                if (auto samplePosition = position->getTimeInSamples())
                {
                    observedSample = *samplePosition;
                    if (loudnessMeasurementEnabled) transportSample = *samplePosition;
                    if (multi && (playing || position->getIsRecording() || isNonRealtime()))
                        keyPosition = *samplePosition;
                }
            }
        }
    }

    auto transportDiscontinuity = false;
    if (transportPlaying && lastTransportPlaying && transportSample >= 0 && lastTransportSample >= 0)
    {
        const auto expected = lastTransportSample + static_cast<int64_t> (lastTransportBlockSize);
        transportDiscontinuity = std::llabs (transportSample - expected)
                               > static_cast<int64_t> (juce::jmax (8, mainBuffer.getNumSamples() * 2));
    }

    const auto hostBypassed = forceHostBypass || readHostBypass();
    // A transient audition is never part of a bypassed signal or an offline bounce.
    if (hostBypassed || isNonRealtime() || ! currentParameters.compIn)
        resetListen();
    const auto bypassInputDb = hostBypassed ? measurePeakDb (mainBuffer) : -80.0f;
    const auto matchEligible = loudnessMeasurementEnabled && ! hostBypassed && currentParameters.compIn;

    // Consume each request independently: short-circuiting an exchange behind
    // "transport started" would leave it pending and reset again on block two.
    const auto resetForMeasurementStateChange = loudnessMeasurementEnabled
                                             && matchResetRequested.exchange (false, std::memory_order_acq_rel);
    const auto resetForPlaybackRequest = matchEligible && transportPlaying
                                      && resetMatchOnNextPlaybackBlock.exchange (false, std::memory_order_relaxed);
    if (loudnessMeasurementEnabled
        && (resetForMeasurementStateChange
            || resetForPlaybackRequest
            || (matchEligible && transportPlaying
                && (! lastTransportPlaying || ! lastMatchEligible || transportDiscontinuity))
            || (! matchEligible && lastMatchEligible)))
    {
        resetMatchAccumulator();
    }

    const auto measureMatch = matchEligible && transportPlaying;
    matchMeasuring.store (measureMatch, std::memory_order_relaxed);

    // Keep the dry latency line primed during normal processing. When the host
    // bypasses the plug-in, render that delayed dry signal instead. This keeps
    // the bypassed path at exactly the latency reported to the DAW and avoids
    // the timing jump/comb filtering that otherwise occurs in parallel chains.
    sidechain = multiKey.process (mainBuffer, sidechain, multi, keyPosition, juce::roundToInt (preparedSampleRate));
    processLatencyMatchedDry (mainBuffer, hostBypassed);

    const auto publishAgent = [&] (const DiodeBridgeCompressorMeters& peaks) noexcept
    {
        using H = db5035::AgentHistory;
        const int flags = observedTransport | (hostBypassed ? H::bypass : 0)
                        | (currentParameters.compIn ? H::compIn : 0)
                        | (currentParameters.externalSidechain ? H::external : 0)
                        | (multi ? H::multi : 0) | (isSidechainListening() ? H::listen : 0)
                        | (useSidechain ? H::dawBus : 0)
                        | (multi && multiKey.receiving() ? H::multiReceived : 0);
        agentHistory.publish ({ 0, observedSample, preparedSampleRate, mainBuffer.getNumSamples(),
                                totalOutputChannels, latency, flags, peaks }, isNonRealtime());
    };

    if (hostBypassed)
    {
        if (! wasHostBypassed)
            compressor.reset();

        wasHostBypassed = true;
        const auto bypassOutputDb = measurePeakDb (mainBuffer);
        publishBypassMeters (bypassInputDb, bypassOutputDb);
        if (agentHistory.armed() && isAgentEnabled()) publishAgent ({ bypassInputDb, bypassOutputDb, 0.0f });
        lastTransportPlaying = transportPlaying;
        lastTransportSample = transportSample;
        lastTransportBlockSize = mainBuffer.getNumSamples();
        lastMatchEligible = matchEligible;
        return;
    }

    wasHostBypassed = false;
    compressor.setParameters (currentParameters);

    const auto* activeSidechain = currentParameters.externalSidechain ? sidechain : nullptr;
    const bool listenRequested = isSidechainListening() && currentParameters.compIn && ! isNonRealtime();
    if (listenRequested && currentParameters.externalSidechain && activeSidechain == nullptr)
    {
        // Never audition even a short burst of programme or a buffered old key
        // while the EX input is disconnected.
        listenDelay.clear();
        listenMix.setCurrentAndTargetValue (1.f);
    }
    else
        listenMix.setTargetValue (listenRequested ? 1.f : 0.f);
    auto* filteredKey = (listenMix.isSmoothing() || listenMix.getCurrentValue() > 0.f) ? &detectorTap : nullptr;
    if (getOversamplingFactor() <= 1)
    {
        if (measureMatch)
        {
            copyAudioBuffer (mainBuffer, matchDryBuffer);
            matchWetBuffer.setSize (mainBuffer.getNumChannels(), mainBuffer.getNumSamples(), false, false, true);
        }

        compressor.process (mainBuffer, activeSidechain, measureMatch ? &matchWetBuffer : nullptr, filteredKey);

        if (measureMatch)
            processMatchBuffers (matchDryBuffer, matchWetBuffer);
    }
    else
        processOversampledBlock (mainBuffer, activeSidechain, measureMatch, filteredKey);

    if (measureMatch)
        updateMatchResult();

    if (filteredKey && mainBuffer.getNumSamples() > 0)
        renderListen (mainBuffer, currentParameters.externalSidechain);

    const auto meters = compressor.getMeters();
    inputMeterDb.store (meters.inputDb, std::memory_order_relaxed);
    outputMeterDb.store (meters.outputDb, std::memory_order_relaxed);
    gainReductionDb.store (meters.gainReductionDb, std::memory_order_relaxed);
    accumulateMeterPeak (pendingInputMeterPeakDb, meters.inputDb);
    accumulateMeterPeak (pendingOutputMeterPeakDb, meters.outputDb);
    accumulateMeterPeak (pendingGainReductionPeakDb, meters.gainReductionDb);
    if (agentHistory.armed() && isAgentEnabled()) publishAgent (meters);

    lastTransportPlaying = transportPlaying;
    lastTransportSample = transportSample;
    lastTransportBlockSize = mainBuffer.getNumSamples();
    lastMatchEligible = matchEligible;
}

bool DB5035AudioProcessor::readHostBypass() const
{
    if (auto* value = parameters.getRawParameterValue (ParamID::hostBypass))
        return value->load (std::memory_order_relaxed) >= 0.5f;

    jassertfalse;
    return false;
}

float DB5035AudioProcessor::measurePeakDb (const juce::AudioBuffer<float>& buffer)
{
    auto peak = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        peak = juce::jmax (peak, buffer.getMagnitude (channel, 0, buffer.getNumSamples()));

    return juce::Decibels::gainToDecibels (juce::jmax (peak, 0.000001f), -80.0f);
}

void DB5035AudioProcessor::publishBypassMeters (float inputDb, float outputDb)
{
    inputMeterDb.store (inputDb, std::memory_order_relaxed);
    outputMeterDb.store (outputDb, std::memory_order_relaxed);
    gainReductionDb.store (0.0f, std::memory_order_relaxed);
    accumulateMeterPeak (pendingInputMeterPeakDb, inputDb);
    accumulateMeterPeak (pendingOutputMeterPeakDb, outputDb);
    pendingGainReductionPeakDb.store (0.0f, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* DB5035AudioProcessor::createEditor()
{
    return new DB5035AudioProcessorEditor (*this);
}

bool DB5035AudioProcessor::hasEditor() const
{
    return true;
}

const juce::String DB5035AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool DB5035AudioProcessor::acceptsMidi() const
{
    return false;
}

bool DB5035AudioProcessor::producesMidi() const
{
    return false;
}

bool DB5035AudioProcessor::isMidiEffect() const
{
    return false;
}

double DB5035AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int DB5035AudioProcessor::getNumPrograms()
{
    return 1;
}

int DB5035AudioProcessor::getCurrentProgram()
{
    return 0;
}

void DB5035AudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String DB5035AudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void DB5035AudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

void DB5035AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto stateTree = parameters.copyState();
    // The host may automate access explicitly. A saved preset must never grant it.
    stateTree.removeChild (stateTree.getChildWithProperty ("id", ParamID::agentRead), nullptr);
    stateTree.appendChild (createCompareStateTree(), nullptr);
    stateTree.setProperty ("uiStyle", uiStyle, nullptr);
    stateTree.setProperty ("multiKey", multiKey.mix().encode(), nullptr);

    if (auto state = stateTree.createXml())
        copyXmlToBinary (*state, destData);
}

void DB5035AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    setSidechainListen (false);
    if (auto state = getXmlFromBinary (data, sizeInBytes))
        if (state->hasTagName (parameters.state.getType()))
        {
            auto stateTree = juce::ValueTree::fromXml (*state);
            const auto compareState = stateTree.getChildWithName (compareStateTag);

            // APVTS stores parameters as PARAM children, not root properties.
            // Explicitly populate the legacy default, including when loading
            // an old preset into an instance whose switch is currently OFF.
            if (! stateTree.getChildWithProperty ("id", ParamID::loudnessMeasurement).isValid())
            {
                juce::ValueTree measurementState ("PARAM");
                measurementState.setProperty ("id", ParamID::loudnessMeasurement, nullptr);
                measurementState.setProperty ("value", 1.0f, nullptr);
                stateTree.appendChild (measurementState, nullptr);
            }
            stateTree.removeProperty (ParamID::loudnessMeasurement, nullptr);
            stateTree.removeProperty (ParamID::agentRead, nullptr);
            for (int i = stateTree.getNumChildren(); --i >= 0;)
                if (stateTree.getChild (i).getProperty ("id").toString() == ParamID::agentRead)
                    stateTree.removeChild (i, nullptr);
            juce::ValueTree localAccess ("PARAM");
            localAccess.setProperty ("id", ParamID::agentRead, nullptr);
            localAccess.setProperty ("value", isAgentEnabled() ? 1.f : 0.f, nullptr);
            stateTree.appendChild (localAccess, nullptr);

            if (compareState.isValid())
                stateTree.removeChild (compareState, nullptr);

            multiKey.setMix (db5035::KeyMix::decode (stateTree.getProperty ("multiKey").toString()));
            stateTree.removeProperty ("multiKey", nullptr);
            agentHistory.resetStream();
            parameters.replaceState (stateTree);
            agentReadNode = localAccess;
            triggerAsyncUpdate();
            // Loading a different project/preset must discard the old audio's
            // measurement even if the switch's numeric value did not change.
            parameterChanged (ParamID::loudnessMeasurement, 0.0f);

            if (compareState.isValid())
                restoreCompareStateTree (compareState);
            else
                initialiseCompareSlotsFromCurrent();

            // The VU display is a local UI preference, like uiStyle. Do not let a
            // previously saved DAW project override the user's latest selection.
        }
}

DiodeBridgeCompressorMeters DB5035AudioProcessor::getMeters() const
{
    return {
        inputMeterDb.load (std::memory_order_relaxed),
        outputMeterDb.load (std::memory_order_relaxed),
        gainReductionDb.load (std::memory_order_relaxed)
    };
}

DiodeBridgeCompressorMeters DB5035AudioProcessor::consumeMeterPeaks()
{
    const auto latest = getMeters();
    const auto inputPeak = pendingInputMeterPeakDb.exchange (-80.0f, std::memory_order_relaxed);
    const auto outputPeak = pendingOutputMeterPeakDb.exchange (-80.0f, std::memory_order_relaxed);
    const auto reductionPeak = pendingGainReductionPeakDb.exchange (0.0f, std::memory_order_relaxed);

    return {
        juce::jmax (latest.inputDb, inputPeak),
        juce::jmax (latest.outputDb, outputPeak),
        juce::jmax (latest.gainReductionDb, reductionPeak)
    };
}

void DB5035AudioProcessor::prepareMatchMeasurement()
{
    const auto oversampledCapacity = preparedBlockSize * getOversamplingFactor();
    matchDryBuffer.setSize (preparedMainChannels, preparedBlockSize, false, false, true);
    matchWetBuffer.setSize (preparedMainChannels, preparedBlockSize, false, false, true);
    oversampledMatchDryBuffer.setSize (preparedMainChannels, oversampledCapacity, false, false, true);
    oversampledMatchWetBuffer.setSize (preparedMainChannels, oversampledCapacity, false, false, true);
    loudnessMatch.prepare (preparedSampleRate * (double) getOversamplingFactor());
    matchNeedsPrepare = false;
}

void DB5035AudioProcessor::resetMatchAccumulator() noexcept
{
    loudnessMatch.reset();
    compressor.resetMatchOutputTap();
    matchGainDb.store (0.0f, std::memory_order_relaxed);
    matchReady.store (false, std::memory_order_relaxed);
}

void DB5035AudioProcessor::updateMatchResult() noexcept
{
    const auto& result = loudnessMatch.getLatestResult();
    if (! result.valid)
        return;

    matchGainDb.store (juce::jlimit (-6.0f, 20.0f, result.targetGainDb), std::memory_order_relaxed);
    matchReady.store (true, std::memory_order_relaxed);
}

bool DB5035AudioProcessor::hasMatchData() const noexcept
{
    if (! isLoudnessMeasurementEnabled()
        || matchResetRequested.load (std::memory_order_acquire)
        || resetMatchOnNextPlaybackBlock.load (std::memory_order_relaxed))
        return false;

    if (! matchReady.load (std::memory_order_relaxed))
        return false;

    if (auto* compIn = parameters.getRawParameterValue (ParamID::compIn))
        if (compIn->load (std::memory_order_relaxed) < 0.5f)
            return false;

    return ! readHostBypass();
}

bool DB5035AudioProcessor::isLoudnessMeasurementEnabled() const noexcept
{
    if (auto* value = parameters.getRawParameterValue (ParamID::loudnessMeasurement))
        return value->load (std::memory_order_relaxed) >= 0.5f;

    jassertfalse;
    return true;
}

bool DB5035AudioProcessor::applyLoudnessMatch()
{
    if (! hasMatchData())
        return false;

    auto* parameter = parameters.getParameter (ParamID::makeupGain);
    if (parameter == nullptr)
        return false;

    const auto targetDb = matchGainDb.load (std::memory_order_relaxed);
    undoManager.beginNewTransaction ("Match Gain");
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (targetDb));
    parameter->endChangeGesture();
    matchReady.store (false, std::memory_order_relaxed);
    resetMatchOnNextPlaybackBlock.store (true, std::memory_order_relaxed);
    return true;
}

void DB5035AudioProcessor::selectCompareSlot (int slotIndex)
{
    initialiseCompareSlotsFromCurrent();
    const auto targetSlot = juce::jlimit (0, 1, slotIndex);

    if (targetSlot == activeCompareSlot)
        return;

    captureActiveCompareSlot();
    activeCompareSlot = targetSlot;
    applyCompareSnapshot (activeCompareSlot == 0 ? compareSlotA : compareSlotB);
}

void DB5035AudioProcessor::copyActiveCompareSlotToOther()
{
    initialiseCompareSlotsFromCurrent();
    captureActiveCompareSlot();

    if (activeCompareSlot == 0)
    {
        compareSlotB = compareSlotA;
        activeCompareSlot = 1;
        applyCompareSnapshot (compareSlotB);
    }
    else
    {
        compareSlotA = compareSlotB;
        activeCompareSlot = 0;
        applyCompareSnapshot (compareSlotA);
    }
}

void DB5035AudioProcessor::initialiseCompareSlotsFromCurrent()
{
    if (compareSlotsInitialised)
        return;

    compareSlotA = captureCompareSnapshot();
    compareSlotB = compareSlotA;
    activeCompareSlot = 0;
    compareSlotsInitialised = true;
}

void DB5035AudioProcessor::captureActiveCompareSlot()
{
    auto snapshot = captureCompareSnapshot();

    if (activeCompareSlot == 0)
        compareSlotA = snapshot;
    else
        compareSlotB = snapshot;
}

DB5035AudioProcessor::CompareSnapshot DB5035AudioProcessor::captureCompareSnapshot() const
{
    CompareSnapshot snapshot {};

    for (size_t index = 0; index < compareParameterIds.size(); ++index)
        if (auto* parameter = parameters.getParameter (compareParameterIds[index]))
            snapshot[index] = parameter->getValue();

    snapshot.keys = multiKey.mix().encode();
    return snapshot;
}

void DB5035AudioProcessor::applyCompareSnapshot (const CompareSnapshot& snapshot)
{
    multiKey.setMix (db5035::KeyMix::decode (snapshot.keys), &undoManager);
    for (size_t index = 0; index < compareParameterIds.size(); ++index)
    {
        if (auto* parameter = parameters.getParameter (compareParameterIds[index]))
        {
            const auto value = juce::jlimit (0.0f, 1.0f, snapshot[index]);
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost (value);
            parameter->endChangeGesture();
        }
    }
}

juce::ValueTree DB5035AudioProcessor::createCompareStateTree() const
{
    auto slotA = compareSlotA;
    auto slotB = compareSlotB;
    const auto current = captureCompareSnapshot();

    if (compareSlotsInitialised)
    {
        if (activeCompareSlot == 0)
            slotA = current;
        else
            slotB = current;
    }
    else
    {
        slotA = current;
        slotB = current;
    }

    juce::ValueTree compareState { compareStateTag };
    compareState.setProperty (compareStateActive, activeCompareSlot, nullptr);

    auto saveSlot = [] (const char* name, const CompareSnapshot& snapshot)
    {
        juce::ValueTree slot { name };
        slot.setProperty ("multiKey", snapshot.keys, nullptr);

        for (size_t index = 0; index < snapshot.size(); ++index)
            slot.setProperty (juce::String ((int) index), snapshot[index], nullptr);

        return slot;
    };

    compareState.appendChild (saveSlot ("A", slotA), nullptr);
    compareState.appendChild (saveSlot ("B", slotB), nullptr);
    return compareState;
}

void DB5035AudioProcessor::restoreCompareStateTree (const juce::ValueTree& state)
{
    if (! state.isValid())
        return;

    auto loadSlot = [] (const juce::ValueTree& slot, CompareSnapshot& snapshot)
    {
        if (! slot.isValid())
            return;

        snapshot.keys = slot.getProperty ("multiKey").toString();
        for (size_t index = 0; index < snapshot.size(); ++index)
            snapshot[index] = (float) slot.getProperty (juce::String ((int) index), snapshot[index]);
    };

    compareSlotA = captureCompareSnapshot();
    compareSlotB = compareSlotA;
    loadSlot (state.getChildWithName ("A"), compareSlotA);
    loadSlot (state.getChildWithName ("B"), compareSlotB);
    activeCompareSlot = juce::jlimit (0, 1, (int) state.getProperty (compareStateActive, 0));
    compareSlotsInitialised = true;
}

DB5035AudioProcessor::APVTS::ParameterLayout DB5035AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::compIn, 1 }, "Comp In", true));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::threshold, 1 }, "Threshold",
        juce::NormalisableRange<float> (-25.0f, 20.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamID::ratio, 1 }, "Ratio",
        juce::StringArray { "1.5:1", "2:1", "3:1", "4:1", "6:1", "8:1" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::externalSidechain, 1 }, "External S/C", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::sidechainHPF, 1 }, "S/C HPF",
        juce::NormalisableRange<float> (20.0f, 300.0f, 1.0f), 20.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::makeupGain, 1 }, "Gain",
        juce::NormalisableRange<float> (-6.0f, 20.0f, 0.01f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamID::timing, 1 }, "Timing",
        juce::StringArray { "FAST", "MF", "MED", "MS", "SLOW", "AUTO" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::linkStereo, 1 }, "Link", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::fastMode, 1 }, "Fast", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::blend, 1 }, "Blend",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamID::oversampling, 1 }, "Oversampling",
        juce::StringArray { "1x", "2x", "4x", "8x" }, 0));

    // Keep the host bypass parameter after the original sound controls so the
    // indices of all 1.08 parameters remain unchanged for existing projects.
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::hostBypass, 1 }, "Bypass", false));

    // Added after every 1.2.0 parameter so existing parameter indices, IDs,
    // automation lanes, projects, and A/B snapshots remain unchanged.
    // AU sorts by version hint first: old parameters use 1, so the new control
    // uses 2 to preserve Logic/GarageBand automation order as well.
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::loudnessMeasurement, 2 }, "Loudness Measurement", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::agentRead, 3 }, "Agent Read", false));

    return { params.begin(), params.end() };
}

DiodeBridgeCompressorParameters DB5035AudioProcessor::readParameters() const
{
    auto load = [this] (const char* id)
    {
        if (auto* value = parameters.getRawParameterValue (id))
            return value->load (std::memory_order_relaxed);

        jassertfalse;
        return 0.0f;
    };

    auto loadBool = [this] (const char* id)
    {
        if (auto* value = parameters.getRawParameterValue (id))
            return value->load (std::memory_order_relaxed) >= 0.5f;

        jassertfalse;
        return false;
    };

    return {
        loadBool (ParamID::compIn),
        load (ParamID::threshold),
        (int) std::round (load (ParamID::ratio)),
        loadBool (ParamID::externalSidechain),
        load (ParamID::sidechainHPF),
        load (ParamID::makeupGain),
        (int) std::round (load (ParamID::timing)),
        true,
        loadBool (ParamID::fastMode),
        load (ParamID::blend)
    };
}

int DB5035AudioProcessor::readOversamplingIndex() const
{
    if (auto* value = parameters.getRawParameterValue (ParamID::oversampling))
        return (int) juce::jlimit (0.0f, 3.0f, std::round (value->load (std::memory_order_relaxed)));

    jassertfalse;
    return 0;
}

int DB5035AudioProcessor::getOversamplingFactor() const
{
    return 1 << juce::jlimit (0, 3, activeOversamplingIndex);
}

void DB5035AudioProcessor::prepareOversampling (int oversamplingIndex,
                                                int samplesPerBlock,
                                                int mainChannels,
                                                int sidechainChannels)
{
    activeOversamplingIndex = juce::jlimit (0, 3, oversamplingIndex);
    preparedBlockSize = juce::jmax (1, samplesPerBlock);
    preparedMainChannels = juce::jmax (1, mainChannels);
    preparedSidechainChannels = juce::jmax (1, sidechainChannels);

    mainOversampler.reset();

    if (activeOversamplingIndex > 0)
    {
        mainOversampler = std::make_unique<juce::dsp::Oversampling<float>> (
            (size_t) preparedMainChannels,
            (size_t) activeOversamplingIndex,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
            true,
            true);

        mainOversampler->initProcessing ((size_t) preparedBlockSize);
        oversampledSidechainBuffer.setSize (2, preparedBlockSize * getOversamplingFactor(), false, false, true);
    }

    bypassDelaySamples = mainOversampler ? juce::roundToInt (mainOversampler->getLatencyInSamples()) : 0;
    detectorTap.setSize (preparedMainChannels, preparedBlockSize * getOversamplingFactor());
    listenOutput.setSize (preparedMainChannels, preparedBlockSize);
    listenDelay.setSize (preparedMainChannels, juce::jmax (1, bypassDelaySamples));
    listenOversampler.reset();
    if (mainOversampler)
    {
        listenOversampler = std::make_unique<juce::dsp::Oversampling<float>> (
            (size_t) preparedMainChannels, (size_t) activeOversamplingIndex,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        listenOversampler->initProcessing ((size_t) preparedBlockSize);
    }
    listenMix.reset (preparedSampleRate, 0.005);
    listenMix.setCurrentAndTargetValue (0.f);
    multiKey.prepare (preparedBlockSize);
    const auto multi = readParameters().externalSidechain && multiKey.count() != 0;
    setLatencySamples (bypassDelaySamples + (multi ? preparedBlockSize : 0));
    multiKey.plan (multi ? getLatencySamples() : 0, isNonRealtime());
    compressor.prepare (preparedSampleRate * (double) getOversamplingFactor(), juce::jmax (2, preparedMainChannels));
    // Measurement setup is also optional: a buffer-size/rate/oversampling
    // reconfiguration while OFF must not initialise LUFS filters or history.
    matchNeedsPrepare = true;
    // Preserve normal prepareToPlay preallocation when enabled; only an OFF
    // instance defers its optional measurement storage/filter setup.
    if (isLoudnessMeasurementEnabled())
        prepareMatchMeasurement();
    matchReady.store (false, std::memory_order_relaxed);
    matchMeasuring.store (false, std::memory_order_relaxed);
    resetMatchOnNextPlaybackBlock.store (true, std::memory_order_relaxed);
    prepareLatencyMatchedBypass (preparedMainChannels, preparedBlockSize);
}

void DB5035AudioProcessor::prepareLatencyMatchedBypass (int maximumChannels, int maximumBlockSize)
{
    // Multi has already delayed the main signal; bypass owes only the OS delay.
    const auto capacity = juce::jmax (1, bypassDelaySamples + juce::jmax (1, maximumBlockSize) + 1);
    bypassDelayBuffer.setSize (juce::jmax (1, maximumChannels), capacity, false, false, true);
    bypassDelayBuffer.clear();
    bypassDelayWritePosition = 0;
}

void DB5035AudioProcessor::processLatencyMatchedDry (juce::AudioBuffer<float>& buffer,
                                                     bool writeDelayedSignalToOutput)
{
    if (bypassDelaySamples <= 0)
        return;

    const auto capacity = bypassDelayBuffer.getNumSamples();
    const auto channels = juce::jmin (buffer.getNumChannels(), bypassDelayBuffer.getNumChannels());

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        auto readPosition = bypassDelayWritePosition - bypassDelaySamples;
        if (readPosition < 0)
            readPosition += capacity;

        for (int channel = 0; channel < channels; ++channel)
        {
            const auto drySample = buffer.getSample (channel, sample);
            const auto delayedDrySample = bypassDelayBuffer.getSample (channel, readPosition);
            bypassDelayBuffer.setSample (channel, bypassDelayWritePosition, drySample);

            if (writeDelayedSignalToOutput)
                buffer.setSample (channel, sample, delayedDrySample);
        }

        if (++bypassDelayWritePosition >= capacity)
            bypassDelayWritePosition = 0;
    }
}

void DB5035AudioProcessor::processMatchBuffers (const juce::AudioBuffer<float>& dry,
                                                const juce::AudioBuffer<float>& wet) noexcept
{
    const auto samples = juce::jmin (dry.getNumSamples(), wet.getNumSamples());
    const auto channels = juce::jmin (dry.getNumChannels(), wet.getNumChannels());
    if (samples <= 0 || channels <= 0)
        return;

    for (int sample = 0; sample < samples; ++sample)
    {
        const auto dryL = dry.getSample (0, sample);
        const auto wetL = wet.getSample (0, sample);
        const auto dryR = channels > 1 ? dry.getSample (1, sample) : 0.0f;
        const auto wetR = channels > 1 ? wet.getSample (1, sample) : 0.0f;
        loudnessMatch.processSample (dryL, dryR, wetL, wetR);
    }
}

void DB5035AudioProcessor::resetListen() noexcept
{
    setSidechainListen (false);
    listenMix.setCurrentAndTargetValue (0.f);
}

void DB5035AudioProcessor::renderListen (juce::AudioBuffer<float>& main, bool external)
{
    const int frames = main.getNumSamples();
    const int channels = main.getNumChannels();
    const int factor = getOversamplingFactor();
    if (listenMix.getCurrentValue() == 0.f || wasExternalListen != external)
    {
        listenDelay.clear();
        listenCursor = 0;
        if (listenOversampler) listenOversampler->reset();
    }
    wasExternalListen = external;

    // The internal detector follows the upsampled main input. Use a separate
    // down-filter so auditioning cannot change the main filter's history.
    const bool downsample = ! external && listenOversampler != nullptr;
    if (downsample)
    {
        auto output = juce::dsp::AudioBlock<float> (listenOutput).getSubBlock (0, (size_t) frames);
        output.clear();
        auto up = listenOversampler->processSamplesUp (output);
        up.copyFrom (juce::dsp::AudioBlock<float> (detectorTap).getSubBlock (0, up.getNumSamples()));
        listenOversampler->processSamplesDown (output);
    }
    for (int i = 0; i < frames; ++i)
    {
        const float amount = listenMix.getNextValue();
        for (int c = 0; c < channels; ++c)
        {
            // External keys are held (not filtered up) by stretchDetectorWithoutFiltering.
            // Take the first sample of each hold and match the reported OS delay once.
            float key = downsample ? listenOutput.getSample (c, i) : detectorTap.getSample (c, i * factor);
            if (external && bypassDelaySamples > 0)
                std::swap (key, listenDelay.getWritePointer (c)[listenCursor]);
            main.setSample (c, i, (1.f - amount) * main.getSample (c, i) + amount * key);
        }
        if (++listenCursor >= listenDelay.getNumSamples()) listenCursor = 0;
    }
}

void DB5035AudioProcessor::processOversampledBlock (juce::AudioBuffer<float>& mainBuffer,
                                                    const juce::AudioBuffer<float>* sidechain,
                                                    bool measureMatch, juce::AudioBuffer<float>* filteredKey)
{
    if (mainOversampler == nullptr)
    {
        compressor.process (mainBuffer, sidechain, nullptr, filteredKey);
        if (measureMatch)
            resetMatchAccumulator();
        return;
    }

    auto mainInputBlock = juce::dsp::AudioBlock<const float> (mainBuffer);
    auto upsampledMainBlock = mainOversampler->processSamplesUp (mainInputBlock);

    if (upsampledMainBlock.getNumSamples() == 0)
    {
        compressor.process (mainBuffer, sidechain, nullptr, filteredKey);
        if (measureMatch)
            resetMatchAccumulator();
        return;
    }

    copyBlockToBuffer (upsampledMainBlock, oversampledMainBuffer);
    if (measureMatch)
    {
        copyAudioBuffer (oversampledMainBuffer, oversampledMatchDryBuffer);
        oversampledMatchWetBuffer.setSize (oversampledMainBuffer.getNumChannels(),
                                           oversampledMainBuffer.getNumSamples(), false, false, true);
    }

    const juce::AudioBuffer<float>* oversampledSidechain = nullptr;
    if (sidechain != nullptr && sidechain->getNumSamples() > 0)
    {
        stretchDetectorWithoutFiltering (*sidechain,
                                         oversampledSidechainBuffer,
                                         getOversamplingFactor(),
                                         oversampledMainBuffer.getNumSamples());
        oversampledSidechain = &oversampledSidechainBuffer;
    }

    compressor.process (oversampledMainBuffer, oversampledSidechain,
                        measureMatch ? &oversampledMatchWetBuffer : nullptr, filteredKey);
    if (measureMatch)
        processMatchBuffers (oversampledMatchDryBuffer, oversampledMatchWetBuffer);

    copyBufferToBlock (oversampledMainBuffer, upsampledMainBlock);

    auto mainOutputBlock = juce::dsp::AudioBlock<float> (mainBuffer);
    mainOversampler->processSamplesDown (mainOutputBlock);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DB5035AudioProcessor();
}
