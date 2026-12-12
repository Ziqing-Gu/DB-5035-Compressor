#include "MultiKey.h"
#include "QQChainScopeMultiSidechainApiV1.h"
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#elif JUCE_MAC
 #include <dlfcn.h>
 #include <mach-o/dyld.h>
#endif

namespace db5035
{
juce::String KeyRoute::displayName() const
{
    const auto prefix = role == 1 ? "A Send" : role == 2 ? "B Return" : "C Mixboard";
    return juce::String (prefix) + "  /  " + (label.isEmpty() ? id.substring (0, 8) : label);
}

int KeyMix::activeCount() const noexcept
{
    return (int) std::count_if (sources.begin(), sources.end(), [] (const auto& row) { return row.enabled; });
}

void KeyMix::dawOnly() noexcept
{
    includeHost = true;
    for (auto& route : sources) route.enabled = false;
}

bool KeyMix::update (const KeyRoute& item, bool enabled, float db)
{
    if (item.id.isEmpty() || ! std::isfinite (db)) return false;
    auto it = std::find_if (sources.begin(), sources.end(), [&] (const auto& r) { return r.id == item.id; });
    if (it == sources.end())
    {
        if (sources.size() == limit)
        {
            // At capacity only evict a dormant, disconnected sender, never a live route.
            const auto online = MultiKey::discover();
            it = std::find_if (sources.begin(), sources.end(), [&] (const auto& r)
            {
                return ! r.enabled && std::none_of (online.begin(), online.end(),
                                                    [&] (const auto& s) { return s.id == r.id; });
            });
            if (it == sources.end()) return false;
        }
        else
            it = sources.insert (sources.end(), item);
    }
    *it = item;
    it->db = juce::jlimit (KeyRoute::silence, 24.f, db);
    it->enabled = enabled;
    return true;
}

juce::String KeyMix::encode() const
{
    if (sources.empty()) return {};
    juce::XmlElement state ("Keys");
    state.setAttribute ("host", (int) includeHost);
    for (const auto& item : sources)
    {
        auto* child = state.createNewChildElement ("Key");
        child->setAttribute ("id", item.id);
        child->setAttribute ("name", item.label);
        child->setAttribute ("role", item.role);
        child->setAttribute ("db", (double) item.db);
        child->setAttribute ("enabled", (int) item.enabled);
    }
    return state.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
}

KeyMix KeyMix::decode (const juce::String& data)
{
    KeyMix result;
    if (data.isEmpty()) return result;
    if (auto xml = juce::parseXML (data); xml && xml->hasTagName ("Keys"))
    {
        result.includeHost = xml->getBoolAttribute ("host");
        for (auto* k : xml->getChildWithTagNameIterator ("Key"))
        {
            auto id = k->getStringAttribute ("id");
            int role = k->getIntAttribute ("role");
            if (id.isEmpty() || id.getNumBytesAsUTF8() >= 128 || role < 1 || role > 3
                || std::any_of (result.sources.begin(), result.sources.end(), [&] (const auto& s) { return s.id == id; }))
                continue;
            const auto db = (float) k->getDoubleAttribute ("db");
            result.sources.push_back ({ id, k->getStringAttribute ("name").substring (0, 255), role,
                                        std::isfinite (db) ? juce::jlimit (KeyRoute::silence, 24.f, db) : 0.f,
                                        false, k->getBoolAttribute ("enabled", true) }); // 1.2.3 stored selected keys only.
            if (result.sources.size() >= limit) break;
        }
    }
    return result;
}

namespace
{
struct Sender
{
    const QQCSMultiSidechainApiV1* api = nullptr;
    QQCSSetMultiSidechainReceiverV1 identify = nullptr;
   #if JUCE_WINDOWS
    HMODULE handle = nullptr;
    ~Sender() { if (handle) FreeLibrary (handle); }
   #elif JUCE_MAC
    void* handle = nullptr;
    ~Sender() { if (handle) dlclose (handle); }
   #endif

    // Never load a plug-in from disk. Retain an already loaded provider until
    // every audio reader has left and the last subscription is released.
    bool attach (int role)
    {
        const char* names[] { "QQ-A-Send-ChainScope", "QQ-B-Return-ChainScope", "QQ-C-Mixboard-ChainScope" };
        auto name = names[role - 1];
        QQCSGetMultiSidechainApiV1 get = nullptr;
       #if JUCE_WINDOWS
        if (! GetModuleHandleExW (0, (juce::String (name) + ".vst3").toWideCharPointer(), &handle)) return false;
        get = reinterpret_cast<QQCSGetMultiSidechainApiV1> (GetProcAddress (handle, "QQChainScope_GetMultiSidechainApiV1"));
        identify = reinterpret_cast<QQCSSetMultiSidechainReceiverV1> (GetProcAddress (handle, "QQChainScope_SetMultiSidechainReceiverV1"));
       #elif JUCE_MAC
        for (uint32_t j = 0; ! handle && j < _dyld_image_count(); ++j)
        {
            const auto* path = _dyld_get_image_name (j);
            auto* slash = path ? std::strrchr (path, '/') : nullptr;
            if (slash && std::strcmp (slash + 1, name) == 0)
                handle = dlopen (path, RTLD_LAZY | RTLD_NOLOAD);
        }
        if (! handle) return false;
        get = reinterpret_cast<QQCSGetMultiSidechainApiV1> (dlsym (handle, "QQChainScope_GetMultiSidechainApiV1"));
        identify = reinterpret_cast<QQCSSetMultiSidechainReceiverV1> (dlsym (handle, "QQChainScope_SetMultiSidechainReceiverV1"));
       #else
        juce::ignoreUnused (name);
       #endif
        api = get ? get() : nullptr;
        return api && api->version == 1 && api->size >= offsetof (QQCSMultiSidechainApiV1, resetReadSession)
               && api->list && api->subscribe && api->unsubscribe && api->read;
    }
};

struct Subscription
{
    std::shared_ptr<Sender> sender;
    void* token;
    float lastGain = -1.f;
    ~Subscription() { sender->api->unsubscribe (token); }

    bool read (int64_t start, int frames, int rate, bool restart, juce::AudioBuffer<float>& buffer) noexcept
    {
        const auto* api = sender->api;
        if (restart && api->size >= sizeof (*api) && api->resetReadSession)
            api->resetReadSession (token);
        for (int i = 0; i < frames; i += 8192)
            if (api->read (token, start + i, (uint32_t) juce::jmin (8192, frames - i), (uint32_t) rate,
                           buffer.getWritePointer (0, i), buffer.getWritePointer (1, i)) != 1)
                return false;
        return true;
    }
};

struct Feed
{
    juce::String id;
    int role;
    float gain;
    std::shared_ptr<Subscription> tap;
};

struct Graph
{
    bool host = false;
    std::vector<Feed> feeds;
};

class ChangeMix final : public juce::UndoableAction
{
public:
    ChangeMix (MultiKey& key, KeyMix newMix) : owner (key), before (key.mix()), after (std::move (newMix)) {}
    bool perform() override { owner.setMix (after); return true; }
    bool undo() override { owner.setMix (before); return true; }
private:
    MultiKey& owner;
    KeyMix before, after;
};
}

std::vector<KeyRoute> MultiKey::discover()
{
    std::vector<KeyRoute> result;
    std::vector<QQCSMultiSourceV1> items (256);
    for (int role = 1; role <= 3; ++role)
    {
        Sender module;
        if (! module.attach (role)) continue;
        const auto n = module.api->list (items.data(), (uint32_t) items.size());
        for (size_t i = 0; i < items.size() && i < n; ++i)
        {
            const auto& source = items[i];
            if (source.role != (uint32_t) role || ! source.id[0] || ! std::memchr (source.id, 0, sizeof source.id)
                || ! std::memchr (source.label, 0, sizeof source.label)) continue;
            result.push_back ({ juce::String::fromUTF8 (source.id), juce::String::fromUTF8 (source.label),
                                role, 0.f, true });
        }
    }
    return result;
}

struct MultiKey::Registry
{
    juce::CriticalSection lock;
    KeyMix config;
    const juce::String instance = juce::Uuid().toString();
    std::unique_ptr<Graph> owned;
    std::vector<std::unique_ptr<Graph>> retired;
    std::atomic<Graph*> current { nullptr };
    std::atomic<int> readers { 0 };

    void refresh (bool changed, int wanted)
    {
        if (changed || ! owned || owned->feeds.size() < (size_t) config.activeCount())
        {
            auto next = std::make_unique<Graph>();
            next->host = config.includeHost;
            std::array<std::shared_ptr<Sender>, 3> modules;
            for (const auto& route : config.sources)
            {
                if (! route.enabled) continue;
                std::shared_ptr<Subscription> tap;
                if (owned)
                    for (const auto& feed : owned->feeds)
                        if (feed.id == route.id && feed.role == route.role) tap = feed.tap;
                if (! tap && route.role >= 1 && route.role <= 3)
                {
                    auto& module = modules[(size_t) route.role - 1];
                    if (! module)
                    {
                        module = std::make_shared<Sender>();
                        if (! module->attach (route.role)) { module.reset(); continue; }
                    }
                    auto* token = module->api->subscribe (route.id.toRawUTF8());
                    if (! token) continue;
                    tap = std::make_shared<Subscription>();
                    tap->sender = module;
                    tap->token = token;
                }
                if (tap) next->feeds.push_back ({ route.id, route.role,
                    juce::Decibels::decibelsToGain (route.db, KeyRoute::silence), tap });
            }
            if (owned) retired.push_back (std::move (owned));
            owned = std::move (next);
            current.store (owned.get());
        }
        // Sequential consistency pairs this test with the reader increment
        // before loading current. No last-owner releases on the audio thread.
        if (readers.load() == 0) retired.clear();
        for (const auto& feed : owned->feeds)
            if (auto identify = feed.tap->sender->identify)
            {
                const auto samples = wanted > 0 && feed.gain > 0.f ? (uint32_t) wanted : 0u;
                const auto mode = wanted < 0 ? 3u : (samples ? 1u : 0u);
                if (! identify (feed.tap->token, "qq.db5035", instance.toRawUTF8(), mode, samples) && samples)
                    identify (feed.tap->token, "qq.db5035", instance.toRawUTF8(), 0, 0);
            }
    }
};

MultiKey::MultiKey() : registry (std::make_unique<Registry>()) {}
MultiKey::~MultiKey() { stopTimer(); }

KeyMix MultiKey::mix() const
{
    const juce::ScopedLock guard (registry->lock);
    return registry->config;
}

void MultiKey::setMix (const KeyMix& mixToUse, juce::UndoManager* history)
{
    if (history)
    {
        history->perform (new ChangeMix (*this, mixToUse));
        return;
    }
    const juce::ScopedLock guard (registry->lock);
    registry->config = mixToUse;
    registry->refresh (true, request.load());
    selected.store (mixToUse.activeCount());
    if (! isTimerRunning() && (count() || ! registry->retired.empty())) startTimer (200);
}

void MultiKey::timerCallback()
{
    const juce::ScopedLock guard (registry->lock);
    registry->refresh (false, request.load());
    if (! count() && registry->retired.empty()) stopTimer();
}

void MultiKey::plan (int latency, bool offline) noexcept
{
    request.store (latency > 0 && latency <= 32768 ? (offline ? -1 : latency) : 0);
}

void MultiKey::prepare (int size)
{
    delay.setSize (4, size);
    key.setSize (2, size);
    scratch.setSize (2, size);
    reset();
}

void MultiKey::reset() noexcept
{
    active = false;
    expected = INT64_MIN;
    hasAudio.store (false);
    plan (0, false);
}

const juce::AudioBuffer<float>* MultiKey::process (juce::AudioBuffer<float>& main, const juce::AudioBuffer<float>* host,
                                                   bool enabled, int64_t position, int rate) noexcept
{
    if (! enabled)
    {
        if (active) reset();
        return host;
    }

    const int frames = main.getNumSamples();
    const int span = delay.getNumSamples();
    const bool valid = position > INT64_MIN + span && position <= INT64_MAX - frames;
    const bool restart = ! active || (valid ? position != expected : expected != INT64_MIN);
    if (restart) { delay.clear(); cursor = 0; }
    active = true;
    expected = valid ? position + frames : INT64_MIN;

    registry->readers.fetch_add (1);
    auto* graph = registry->current.load();
    const bool include = graph && graph->host && host && host->getNumChannels() > 0;
    key.setSize (2, frames, false, false, true);
    for (int i = 0; i < frames; ++i)
    {
        for (int c = 0; c < main.getNumChannels(); ++c)
            std::swap (main.getWritePointer (c)[i], delay.getWritePointer (c)[cursor]);
        for (int c = 0; c < 2; ++c)
        {
            key.setSample (c, i, include ? delay.getSample (2 + c, cursor) : 0.f);
            delay.setSample (2 + c, cursor, host && host->getNumChannels()
                             ? host->getSample (juce::jmin (c, host->getNumChannels() - 1), i) : 0.f);
        }
        if (++cursor == span) cursor = 0;
    }

    bool received = false;
    if (valid && graph && frames > 0)
        for (const auto& feed : graph->feeds)
        {
            auto& tap = *feed.tap;
            if (! tap.read (position - span, frames, rate, restart, scratch)) continue;
            received = true;
            if (restart || tap.lastGain < 0.f) tap.lastGain = feed.gain;
            const auto ramp = juce::jmin (frames, juce::jmax (1, rate / 200));
            for (int c = 0; c < 2; ++c)
            {
                key.addFromWithRamp (c, 0, scratch.getReadPointer (c), ramp, tap.lastGain, feed.gain);
                if (frames > ramp) key.addFrom (c, ramp, scratch, c, ramp, frames - ramp, feed.gain);
            }
            tap.lastGain = feed.gain;
        }
    registry->readers.fetch_sub (1);
    hasAudio.store (received);
    if (main.getNumChannels() == 1)
    {
        key.addFrom (0, 0, key, 1, 0, frames);
        key.applyGain (0, 0, frames, 0.5f);
    }
    return &key;
}
}
