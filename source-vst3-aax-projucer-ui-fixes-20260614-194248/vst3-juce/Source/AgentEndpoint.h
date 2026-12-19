#pragma once
#include "AgentHistory.h"

class DB5035AudioProcessor;
namespace db5035
{
// Created only by the per-instance Help switch. No audio, host control or
// parameter writes are exposed. The client can control only its own capture.
class AgentEndpoint final : private juce::Thread
{
public:
    AgentEndpoint (DB5035AudioProcessor&, AgentHistory&);
    ~AgentEndpoint() override;
    bool open();
    const juce::String id { juce::Uuid().toString() };

private:
    void run() override;
    juce::var request (const juce::StringArray&);
    juce::var settings() const;
    void expire();
    DB5035AudioProcessor& processor;
    AgentHistory& history;
    juce::DatagramSocket socket;
    const juce::String token { juce::Uuid().toString() + juce::Uuid().toString() };
    juce::File descriptor;
    juce::String capture;
    juce::var initial;
    double deadline = 0, expiry = 0;
};
}
