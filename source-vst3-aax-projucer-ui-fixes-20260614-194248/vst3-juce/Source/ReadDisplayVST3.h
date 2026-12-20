#pragma once
#include "DisplayProviderV1.h"
#include <juce_audio_processors_headless/format_types/VST3_SDK/pluginterfaces/base/funknown.h>
namespace qingaudio::display {
inline const Steinberg::TUID iidV1 = {
    0x51,0x41,0x44,0x53,0x12,0x43,0x44,0x71,0x3f,0x01,0x19,0x55,0x72,0x02,0x38,0x11
};
struct IReadDisplayV1 : Steinberg::FUnknown {
    // Must only copy a ready snapshot or return busy; never start DSP or open an editor.
    virtual Steinberg::tresult PLUGIN_API readDisplay(Frame* destination, Steinberg::uint32 bytes) = 0;
};
}
