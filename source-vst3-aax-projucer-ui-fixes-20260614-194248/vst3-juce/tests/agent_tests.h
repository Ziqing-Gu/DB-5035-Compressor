#pragma once
// Uses the processor test helpers; only the explicit --agent-host fixture
// starts a local endpoint, and only in an isolated discovery directory.
namespace
{
int agentHost()
{
    check (juce::File::isAbsolutePath (juce::SystemStats::getEnvironmentVariable ("DB5035_AGENT_DIR", {})),
           "agent test requires an isolated directory");
    PlayHead head;
    DB5035AudioProcessor p;
    p.setPlayHead (&head);
    set (p, "threshold", -25);
    set (p, "loudnessMeasurement", 0);
    p.prepareToPlay (48000, 256);
    juce::MemoryBlock before, after;
    p.getStateInformation (before);
    const auto toggle = [&]
    {
        std::unique_ptr<juce::AudioProcessorEditor> ui (p.createEditor());
        auto* button = findButton (*ui, "agentReadout");
        check (button && button->onClick, "missing agent control");
        const auto start = juce::Time::getMillisecondCounterHiRes();
        button->onClick();
        std::cerr << (p.isAgentEnabled() ? "authorise" : "revoke") << " switch ms "
                  << (juce::Time::getMillisecondCounterHiRes() - start) << std::endl;
        // This pipe-driven fixture does not run a native message loop.
        for (int i = 0; p.isAgentTransitionPending() && i < 5000; ++i)
        {
            juce::Thread::sleep (2);
            DB5035ProcessorTestAccess::flushAgent (p);
        }
        check (! p.isAgentTransitionPending(), "access change timed out");
        check (p.isAgentEnabled() == p.agentInstance().isNotEmpty(), "endpoint and host disagree");
    };
    toggle();
    check (p.isAgentEnabled(), "endpoint unavailable");
    p.getStateInformation (after);
    check (before == after, "permission leaked into state");
    std::cout << "ready " << p.agentInstance().toStdString() << std::endl;
    std::string command;
    while (std::cin >> command && command != "quit")
    {
        if (command == "revoke") toggle();
        if (command == "stress")
        {
            DB5035AudioProcessor ref;
            PlayHead other;
            ref.setPlayHead (&other);
            set (ref, "threshold", -25);
            set (ref, "loudnessMeasurement", 0);
            ref.prepareToPlay (48000, 256);
            juce::MidiBuffer midi;
            juce::AudioBuffer<float> x (2, 256), y (2, 256);
            for (int i = 0; i < 500; ++i)
            {
                fill (x, head.sample, 48000);
                y.makeCopyOf (x, true);
                ref.processBlock (x, midi);
                p.processBlock (y, midi);
                for (int c = 0; c < 2; ++c)
                    check (! std::memcmp (x.getReadPointer (c), y.getReadPointer (c), 256 * sizeof (float)),
                           "reader changed audio");
                if (i % 4 == 0)
                {
                    const auto r = ref.consumeMeterPeaks(), m = p.consumeMeterPeaks();
                    check (r.inputDb == m.inputDb && r.outputDb == m.outputDb
                           && r.gainReductionDb == m.gainReductionDb, "reader consumed a GUI peak");
                }
                head.sample += 256;
                other.sample += 256;
                juce::Thread::sleep (2);
            }
            check (! head.reads && ! p.hasMatchData(), "reader activated loudness");
        }
        if (command == "reset") p.prepareToPlay (48000, 256);
        if (command == "edit") set (p, "threshold", -12);
        if (command == "external") set (p, "externalSidechain", 1);
        if (command == "lufs") set (p, "loudnessMeasurement", 1);
        if (command == "offline") p.setNonRealtime (true);
        int n = command == "feed" ? 60 : command == "lufs" ? 100 : command == "offline" ? 1 : 0;
        for (int i = 0; i < n; ++i) block (p, head, 256);
        if (command == "offline") p.setNonRealtime (false);
        std::cout << "done" << std::endl;
    }
    return 0;
}

void agentTests()
{
    using H = db5035::AgentHistory;
    const auto same = [] (auto a, auto b)
    {
        return a.inputDb == b.inputDb && a.outputDb == b.outputDb && a.gainReductionDb == b.gainReductionDb;
    };
    for (int os = 0; os < 4; ++os)
    {
        PlayHead h1, h2;
        DB5035AudioProcessor a, b;
        a.setPlayHead (&h1);
        b.setPlayHead (&h2);
        for (auto* p : { &a, &b })
        {
            set (*p, "threshold", -25);
            set (*p, "oversampling", (float) os);
            set (*p, "loudnessMeasurement", 0);
            p->prepareToPlay (48000, 512);
        }
        auto& history = DB5035ProcessorTestAccess::history (b);
        check (! b.isAgentEnabled() && ! history.armed() && ! history.snapshot(), "not idle by default");
        set (b, "agentRead", 1);
        check (b.isAgentEnabled() && ! history.armed() && ! history.snapshot(), "automation alone started history");
        check (history.begin (10000) && ! history.begin (1), "capture not exclusive");
        const auto off = DB5035ProcessorTestAccess::measurementSnapshot (b);
        float peak = 0, last = 0;
        juce::MidiBuffer midi;
        for (int i = 0; i < 200; ++i)
        {
            const int size = i % 3 == 0 ? 127 : 512;
            juce::AudioBuffer<float> x (2, size);
            if (i < 20) fill (x, h1.sample, 48000);
            else x.clear();
            juce::AudioBuffer<float> y;
            y.makeCopyOf (x);
            if (i == 180)
            {
                a.processBlockBypassed (x, midi);
                b.processBlockBypassed (y, midi);
            }
            else
            {
                a.processBlock (x, midi);
                b.processBlock (y, midi);
            }
            if (i < 190)
            {
                auto* w = history.snapshot();
                check (w->count.load() == i + 1, "missing frame");
                const auto& f = w->frames[i];
                check (f.start == h1.sample && f.project == INT64_MIN && f.samples == size
                       && f.channels == 2 && f.rate == 48000 && f.latency == a.getLatencySamples()
                       && ((f.flags & H::bypass) != 0) == (i == 180), "incorrect frame metadata");
                check (same (f.peaks, a.getMeters()), "not the same meter tap");
                if (i < 20) peak = juce::jmax (peak, f.peaks.gainReductionDb);
                if (i == 170) last = f.peaks.gainReductionDb;
                if (i == 189) history.freeze();
            }
            check (same (a.getMeters(), b.getMeters()) && a.getLatencySamples() == b.getLatencySamples(),
                   "agent affected latest meters or latency");
            if (i % 7 == 6) check (same (a.consumeMeterPeaks(), b.consumeMeterPeaks()), "GUI peaks lost");
            for (int c = 0; c < 2; ++c)
                check (! std::memcmp (x.getReadPointer (c), y.getReadPointer (c), sizeof (float) * size),
                       "audio changed while capturing");
            h1.sample += size;
            h2.sample += size;
        }
        check (history.snapshot()->count == 190 && peak > 0 && last < peak, "missing GR attack/recovery");
        check (h1.reads == h2.reads && ! h2.reads
               && off == DB5035ProcessorTestAccess::measurementSnapshot (b), "agent started LUFS or polled clock");
        history.release();
        check (! history.snapshot() && ! history.armed(), "window not freed");
    }

    H h;
    check (! h.begin (10001) && ! h.begin (0) && h.begin (10000), "duration bounds");
    const H::Frame frame { 0, 0, 48000, 1, 2, 0, 0, {} };
    for (int i = 0; i <= H::capacity; ++i) h.publish (frame, false);
    check (! h.armed() && h.snapshot()->count == H::capacity && h.snapshot()->end == H::End::capacityLimit,
           "history overflow");
    h.release();
    std::atomic<bool> done { false };
    std::thread writer ([&] {
        while (! done.load())
            if (h.armed()) h.publish (frame, false);
    });
    bool consistent = true;
    for (int i = 0; i < 400; ++i)
    {
        h.begin (10000);
        const int n = h.snapshot()->count.load();
        if (n) consistent &= h.snapshot()->frames[n - 1].start == n - 1;
        h.freeze();
        const int frozen = h.snapshot()->count.load();
        if (frozen) consistent &= h.snapshot()->frames[frozen - 1].start == frozen - 1;
        h.release();
    }
    done.store (true);
    writer.join();
    check (consistent, "concurrent freeze corrupted a page");
}
}
