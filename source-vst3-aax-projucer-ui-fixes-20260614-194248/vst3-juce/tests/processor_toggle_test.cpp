#include "PluginProcessor.h"
#include "KeyPanel.h"
#include <iostream>
#include <cstring>
#include <stdexcept>

struct DB5035ProcessorTestAccess
{
    static void flushAgent (DB5035AudioProcessor& p) { p.handleUpdateNowIfNeeded(); }
    static db5035::AgentHistory& history (DB5035AudioProcessor& p) { return p.agentHistory; }
    static size_t blocks (const DB5035AudioProcessor& p) { return p.loudnessMatch.getBlockCount(); }
    static std::vector<unsigned char> measurementSnapshot (const DB5035AudioProcessor& p)
    {
        const auto* bytes = reinterpret_cast<const unsigned char*> (&p.loudnessMatch);
        std::vector<unsigned char> result (bytes, bytes + sizeof (p.loudnessMatch));
        for (const auto* b : { &p.matchDryBuffer, &p.matchWetBuffer,
                              &p.oversampledMatchDryBuffer, &p.oversampledMatchWetBuffer })
            for (int c = 0; c < b->getNumChannels(); ++c)
            {
                const auto* start = reinterpret_cast<const unsigned char*> (b->getReadPointer (c));
                result.insert (result.end(), start, start + sizeof (float) * b->getNumSamples());
            }
        return result;
    }
};

namespace
{
int checks = 0;
void check (bool ok, const char* message)
{
    ++checks;
    if (! ok) throw std::runtime_error (message);
}
void set (DB5035AudioProcessor& p, const char* id, float plain)
{
    auto* param = p.getValueTreeState().getParameter (id);
    if (param == nullptr) throw std::runtime_error ("missing parameter");
    param->setValueNotifyingHost (param->convertTo0to1 (plain));
}
float gain (DB5035AudioProcessor& p)
{
    return p.getValueTreeState().getRawParameterValue ("makeupGain")->load();
}
struct PlayHead : juce::AudioPlayHead
{
    int64_t sample = 0;
    bool playing = true;
    mutable int reads = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        ++reads;
        PositionInfo info;
        info.setIsPlaying (playing);
        info.setTimeInSamples (sample);
        return info;
    }
};
void fill (juce::AudioBuffer<float>& audio, int64_t start, double rate)
{
    for (int c = 0; c < audio.getNumChannels(); ++c)
        for (int n = 0; n < audio.getNumSamples(); ++n)
            audio.setSample (c, n, 0.3f * (float) std::sin ((start + n) * (c + 1) * 700.0 * 6.283185307179586 / rate));
}
void block (DB5035AudioProcessor& p, PlayHead& head, int size = 480)
{
    juce::AudioBuffer<float> b (2, size);
    fill (b, head.sample, 48000.0);
    juce::MidiBuffer midi;
    p.processBlock (b, midi);
    head.sample += size;
}
void stateTests()
{
    DB5035AudioProcessor p;
    check (p.isLoudnessMeasurementEnabled(), "default must be ON");
    const auto& params = p.getParameters();
    bool auOrder = params.size() == 14 && params[12]->getVersionHint() == 2
                   && params.getLast()->getVersionHint() == 3;
    for (int i = 0; i < params.size() - 2; ++i)
        auOrder = auOrder && params[i]->getVersionHint() == 1;
    check (auOrder, "new parameter must follow old parameters in both VST3 and AU ordering");
    auto* access = p.getValueTreeState().getParameter ("agentRead");
    check (access && access == params.getLast() && access->isAutomatable() && access->isBoolean()
           && access->getName (64) == "Agent Read" && access->getDefaultValue() == 0.f,
           "expected a default-off host automation switch");
    juce::MemoryBlock on, off;
    p.getStateInformation (on);
    set (p, "loudnessMeasurement", 0);
    p.getStateInformation (off);
    p.setStateInformation (on.getData(), (int) on.getSize());
    check (p.isLoudnessMeasurementEnabled(), "ON round trip failed");
    p.setStateInformation (off.getData(), (int) off.getSize());
    check (! p.isLoudnessMeasurementEnabled(), "OFF round trip failed");
    auto xml = juce::AudioProcessor::getXmlFromBinary (on.getData(), (int) on.getSize());
    auto legacy = juce::ValueTree::fromXml (*xml);
    legacy.removeChild (legacy.getChildWithProperty ("id", "loudnessMeasurement"), nullptr);
    legacy.removeProperty ("loudnessMeasurement", nullptr);
    juce::MemoryBlock legacyBytes;
    juce::AudioProcessor::copyXmlToBinary (*legacy.createXml(), legacyBytes);
    p.setStateInformation (legacyBytes.getData(), (int) legacyBytes.getSize());
    check (p.isLoudnessMeasurementEnabled(), "legacy session loaded after OFF must default ON");
}
void lifecycleTests()
{
    DB5035AudioProcessor p;
    PlayHead head;
    p.setPlayHead (&head);
    p.prepareToPlay (48000, 480);
    for (int i = 0; i < 40; ++i) block (p, head);
    check (DB5035ProcessorTestAccess::blocks (p) == 1, "first 400 ms must form one block, without a second reset");
    check (p.hasMatchData(), "ON playback must enable Match when data is ready");
    set (p, "loudnessMeasurement", 0);
    auto frozen = DB5035ProcessorTestAccess::measurementSnapshot (p);
    auto oldGain = gain (p);
    auto reads = head.reads;
    for (int i = 0; i < 100; ++i) block (p, head);
    check (! p.hasMatchData() && ! p.isMatchMeasuring(), "OFF must disable Match and measuring");
    check (! p.applyLoudnessMatch() && gain (p) == oldGain, "OFF Match must not write Gain");
    check (reads == head.reads, "OFF must not poll the playhead");
    check (frozen == DB5035ProcessorTestAccess::measurementSnapshot (p), "OFF must freeze measurement state and buffers");
    set (p, "loudnessMeasurement", 1);
    check (! p.hasMatchData(), "ON must not expose stale result");
    for (int i = 0; i < 39; ++i) block (p, head);
    check (! p.hasMatchData() && DB5035ProcessorTestAccess::blocks (p) == 0, "ON must start a fresh 400 ms window");
    block (p, head);
    check (p.hasMatchData(), "new ON measurement must become ready at 400 ms");
    const auto target = p.getMatchGainDb();
    check (p.applyLoudnessMatch() && std::abs (gain (p) - target) <= 0.011f, "single-click Match must apply target Gain");
    for (int i = 0; i < 40; ++i) block (p, head);
    check (p.hasMatchData(), "Match must begin a new measurement");
    head.playing = false;
    frozen = DB5035ProcessorTestAccess::measurementSnapshot (p);
    for (int i = 0; i < 20; ++i) block (p, head);
    check (frozen == DB5035ProcessorTestAccess::measurementSnapshot (p), "stopped transport must not accumulate");
    juce::MemoryBlock sameOn;
    p.getStateInformation (sameOn);
    p.setStateInformation (sameOn.getData(), (int) sameOn.getSize());
    check (! p.hasMatchData(), "preset restore must discard old measurement even when toggle stays ON");
    p.releaseResources();
}
void audioTests()
{
    for (int os = 0; os < 4; ++os)
        for (int channels : { 1, 2 })
            for (double rate : { 44100.0, 48000.0, 96000.0 })
            {
                DB5035AudioProcessor on, off;
                PlayHead a, b;
                for (auto* p : { &on, &off })
                {
                    p->setPlayConfigDetails (channels, channels, rate, 256);
                    set (*p, "oversampling", (float) os);
                    set (*p, "makeupGain", 2.37f);
                    set (*p, "blend", 37.0f);
                    set (*p, "threshold", -20.0f);
                    p->prepareToPlay (rate, 256);
                }
                on.setPlayHead (&a); off.setPlayHead (&b);
                set (off, "loudnessMeasurement", 0);
                auto frozen = DB5035ProcessorTestAccess::measurementSnapshot (off);
                bool identical = true;
                juce::MidiBuffer midi;
                for (int n = 0; n < 200; ++n)
                {
                    juce::AudioBuffer<float> x (channels, 256), y (channels, 256);
                    fill (x, a.sample, rate); y.makeCopyOf (x);
                    if (n == 100) set (off, "loudnessMeasurement", 1);
                    if (n == 150) set (off, "loudnessMeasurement", 0);
                    on.processBlock (x, midi); off.processBlock (y, midi);
                    if (n == 99)
                        check (frozen == DB5035ProcessorTestAccess::measurementSnapshot (off),
                               "OFF measurement buffers/filters changed in audio matrix");
                    for (int c = 0; c < channels; ++c)
                        identical = identical && std::memcmp (x.getReadPointer (c), y.getReadPointer (c), 256 * sizeof (float)) == 0;
                    a.sample += 256; b.sample += 256;
                }
                check (identical, "ON/OFF/toggling changed audio output");
                check (gain (on) == gain (off), "toggle changed Gain");
                on.releaseResources(); off.releaseResources();
            }
}

void keyTests()
{
    DB5035AudioProcessor p;
    PlayHead head;
    p.setPlayHead (&head);
    set (p, "loudnessMeasurement", 0);
    set (p, "externalSidechain", 1);
    juce::MemoryBlock legacy, saved;
    p.getStateInformation (legacy);
    auto mix = db5035::KeyMix::decode (
        "<Keys host='1'><Key role='1' id='a' name='Kick &amp; Snare' db='-6'/>"
        "<Key role='1' id='a'/><Key role='2' id='b'/><Key role='3' id='c'/><Key role='4' id='d'/></Keys>");
    check (mix.sources.size() == 3 && mix.includeHost, "Multi must reject duplicate or invalid routes");
    auto& keys = p.sidechainKeys();
    p.selectCompareSlot (0);
    keys.setMix (mix, &p.getUndoManager());
    check (p.getUndoManager().undo() && keys.count() == 0, "undo Multi selection");
    check (p.getUndoManager().redo() && keys.count() == 3, "redo Multi selection");
    p.copyActiveCompareSlotToOther();
    keys.setMix ({});
    p.selectCompareSlot (0);
    check (keys.mix().encode() == mix.encode(), "A/B route recall");
    p.getStateInformation (saved);
    p.setStateInformation (legacy.getData(), (int) legacy.getSize());
    check (keys.count() == 0, "legacy preset must not inherit Multi");
    p.setStateInformation (saved.getData(), (int) saved.getSize());
    check (keys.mix().encode() == mix.encode(), "Multi state roundtrip");
    p.selectCompareSlot (1);
    check (keys.count() == 0, "B must keep DAW-only routing across project restore");
    p.selectCompareSlot (0);
    check (keys.count() == 3, "A must keep its stored Multi sources");

    for (int os : { 0, 1, 2, 3 })
    {
        set (p, "oversampling", (float) os);
        set (p, "externalSidechain", 0);
        p.prepareToPlay (48000, 128);
        const auto base = p.getLatencySamples();
        set (p, "externalSidechain", 1);
        const auto frozen = DB5035ProcessorTestAccess::measurementSnapshot (p);
        juce::MidiBuffer midi;
        head.sample = 0;
        bool aligned = true;
        for (int n : { 64, 33, 31, 96, 32, 128 })
        {
            juce::AudioBuffer<float> b (2, n);
            b.clear();
            if (! head.sample) b.setSample (0, 0, 1.f);
            p.processBlockBypassed (b, midi);
            for (int i = 0; i < n; ++i)
                aligned &= b.getSample (0, i) == (head.sample + i == 128 + base ? 1.f : 0.f);
            head.sample += n;
        }
        check (aligned && p.getLatencySamples() == 128 + base, "bypass must delay Multi and OS exactly once");
        for (int i = 0; i < 200; ++i) block (p, head, 128);
        check (! keys.receiving() && p.getMeters().gainReductionDb == 0.f, "missing keys must not trigger internal detector");
        check (frozen == DB5035ProcessorTestAccess::measurementSnapshot (p), "Multi must not enable LUFS");
        set (p, "externalSidechain", 0);
        block (p, head, 128);
        check (p.getLatencySamples() == base, "EXT off must restore original latency");
        p.releaseResources();
    }
}
void keyGestureTests()
{
    db5035::KeyLevel level;
    level.setSize (120, 28);
    auto mouse = [&] (float y, int mods = 0, int clicks = 1, bool dragged = false)
    {
        const auto time = juce::Time::getCurrentTime();
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(),
            { 30.f, y }, juce::ModifierKeys (mods | juce::ModifierKeys::leftButtonModifier),
            1.f, 0.f, 0.f, 0.f, 0.f, &level, &level, time, { 30.f, 12.f }, time, clicks, dragged);
    };
    std::vector<db5035::KeyLevel::Gesture> phases;
    level.onLevel = [&] (float, auto phase) { phases.push_back (phase); };
    level.mouseDown (mouse (12.f));
    level.mouseDrag (mouse (4.f, 0, 1, true));
    check (level.value() == 2.f, "vertical drag rate");
    // Returning to the original Y does not end the mouse's drag history.
    level.mouseDrag (mouse (12.f, juce::ModifierKeys::shiftModifier, 1, true));
    check (std::abs (level.value() - 1.8f) < 0.0001f, "Shift must slow an existing drag tenfold");
    level.mouseUp (mouse (12.f, 0, 1, true));
    using Step = db5035::KeyLevel::Gesture;
    check (phases == std::vector<Step> {Step::first, Step::moving, Step::finish}, "one transaction per drag");
    level.mouseDown (mouse (12.f, juce::ModifierKeys::altModifier));
    level.mouseDrag (mouse (3.f, 0, 1, true));
    level.mouseUp (mouse (3.f, 0, 1, true));
    check (level.value() == 0.f && phases.back() == Step::single, "Alt/Option click must reset without dragging");
    auto edit = [&] (const juce::String& s, bool discard = false)
    {
        level.mouseDoubleClick (mouse (12.f, 0, 2));
        auto* input = level.getCurrentTextEditor();
        check (input && input->getHighlightedRegion().getLength() == input->getText().length(), "double-click input and select all");
        input->setText (s, false);
        level.hideEditor (discard);
    };
    edit ("-4.125 dB");
    check (level.value() == -4.125f, "manual dB entry lost precision");
    edit ("-inf");
    check (level.value() == db5035::KeyRoute::silence && juce::Decibels::decibelsToGain (level.value()) == 0.f, "literal mute");
    edit ("+27");
    check (level.value() == 24.f, "entry ceiling");
    edit ("12xyz");
    check (level.value() == 24.f, "invalid text must preserve value");
    edit ("-12", true);
    check (level.value() == 24.f, "discarded edit must not commit");
    edit (juce::String::fromUTF8 (u8"−∞ dB"));
    check (level.value() == db5035::KeyRoute::silence, "typed infinity");

    db5035::KeyMix config;
    db5035::KeyRoute sender { "probe-A", "Vocal", 1, 0.f, true };
    DB5035AudioProcessor p;
    p.prepareToPlay (48000, 128);
    set (p, "externalSidechain", 1);
    auto& keys = p.sidechainKeys();
    config.update (sender, false, -7.125f);
    keys.setMix (config);
    PlayHead play;
    p.setPlayHead (&play);
    block (p, play, 64);
    check (keys.count() == 0 && p.getLatencySamples() == 0, "pre-setting must not switch on Multi");
    config.update (sender, true, config.sources[0].db);
    keys.setMix (config);
    block (p, play, 64);
    check (keys.count() == 1 && p.getLatencySamples() == 128 && keys.mix().sources[0].db == -7.125f, "reactivate remembered gain");
    config.dawOnly();
    keys.setMix (config);
    block (p, play, 64);
    check (p.getLatencySamples() == 0 && keys.count() == 0, "DAW only removes receiver latency");
    juce::MemoryBlock state;
    p.getStateInformation (state);
    keys.setMix ({});
    p.setStateInformation (state.getData(), (int) state.getSize());
    const auto recalled = keys.mix();
    check (recalled.sources.size() == 1 && recalled.sources[0].db == -7.125f
           && recalled.includeHost && ! recalled.sources[0].enabled && keys.count() == 0, "DAW only must remember disabled levels in a project");
    p.releaseResources();
}
void listenTests()
{
    for (int os : {0, 1, 2, 3})
    {
        DB5035AudioProcessor reference, monitor;
        PlayHead clock;
        for (auto* p : { &reference, &monitor })
        {
            p->setPlayHead (&clock);
            check (p->getBus (true, 1)->enable (true), "enable DAW key bus");
            set (*p, "oversampling", (float) os);
            set (*p, "externalSidechain", 1);
            set (*p, "threshold", -20);
            set (*p, "sidechainHPF", 300);
            p->sidechainKeys().setMix (db5035::KeyMix::decode (
                "<Keys host='1'><Key role='3' id='silent-sender'/></Keys>"));
            p->prepareToPlay (48000, 256);
        }
        const int latency = reference.getLatencySamples();
        monitor.setSidechainListen (true);
        juce::MidiBuffer midi;
        auto run = [&] (int mode)
        {
            juce::AudioBuffer<float> data (4, 256);
            data.clear();
            for (int i = 0; i < 256; ++i)
            {
                const auto t = clock.sample + i;
                const auto sine = [t] (int hz) { return (float) std::sin (t * hz * juce::MathConstants<double>::twoPi / 48000.0); };
                if (mode == 1)
                {
                    data.setSample (0, i, 0.25f * sine (440));
                    data.setSample (1, i, 0.25f * sine (220));
                    data.setSample (2, i, 0.5f * sine (40));
                    data.setSample (3, i, 0.5f * sine (3000));
                }
                else if (mode == 2 && i == 17) data.setSample (2, i, 0.5f);
            }
            auto normal = data;
            monitor.processBlock (data, midi);
            reference.processBlock (normal, midi);
            clock.sample += 256;
            check (reference.getMeters().gainReductionDb == monitor.getMeters().gainReductionDb, "monitor changed gain reduction");
            if (! monitor.isSidechainListening() && mode == 1)
                for (int ch = 0; ch < 2; ++ch)
                    check (std::memcmp (data.getReadPointer (ch), normal.getReadPointer (ch), 256 * sizeof (float)) == 0,
                           "SC signal leaked into resumed or offline output");
            return data;
        };
        run (0); run (0);
        run (2);
        const auto impulse = run (0);
        check (std::abs (impulse.getSample (0, latency - 256 + 17) - 0.5f) < 1.e-5f,
               "SC Listen must align the external impulse with OS and Multi latency");
        double low = 0., high = 0.;
        for (int i = 0; i < 82; ++i)
        {
            auto blockOut = run (1);
            if (i > 10)
            {
                for (int j = 0; j < 256; ++j)
                {
                    low += std::pow (blockOut.getSample (0, j), 2);
                    high += std::pow (blockOut.getSample (1, j), 2);
                }
            }
        }
        check (high > 100 && low < high * 0.04, "listen must contain the filtered stereo key, not main audio");
        check (monitor.hasMatchData() && monitor.getMatchGainDb() == reference.getMatchGainDb(),
               "listening must not change Match result");
        check (monitor.getLatencySamples() == latency, "listen changed latency");
        monitor.setSidechainListen (false);
        run (0); run (1);
        for (auto* p : { &reference, &monitor }) set (*p, "externalSidechain", 0);
        monitor.setSidechainListen (true);
        run (1);
        check (run (1).getMagnitude (0, 256) > 0.1f, "internal detector listen");
        monitor.setNonRealtime (true);
        run (1);
        check (! monitor.isSidechainListening(), "offline bounce must disengage monitor");
        monitor.setNonRealtime (false);
        monitor.setSidechainListen (true);
        juce::MemoryBlock state;
        monitor.getStateInformation (state);
        monitor.setStateInformation (state.getData(), (int) state.getSize());
        check (! monitor.isSidechainListening(), "listen restored with a session");
        monitor.setSidechainListen (true);
        juce::AudioBuffer<float> bypass (4, 256);
        bypass.clear();
        monitor.processBlockBypassed (bypass, midi);
        check (! monitor.isSidechainListening(), "host bypass must disable listen");
        monitor.releaseResources();
        reference.releaseResources();
    }
}
juce::TextButton* findButton (juce::Component& parent, const juce::String& id)
{
    for (auto* child : parent.getChildren())
    {
        if (child->getComponentID() == id) return dynamic_cast<juce::TextButton*> (child);
        if (auto* found = findButton (*child, id)) return found;
    }
    return nullptr;
}

void modeTests()
{
    DB5035AudioProcessor p;
    PlayHead head;
    p.setPlayHead (&head);
    check (p.getBus (true, 1)->enable (true), "enable sidechain bus for mode tests");
    p.prepareToPlay (48000, 256);
    auto mix = db5035::KeyMix::decode ("<Keys host='1'><Key role='1' id='unavailable' db='-4.75'/></Keys>");
    p.sidechainKeys().setMix (mix);
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    auto* mode = findButton (*editor, "sidechainMode");
    auto* original = findButton (*editor, "panelSidechain");
    check (mode && original, "sidechain buttons missing");
    p.setSidechainListen (true);
    auto verifySource = [&] (bool external)
    {
        auto* parameter = p.getValueTreeState().getRawParameterValue ("externalSidechain");
        check (mode->getButtonText() == (external ? "EX" : "INNER") && mode->getToggleState() == external
               && original->getToggleState() == external && (parameter->load() > 0.5f) == external,
               "sidechain mode must stay in sync with the panel and host");
        check (p.sidechainKeys().mix().encode() == mix.encode(), "switching source lost saved level or routing");
        juce::AudioBuffer<float> data (4, 256);
        juce::MidiBuffer midi;
        for (int blockIndex = 0; blockIndex < 6; ++blockIndex)
        {
            data.clear();
            for (int n = 0; n < 256; ++n)
            {
                const auto sample = (float) std::sin ((head.sample + n) * 0.2);
                data.setSample (0, n, 0.2f * sample); // INNER: left only
                data.setSample (3, n, 0.3f * sample); // EX: right only
            }
            p.processBlock (data, midi);
            head.sample += 256;
        }
        check (p.isSidechainListening() && data.getMagnitude (external ? 1 : 0, 0, 256) > 0.15f
               && data.getMagnitude (external ? 0 : 1, 0, 256) < 0.001f, "listen did not follow selected detector");
        check (p.getLatencySamples() == (external ? 256 : 0), "incorrect Multi latency when switching source");
    };
    verifySource (false);
    mode->setToggleState (true, juce::sendNotificationSync);
    verifySource (true);
    original->setToggleState (false, juce::sendNotificationSync);
    verifySource (false);
    set (p, "externalSidechain", 1);
    verifySource (true);
    mode->setToggleState (false, juce::sendNotificationSync);
    verifySource (false);
    editor.reset();
    p.releaseResources();
}

void disconnectedExternalTests()
{
    for (int os : { 0, 1, 2, 3 })
        for (int channels : { 1, 2 })
        {
            DB5035AudioProcessor p;
            PlayHead head;
            p.setPlayConfigDetails (channels, channels, 48000., 256);
            p.setPlayHead (&head);
            set (p, "oversampling", (float) os);
            set (p, "externalSidechain", 1.f);
            set (p, "threshold", -25.f);
            set (p, "ratio", 5.f);
            p.prepareToPlay (48000, 256);
            const int latency = p.getLatencySamples();
            check (! p.getBus (true, 1)->isEnabled() && p.sidechainKeys().count() == 0, "empty EX test setup");

            juce::MidiBuffer midi;
            auto render = [&] (int frames)
            {
                juce::AudioBuffer<float> audio (channels, frames);
                fill (audio, head.sample, 48000.);
                p.processBlock (audio, midi);
                head.sample += frames;
                return audio.getMagnitude (0, frames);
            };
            p.setSidechainListen (true);
            bool silent = true;
            for (int frames : { 29, 227, 256, 128, 64, 256 })
                silent &= render (frames) == 0.f;
            check (silent && p.isSidechainListening(), "unrouted EX must audition digital silence, including the first sample");
            check (p.getMeters().gainReductionDb == 0.f, "unrouted EX must not compress from programme input");
            p.setSidechainListen (false);
            render (256);
            check (render (256) > 0.05f && p.getMeters().gainReductionDb == 0.f,
                   "disabling EX listen must restore programme without self-keying");

            set (p, "externalSidechain", 0.f);
            p.setSidechainListen (true);
            for (int i = 0; i < 12; ++i) render (256);
            check (render (256) > 0.1f && p.getMeters().gainReductionDb > 0.f, "INNER must still detect programme");
            set (p, "externalSidechain", 1.f);
            check (render (127) == 0.f && render (256) == 0.f, "INNER history leaked into disconnected EX");
            check (p.getLatencySamples() == latency, "empty EX must not add latency");
            set (p, "externalSidechain", 0.f);
            check (render (256) > 0.1f, "switching back to INNER must restore audition");
            p.releaseResources();
        }
}

void helpTests (DB5035AudioProcessor& p, int style)
{
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    juce::TextButton* help = nullptr;
    for (auto* child : editor->getChildren())
        if (auto* button = dynamic_cast<juce::TextButton*> (child))
            if (button->getButtonText() == "HELP" || button->getButtonText() == "?")
                help = button;

    check (help && help->onClick, "Help command missing");
    help->onClick();
    juce::Viewport* viewport = nullptr;
    juce::TextButton* close = nullptr;
    for (auto* overlay : editor->getChildren())
        if (overlay->isVisible())
            for (auto* item : overlay->getChildren())
            {
                if (auto* view = dynamic_cast<juce::Viewport*> (item)) viewport = view;
                if (auto* button = dynamic_cast<juce::TextButton*> (item))
                    if (button->getButtonText() == "CLOSE") close = button;
            }

    check (viewport && viewport->getViewedComponent() && close && close->onClick, "Help overlay missing");
    const auto output = juce::SystemStats::getEnvironmentVariable ("DB5035_HELP_PREVIEW", {});
    for (int width : { 900, 1200, 1920 })
    {
        editor->setSize (width, width * 780 / 1200);
        auto& page = *viewport->getViewedComponent();
        viewport->setViewPosition (0, 0);
        check (page.getWidth() <= viewport->getViewWidth(), "Help is clipped horizontally");
        if (output.isNotEmpty())
        {
            auto file = juce::File (output).getChildFile ("help-" + juce::String (style) + "-"
                                                         + juce::String (width) + ".png");
            juce::MemoryOutputStream stream;
            const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
            check (juce::PNGImageFormat().writeImageToStream (image, stream)
                       && file.replaceWithData (stream.getData(), stream.getDataSize()), "Could not write Help preview");
        }
        viewport->setViewPosition (0, page.getHeight());
        check (viewport->getViewPositionY() + viewport->getViewHeight() >= page.getHeight(),
               "Cannot reach the end of Help");
    }
    close->onClick();
    check (! viewport->getParentComponent()->isVisible(), "Help is still visible after CLOSE");
}

void editorTests()
{
    DB5035AudioProcessor p;
    const auto oldStyle = p.getUiStyle();
    PlayHead head;
    p.setPlayHead (&head);
    p.prepareToPlay (48000, 480);
    for (int style : { 0, 1 })
    {
        p.setUiStyle (style);
        helpTests (p, style);
        for (bool enabled : { false, true })
        {
            set (p, "loudnessMeasurement", enabled ? 1.0f : 0.0f);
            for (int i = 0; i < 40; ++i) block (p, head);
            std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
            juce::TextButton* toggle = nullptr;
            juce::TextButton* match = nullptr;
            bool hasKeys = false;
            juce::TextButton* listen = nullptr;
            for (auto* child : editor->getChildren())
                if (auto* button = dynamic_cast<juce::TextButton*> (child))
                {
                    if (button->getButtonText().startsWith ("LUFS ")) toggle = button;
                    if (button->getButtonText() == "SC") hasKeys = true;
                    if (button->getButtonText() == "SC LISTEN") listen = button;
                    if (button->getButtonText() == "MATCH"
                        || button->getButtonText().startsWith ("M ")) match = button;
                }
            check (toggle != nullptr && match != nullptr, "both skins must contain the toggle and Match");
            check (hasKeys && listen, "both skins must expose SC and SC LISTEN");
            const auto* source = findButton (*editor, "sidechainMode");
            check (source && source->isVisible() && source->getButtonText() == "INNER", "default INNER selector missing");
            listen->setToggleState (true, juce::sendNotificationSync);
            check (p.isSidechainListening(), "listen button must toggle the processor");
            check (toggle->getToggleState() == enabled, "toggle UI disagrees with saved parameter");
            check (match->isEnabled() == enabled, "Match must be disabled OFF and usable with ready ON data");
            for (int width : { 400, 640, 820, 856, 857, 858, 1120, 1200, 1920 })
            {
                editor->setSize (width, style == 0 ? width * 450 / 1120 : 28 + width * 199 / 1200);
                std::vector<juce::Rectangle<int>> bounds;
                for (auto* child : editor->getChildren())
                    if (dynamic_cast<juce::TextButton*> (child) != nullptr && child->isVisible())
                        bounds.push_back (child->getBoundsInParent());
                bool fits = true;
                for (size_t i = 0; i < bounds.size(); ++i)
                {
                    fits = fits && bounds[i].getX() >= 0 && bounds[i].getRight() <= width;
                    for (size_t j = i + 1; j < bounds.size(); ++j)
                        fits = fits && ! bounds[i].intersects (bounds[j]);
                }
                check (fits, "command buttons overlap or clip at supported window width");
            }
            editor.reset();
            check (! p.isSidechainListening(), "closing the editor must disable listen");
        }
        p.sidechainKeys().setMix (db5035::KeyMix::decode ("<Keys><Key role='1' id='A'/></Keys>"));
        for (const bool ext : { false, true })
        {
            set (p, "externalSidechain", ext ? 1.f : 0.f);
            std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
            bool found = false;
            for (auto* child : editor->getChildren())
                if (auto* button = dynamic_cast<juce::TextButton*> (child))
                    if (button->getButtonText() == "SC 1" && button->getToggleState() == ext) found = true;
            const auto* mode = findButton (*editor, "sidechainMode");
            check (found && mode && mode->getButtonText() == (ext ? "EX" : "INNER"),
                   "SC count and selected source must be separate in both skins");
        }
        p.sidechainKeys().setMix ({});
        set (p, "externalSidechain", 0);
    }
    p.setUiStyle (oldStyle);
    p.releaseResources();
}
}
#include "agent_tests.h"
#include "display_tests.h"
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    try
    {
        if (argc == 2 && std::string (argv[1]) == "--agent-host") return agentHost();
        stateTests(); lifecycleTests(); audioTests(); keyTests(); keyGestureTests(); listenTests(); modeTests();
        disconnectedExternalTests(); editorTests(); agentTests();
        displayTests();
        std::cout << "PASS: " << checks << " processor runtime checks\n";
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "FAIL after " << checks << " checks: " << e.what() << '\n';
        return 1;
    }
}
