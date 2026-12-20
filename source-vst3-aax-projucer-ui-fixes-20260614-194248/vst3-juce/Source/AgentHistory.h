#pragma once
#include "DiodeBridgeCompressor.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

namespace db5035
{
// One producer (processBlock), one owner (the authorised endpoint thread).
// A frame is a block aggregate, not a sample or the editor's ballistics.
class AgentHistory final
{
public:
    static constexpr int capacity = 8192;
    enum class End { live, duration, capacityLimit, frozen, offline, reset, timeout };
    enum Flag { bypass = 1, compIn = 2, external = 4, multi = 8, listen = 16,
                dawBus = 32, multiReceived = 64, playing = 128, transportKnown = 256 };

    struct Frame
    {
        int64_t start, project;
        double rate;
        int samples, channels, latency, flags;
        DiodeBridgeCompressorMeters peaks;
    };

    // Owner only. Published entries never change or wrap. Page reads use a
    // single acquired size; retaining a page cannot stall the producer.
    struct Window
    {
        Window (int ms, unsigned epochIn, double expiryIn)
            : limitSeconds (ms * .001), epoch (epochIn), expiresAt (expiryIn),
              generation (nextGeneration.fetch_add (1, std::memory_order_relaxed)), frames (new Frame[capacity]) {}
        const double limitSeconds;
        const unsigned epoch;
        const double expiresAt;
        const uint64_t generation;
        std::unique_ptr<Frame[]> frames;
        std::atomic<int> count { 0 };
        std::atomic<End> end { End::live };
        int64_t next = 0;
        double seconds = 0;
    };

    bool begin (int ms, double expiresAt = 0)
    {
        if (window || ms < 1 || ms > 10000) return false;
        auto nextWindow = std::make_unique<Window> (ms, epoch.load(), expiresAt);
        const std::lock_guard<std::mutex> lock (lifetime);
        expired = false;
        window = std::move (nextWindow);
        pending.store (window.get());
        return true;
    }
    const Window* snapshot() const noexcept { return window.get(); }

    void freeze (End reason = End::frozen)
    {
        pending.store (nullptr);
        // Wait only on the non-RT owner. With sequential consistency, a callback
        // not yet visible here must see nullptr on its second pointer load.
        while (writing.load()) std::this_thread::yield();
        if (window && window->end.load() == End::live)
            window->end.store (reason);
    }
    void release (bool timedOut = false)
    {
        freeze();
        std::unique_ptr<Window> retired;
        {
            const std::lock_guard<std::mutex> lock (lifetime);
            expired = timedOut;
            retired = std::move (window);
        }
    }
    void resetStream() noexcept
    {
        epoch.fetch_add (1, std::memory_order_relaxed);
    }
    bool armed() const noexcept { return pending.load (std::memory_order_relaxed) != nullptr; }
    bool invalidated() const noexcept { return window && window->epoch != epoch.load(); }

    // Only call from the audio thread, and only when armed(). No calls to the
    // editor, clock, playhead, allocator, locks, or the communication layer.
    void publish (Frame frame, bool offline) noexcept
    {
        writing.store (true);
        if (auto* w = pending.load())
        {
            auto end = End::live;
            if (w->epoch != epoch.load (std::memory_order_relaxed))
                end = End::reset;
            else if (offline)
                end = End::offline;
            else if (frame.samples > 0 && frame.rate > 0 && frame.channels > 0)
            {
                const auto index = w->count.load (std::memory_order_relaxed);
                frame.start = w->next;
                w->frames[index] = frame;
                w->next += frame.samples;
                w->seconds += frame.samples / frame.rate;
                w->count.store (index + 1, std::memory_order_release);
                if (w->seconds + 1.0e-12 >= w->limitSeconds) end = End::duration;
                else if (index + 1 == capacity) end = End::capacityLimit;
            }
            if (end != End::live)
            {
                w->end.store (end, std::memory_order_release);
                pending.store (nullptr);
            }
        }
        writing.store (false);
    }

private:
    // Control thread owns the window. Only the optional display reader
    // shares this lifetime guard. publish() and armed() never touch it.
    friend class DisplayReader;
    inline static std::atomic<uint64_t> nextGeneration { 1 };
    mutable std::mutex lifetime;
    bool expired = false;
    static_assert (std::atomic<Window*>::is_always_lock_free && std::atomic<bool>::is_always_lock_free
                   && std::atomic<int>::is_always_lock_free && std::atomic<End>::is_always_lock_free);
    std::atomic<Window*> pending { nullptr };
    std::atomic<bool> writing { false };
    std::atomic<unsigned> epoch { 0 };
    std::unique_ptr<Window> window;
};
}
