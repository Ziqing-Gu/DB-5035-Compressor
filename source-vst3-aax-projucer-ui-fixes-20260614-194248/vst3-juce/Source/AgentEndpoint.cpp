#include "AgentEndpoint.h"
#include "PluginProcessor.h"
#if ! JUCE_WINDOWS
 #include <sys/stat.h>
 #include <unistd.h>
#endif

namespace db5035
{
namespace
{
using namespace juce;

var object() { return var (new DynamicObject()); }
void put (var& obj, const Identifier& key, const var& value)
{
    obj.getDynamicObject()->setProperty (key, value);
}
var status (const String& value)
{
    auto result = object();
    put (result, "status", value);
    return result;
}
int number (const String& s)
{
    return s.isNotEmpty() && s.length() <= 5 && s.containsOnly ("0123456789") ? s.getIntValue() : -1;
}
const char* endName (AgentHistory::End why)
{
    using End = AgentHistory::End;
    switch (why)
    {
        case End::live: return "collecting";
        case End::duration: return "duration";
        case End::capacityLimit: return "block_limit";
        case End::frozen: return "requested";
        case End::offline: return "offline";
        case End::reset: return "stream_changed";
        case End::timeout: return "timeout";
    }
    return "unknown";
}
}

AgentEndpoint::AgentEndpoint (DB5035AudioProcessor& p, AgentHistory& h)
    : Thread ("DB5035 meter reader"), processor (p), history (h) {}

bool AgentEndpoint::open()
{
    if (! socket.bindToPort (0, "127.0.0.1") || socket.getBoundPort() <= 0) return false;
    auto dir = File::getSpecialLocation (File::userApplicationDataDirectory)
                   .getChildFile ("Qing Audio/DB5035/Agent");
    const auto overrideDir = SystemStats::getEnvironmentVariable ("DB5035_AGENT_DIR", {});
    if (overrideDir.isNotEmpty() && File::isAbsolutePath (overrideDir)) dir = File (overrideDir).getChildFile ("DB5035-Agent");
    if (dir.createDirectory().failed() || dir.isSymbolicLink()) return false;
   #if ! JUCE_WINDOWS
    struct stat info {};
    if (::lstat (dir.getFullPathName().toRawUTF8(), &info) || info.st_uid != ::geteuid()
        || ::chmod (dir.getFullPathName().toRawUTF8(), 0700)) return false;
   #endif
    descriptor = dir.getChildFile (id + ".json");
    auto config = object();
    put (config, "instance", id);
    put (config, "port", socket.getBoundPort());
    put (config, "token", token);
    return descriptor.replaceWithText (JSON::toString (config, true)) && startThread (Priority::low);
}

AgentEndpoint::~AgentEndpoint()
{
    signalThreadShouldExit();
    // Wake select() before closing the socket. Closing it on another thread
    // can otherwise block the editor until the polling timeout on some hosts.
    if (isThreadRunning())
    {
        DatagramSocket wake;
        wake.write ("127.0.0.1", socket.getBoundPort(), "!", 1);
    }
    waitForThreadToExit (-1);
    history.release();
    if (descriptor != File()) descriptor.deleteFile();
}

void AgentEndpoint::expire()
{
    if (const auto* w = history.snapshot())
    {
        const auto now = Time::getMillisecondCounterHiRes();
        if (now >= expiry)
        {
            history.release (true);
            initial = var();
        }
        else if (w->end.load() == AgentHistory::End::live)
        {
            if (history.invalidated()) history.freeze (AgentHistory::End::reset);
            else if (now >= deadline) history.freeze (AgentHistory::End::timeout);
        }
    }
}

void AgentEndpoint::run()
{
    // Exactly one authenticated, bounded ASCII request per local datagram.
    // No JSON parser or external path/host supplied by the caller.
    while (! threadShouldExit())
    {
        // No periodic wakeups. A live request has one deadline, then one
        // expiry. With no outstanding history, wait for a datagram or shutdown.
        int waitMs = -1;
        if (const auto* window = history.snapshot())
        {
            const double next = window->end.load() == AgentHistory::End::live ? deadline : expiry;
            waitMs = jmax (0, (int) std::ceil (next - Time::getMillisecondCounterHiRes()));
        }
        const auto ready = socket.waitUntilReady (true, waitMs);
        if (ready < 0 || threadShouldExit()) break;
        expire();
        if (! ready) continue;
        char buf[192] {};
        String peer;
        int port = 0;
        const int size = socket.read (buf, (int) sizeof (buf), false, peer, port);
        if (size <= 0 || size >= (int) sizeof (buf) || peer != "127.0.0.1"
            || ! std::all_of (buf, buf + size, [] (char c) { return c >= ' ' && c <= '~'; }))
            continue;
        auto words = StringArray::fromTokens (String::fromUTF8 (buf, size), " ", "");
        if (words.size() < 2 || words[0] != token || ! processor.isAgentEnabled()) continue;
        words.remove (0);
        auto reply = request (words);
        put (reply, "source", "DB-5035");
        put (reply, "version", JucePlugin_VersionString);
        put (reply, "interface_version", 1);
        put (reply, "instance", id);
        const auto json = JSON::toString (reply, true);
        const auto bytes = (int) json.getNumBytesAsUTF8();
        if (! threadShouldExit() && processor.isAgentEnabled() && bytes <= 8192 && socket.waitUntilReady (false, 20) == 1)
            socket.write (peer, port, json.toRawUTF8(), bytes);
    }
}

juce::var AgentEndpoint::settings() const
{
    auto result = object();
    for (auto* param : processor.getParameters())
        if (auto* withId = dynamic_cast<RangedAudioParameter*> (param))
        {
            const auto value = param->getValue();
            auto item = object();
            put (item, "normalized", value);
            put (item, "value", withId->convertFrom0to1 (value));
            put (item, "text", param->getText (value, 80));
            put (result, withId->paramID, item);
        }
    auto& keys = processor.sidechainKeys();
    const auto mix = keys.mix(); // control thread only
    auto routing = object();
    put (routing, "mode", (double) result["externalSidechain"]["value"] >= 0.5 ? "EX" : "INNER");
    put (routing, "listen", processor.isSidechainListening());
    put (routing, "mix_daw", mix.includeHost);
    put (routing, "selected", mix.activeCount());
    int byRole[3] {};
    for (const auto& route : mix.sources)
        if (route.enabled && route.role >= 1 && route.role <= 3)
            ++byRole[route.role - 1];
    put (routing, "selected_a", byRole[0]);
    put (routing, "selected_b", byRole[1]);
    put (routing, "selected_c", byRole[2]);
    put (routing, "multi_received_last_block", keys.receiving());
    put (result, "sidechain", routing);
    const auto target = processor.getMatchGainDb();
    const bool valid = processor.hasMatchData() && std::isfinite (target);
    auto match = status (valid ? "valid"
                         : ! processor.isLoudnessMeasurementEnabled() ? "disabled"
                         : processor.isMatchMeasuring() ? "measuring" : "unavailable");
    if (valid)
        put (match, "target_gain_db", target);
    put (result, "match", match);
    return result;
}

juce::var AgentEndpoint::request (const juce::StringArray& args)
{
    const auto op = args[0];
    if (op == "inspect" && args.size() == 1)
    {
        auto reply = status ("ok");
        const auto current = settings();
        put (reply, "current", current);
        // Query thread only. The full guide is a static bundle resource, even
        // when this endpoint is disabled or the plug-in has not been loaded.
        auto guide = object();
        put (guide, "offline", "Contents/Resources/agent-guide.json");
        put (guide, "parameters", "current.<id>: value = actual, text = display, normalized = host 0..1");
        put (guide, "settings_require_playback", false);
        put (guide, "compare_audio_requires_new_capture", true);
        put (guide, "replay_same_range", true);
        put (guide, "after_edit", "Inspect settings now. Save prior history and release your own window. "
             "Start a new capture, wait for armed, replay the same bars with identical inputs and pre-roll "
             "via the authorised host or ask the user. Freeze and read history with the NEW capture ID.");
        put (guide, "match", "valid is not proof of a new measurement. Verify the new pass separately; do not enable LUFS.");
        put (reply, "guide", guide);
        if (const auto* window = history.snapshot())
        {
            put (reply, "capture", capture);
            auto review = object();
            put (review, "kind", window->end.load() == AgentHistory::End::live ? "realtime" : "frozen");
            put (review, "valid_blocks", window->count.load());
            // Endpoint comparison only: automation can move and return, and
            // playback position and the source signal are host-controlled.
            Array<var> changed;
            for (auto* param : processor.getParameters())
                if (auto* ranged = dynamic_cast<RangedAudioParameter*> (param))
                {
                    const Identifier key (ranged->paramID);
                    if (initial[key]["normalized"] != current[key]["normalized"])
                        changed.add (ranged->paramID);
                }
            put (review, "changed_parameters", var (changed));
            put (review, "next_step", changed.isEmpty()
                ? "No parameter difference since arming. Verify the actual passage and automation in the host."
                : "Parameters differ from capture start. Do not report this as a new pass. Recapture the same passage.");
            put (reply, "capture_review", review);
        }
        return reply;
    }
    if (op == "capture" && args.size() == 2)
    {
        const auto duration = number (args[1]);
        if (duration <= 0 || duration > 10000) return status ("invalid_duration");
        if (history.snapshot())
        {
            auto busy = status ("busy");
            put (busy, "next_step", "Inspect the active capture. Only release your own window; otherwise wait.");
            return busy;
        }
        initial = settings();
        capture = Uuid().toString();
        const auto now = Time::getMillisecondCounterHiRes();
        deadline = now + 5000.0 + duration;
        expiry = now + 90000.0;
        if (! history.begin (duration, expiry)) return status ("unavailable");
        auto response = status ("armed");
        put (response, "capture", capture);
        put (response, "generation", (int64) history.snapshot()->generation);
        put (response, "ttl_seconds", 90);
        put (response, "block_limit", AgentHistory::capacity);
        put (response, "next_step", "Replay the same passage now via the authorised host or ask the user. Verify the range before comparing.");
        return response;
    }

    if (args.size() < 2 || capture.isEmpty() || args[1] != capture) return status ("unknown_capture");
    const auto* w = history.snapshot();
    if (! w) return status ("expired");
    if (op == "release" && args.size() == 2)
    {
        history.release();
        initial = var();
        capture.clear();
        return status ("released");
    }
    if (op == "freeze" && args.size() == 2) history.freeze();
    else if (op != "read" || args.size() != 3) return status ("invalid_request");
    const auto offset = op == "read" ? number (args[2]) : 0;
    const auto end = w->end.load (std::memory_order_acquire);
    const auto count = w->count.load (std::memory_order_acquire);
    if (offset < 0 || offset > count) return status ("invalid_offset");
    auto reply = status (count ? "ok" : "no_data");
    if (! count)
        put (reply, "next_step", end == AgentHistory::End::live
            ? "No blocks yet, not silence. Check playback of the intended passage and read again."
            : "Empty frozen window, not silence. Release your own window and capture again before replay.");
    else if (offset == 0)
        put (reply, "next_step", "Recorded blocks only. Verify playback and position in the host. After edits, recapture the same passage; history is not recalculated.");
    put (reply, "capture", capture);
    put (reply, "kind", end == AgentHistory::End::live ? "realtime" : "frozen");
    put (reply, "generation", (int64) w->generation);
    put (reply, "revision", (int64) count * 2 + (end == AgentHistory::End::live ? 0 : 1));
    put (reply, "reason", endName (end));
    put (reply, "valid_blocks", count);
    put (reply, "offset", offset);
    put (reply, "clock", "capture_samples");
    put (reply, "resolution", "cross_channel_peak_per_host_block");
    put (reply, "output_tap", "processor_meter_before_sc_listen");
    if (offset == 0) put (reply, "settings_at_request", initial);
    put (reply, "columns", "start_sample,frames,rate_hz,channels,latency_samples,project_sample,input_dbfs,output_dbfs,gr_db,flags");
    put (reply, "flags", "1=bypass,2=comp_in,4=ex,8=multi,16=listen,32=daw_bus,64=multi_received,128=playing,256=transport_known");
    Array<var> rows;
    for (int i = offset; i < jmin (offset + 32, count); ++i)
    {
        const auto& f = w->frames[i];
        rows.add (var (Array<var> { var ((int64) f.start), f.samples, f.rate, f.channels, f.latency,
                                    f.project == INT64_MIN ? var() : var ((int64) f.project),
                                    f.peaks.inputDb, f.peaks.outputDb, f.peaks.gainReductionDb, f.flags }));
    }
    put (reply, "rows", rows);
    return reply;
}
}
