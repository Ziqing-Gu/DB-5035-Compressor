#pragma once
#include <cstdint>
#include <type_traits>

// Local, pull-only VST3 extension. No pointers, UI objects, host callbacks or
// allocator ownership cross the ABI. Both sides use the same layout.
namespace qingaudio::display {
enum class State : uint32_t { unavailable, measured, frozen, recalculated, offline, busy, expired };
enum class Unit : uint32_t { none, dB, dBFS, dBTP, LUFS, linear, degrees, ratio };
enum class Signal : uint32_t { none, input, output, reduction, boost, detector, threshold, before, after, truePeak };
struct Curve {
    Signal signal;
    Unit unit;
    int32_t channel;   // -1 linked, 0 left, 1 right, 2 mid, 3 side
    float value[128];  // oldest first; no invented padding
};
struct Frame {
    uint32_t size;
    State state;
    uint32_t curves, count;
    uint64_t generation, revision, firstSample;
    uint32_t sampleStep, sampleRate;
    Curve data[6];
};
static_assert(sizeof(Frame)==3192 && std::is_trivially_copyable_v<Frame>);
}
