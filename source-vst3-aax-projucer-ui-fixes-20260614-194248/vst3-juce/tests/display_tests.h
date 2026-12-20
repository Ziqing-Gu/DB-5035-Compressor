#pragma once
#include "ReadDisplayVST3.h"

namespace
{
void displayTests()
{
    using namespace qingaudio::display;
    using H = db5035::AgentHistory;
    auto query = [] (DB5035AudioProcessor& p)
    {
        void* ptr = nullptr;
        check (p.getVST3ClientExtensions()->queryIAudioProcessor (iidV1, &ptr) == 0 && ptr, "display QI");
        return static_cast<IReadDisplayV1*> (ptr);
    };
    auto p = std::make_unique<DB5035AudioProcessor>();
    auto* view = query (*p);
    auto& h = DB5035ProcessorTestAccess::history (*p);
    Frame f {};
    const auto read = [&]
    {
        check (view->readDisplay (&f, sizeof f) == 0 && f.size == 3192, "read contract");
        return f.state;
    };
    check (view->readDisplay (&f, sizeof f - 1) != 0 && ! f.size, "short buffer");
    check (view->readDisplay (nullptr, sizeof f) != 0, "null buffer");
    check (read() == State::unavailable && ! f.count, "permission");
    set (*p, "agentRead", 1);
    check (read() == State::unavailable && ! h.armed(), "no implicit capture");
    h.begin (10000);
    check (read() == State::unavailable && ! f.count && f.generation, "armed empty");
    const auto gen = f.generation;
    H::Frame sample { 0, INT64_MIN, 48000, 256, 2, 0, 0, { -17, -19, 2 } };
    for (int i = 0; i < 161; ++i)
    {
        sample.peaks.gainReductionDb = i * 0.1f;
        h.publish (sample, false);
    }
    check (read() == State::measured && f.generation == gen && f.count == 128 && f.curves == 3
           && f.firstSample == 33 * 256 && f.sampleStep == 256 && f.sampleRate == 48000, "clock");
    check (f.data[0].signal == Signal::input && f.data[1].signal == Signal::output
           && f.data[2].signal == Signal::reduction && f.data[2].unit == Unit::dB
           && f.data[0].unit == Unit::dBFS && f.data[1].unit == Unit::dBFS, "units");
    for (int i = 0; i < 128; ++i)
        check (f.data[0].value[i] == -17 && f.data[1].value[i] == -19 && f.data[2].channel == -1
               && f.data[2].value[i] == (i + 33) * 0.1f, "point parity");
    const auto rev = f.revision;
    h.freeze();
    check (read() == State::frozen && f.revision > rev, "freeze");
    const auto frozen = f;
    { std::unique_ptr<juce::AudioProcessorEditor> ui (p->createEditor()); }
    check (read() == State::frozen && ! std::memcmp (&f, &frozen, sizeof f), "closed UI");
    { std::unique_ptr<juce::AudioProcessorEditor> ui (p->createEditor()); }
    check (read() == State::frozen && f.generation == gen, "reopen");
    set (*p, "agentRead", 0);
    check (read() == State::unavailable && ! f.count && ! f.generation, "revoked");
    h.release();
    set (*p, "agentRead", 1);
    h.begin (10000, juce::Time::getMillisecondCounterHiRes() - 1);
    h.publish (sample, false);
    check (read() == State::expired && ! f.count, "TTL");
    h.release (true);
    check (read() == State::expired, "expired marker");
    h.begin (10000);
    h.publish (sample, false);
    sample.samples = 64;
    h.publish (sample, false);
    check (read() == State::unavailable && ! f.count && gen != f.generation, "uneven");
    h.release();
    h.begin (10000);
    sample.project = 0; h.publish (sample, false);
    sample.project = 2000; h.publish (sample, false);
    check (read() == State::unavailable && ! f.count, "host seek");
    h.release();
    h.begin (10000);
    h.publish (sample, true);
    check (read() == State::unavailable && ! f.count, "offline not measured");
    h.release();
    p.reset();
    check (read() == State::unavailable && ! f.count, "retained handle after destruction");
    view->release();
}
}
