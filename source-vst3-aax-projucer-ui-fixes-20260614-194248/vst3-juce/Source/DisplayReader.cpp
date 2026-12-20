#include "PluginProcessor.h"
#include "ReadDisplayVST3.h"
#include <cmath>
#include <cstring>
#include <new>

namespace db5035
{
using namespace qingaudio::display;

// A retained interface must outlive component teardown without keeping its
// processor, editor, sockets or history alive. Allocated only on the first QI.
class DisplayReader final : public IReadDisplayV1
{
public:
    explicit DisplayReader (DB5035AudioProcessor& p) : owner (&p) {}
    Steinberg::uint32 PLUGIN_API addRef() override { return ++refs; }
    Steinberg::uint32 PLUGIN_API release() override
    {
        const auto n = --refs;
        if (n == 0) delete this;
        return n;
    }
    Steinberg::tresult PLUGIN_API queryInterface (const Steinberg::TUID iid, void** obj) override
    {
        if (! obj) return Steinberg::kInvalidArgument;
        *obj = nullptr;
        if (! iid || (std::memcmp (iid, iidV1, 16) != 0 && std::memcmp (iid, Steinberg::FUnknown_iid, 16) != 0))
            return Steinberg::kNoInterface;
        *obj = static_cast<IReadDisplayV1*> (this);
        addRef();
        return Steinberg::kResultOk;
    }
    void detach()
    {
        const std::lock_guard<std::mutex> guard (connection);
        owner = nullptr;
    }

    Steinberg::tresult PLUGIN_API readDisplay (Frame* out, Steinberg::uint32 bytes) override
    {
        if (! out || bytes != sizeof (Frame)) return Steinberg::kInvalidArgument;
        *out = {};
        out->size = sizeof (Frame);
        const std::unique_lock<std::mutex> guard (connection, std::try_to_lock);
        if (! guard.owns_lock()) out->state = State::busy;
        else if (owner && owner->isAgentEnabled())
        {
            auto& history = owner->agentHistory;
            const std::unique_lock<std::mutex> pin (history.lifetime, std::try_to_lock);
            if (! pin.owns_lock()) out->state = State::busy;
            else if (auto* w = history.snapshot())
            {
                if (w->expiresAt > 0 && juce::Time::getMillisecondCounterHiRes() >= w->expiresAt)
                    out->state = State::expired;
                else
                    copy (*w, *out);
            }
            else if (history.expired) out->state = State::expired;

            if (! owner->isAgentEnabled())
            {
                *out = {};
                out->size = sizeof (Frame);
            }
        }
        return Steinberg::kResultOk;
    }

private:
    static void copy (const AgentHistory::Window& w, Frame& f) noexcept
    {
        const auto end = w.end.load (std::memory_order_acquire);
        const auto count = w.count.load (std::memory_order_acquire);
        f.generation = w.generation;
        f.revision = static_cast<uint64_t> (count) * 2 + (end == AgentHistory::End::live ? 0 : 1);
        if (count == 0) return;
        const auto start = std::max (0, count - 128);
        const auto& first = w.frames[start];
        if (! std::isfinite (first.rate) || first.rate < 1 || first.rate > UINT32_MAX
            || std::floor (first.rate) != first.rate || first.samples <= 0) return;
        // V1 has one clock. Reject irregular blocks, host seeks and changes in
        // clock availability rather than stitching across gaps or inventing samples.
        for (int i = start; i < count; ++i)
        {
            const auto& row = w.frames[i];
            const auto delta = static_cast<uint64_t> (i - start) * static_cast<uint64_t> (first.samples);
            if (row.samples != first.samples || row.rate != first.rate || row.channels != first.channels
                || row.start != first.start + static_cast<int64_t> (delta)
                || (row.project == INT64_MIN) != (first.project == INT64_MIN)
                || (row.project != INT64_MIN && (row.project < first.project
                    || static_cast<uint64_t> (row.project) - static_cast<uint64_t> (first.project) != delta))
                || ! std::isfinite (row.peaks.inputDb) || ! std::isfinite (row.peaks.outputDb)
                || ! std::isfinite (row.peaks.gainReductionDb)) return;
        }
        f.state = end == AgentHistory::End::live ? State::measured : State::frozen;
        f.firstSample = static_cast<uint64_t> (first.start); // capture-relative, as in native read
        f.sampleStep = static_cast<uint32_t> (first.samples);
        f.sampleRate = static_cast<uint32_t> (first.rate);
        f.count = static_cast<uint32_t> (count - start);
        f.curves = 3;
        f.data[0] = { Signal::input, Unit::dBFS, -1, {} };
        f.data[1] = { Signal::output, Unit::dBFS, -1, {} };
        f.data[2] = { Signal::reduction, Unit::dB, -1, {} };
        for (int i = start; i < count; ++i)
        {
            const auto& peaks = w.frames[i].peaks;
            f.data[0].value[i - start] = peaks.inputDb;
            f.data[1].value[i - start] = peaks.outputDb;
            f.data[2].value[i - start] = peaks.gainReductionDb;
        }
    }
    std::atomic<Steinberg::uint32> refs { 1 };
    std::mutex connection;
    DB5035AudioProcessor* owner;
};
}

int32_t DB5035AudioProcessor::queryIAudioProcessor (const Steinberg::TUID iid, void** obj)
{
    if (! obj) return Steinberg::kInvalidArgument;
    *obj = nullptr;
    if (! iid || std::memcmp (iid, qingaudio::display::iidV1, 16) != 0) return Steinberg::kNoInterface;
    auto* reader = displayReader.load();
    if (! reader)
    {
        auto* created = new (std::nothrow) db5035::DisplayReader (*this);
        if (! created) return Steinberg::kOutOfMemory;
        if (displayReader.compare_exchange_strong (reader, created)) reader = created;
        else created->release();
    }
    return reader->queryInterface (iid, obj);
}

void DB5035AudioProcessor::detachDisplay() noexcept
{
    if (auto* reader = displayReader.exchange (nullptr))
    {
        reader->detach();
        reader->release();
    }
}
