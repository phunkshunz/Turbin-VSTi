// TURBIN 2-tester: TurbinTest
//   SAMMA    VARVTAL 0 och ACKORD AV ändrar ingenting
//   VARVTAL  ljudet varvar upp, nivån hålls, trögheten fungerar
//   ACKORD   en tangent blir ett ackord, stötar i takt, inga hängande toner
//   SJÄLV    spelar utan tangenter när låten går, tyst när den står
//   VANDRA   ackordet flyttar sig vid taktgränsen
//   DUB      de nya ljuden låter, utan toppar
#include "PluginProcessor.h"
#include <cstdio>

using namespace tb;
static int failures = 0;
static void check (bool ok, const char* what)
{
    std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (! ok) ++failures;
}

struct Counts { int ons = 0, offs = 0; int notes[128] {}; };
static Counts count (const juce::MidiBuffer& b)
{
    Counts c;
    for (const auto m : b)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) { ++c.ons; ++c.notes[msg.getNoteNumber()]; }
        else if (msg.isNoteOff()) ++c.offs;
    }
    return c;
}

// spelar en ton i en processor i 'sec' sekunder och returnerar ljudet
static juce::AudioBuffer<float> play (TurbinProcessor& p, float sec, int note = 57)
{
    const double sr = 48000.0; const int bs = 512;
    const int total = (int) (sec * sr);
    juce::AudioBuffer<float> out (2, total), buf (2, bs);
    for (int pos = 0; pos < total; pos += bs)
    {
        const int n = std::min (bs, total - pos);
        buf.setSize (2, n, false, false, true);
        juce::MidiBuffer midi;
        if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.9f), 0);
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, n);
    }
    return out;
}
static double rmsOf (const juce::AudioBuffer<float>& b, int from) { return b.getRMSLevel (0, from, b.getNumSamples() - from); }
static float peakOf (const juce::AudioBuffer<float>& b) { return std::max (b.getMagnitude (0, 0, b.getNumSamples()), b.getMagnitude (1, 0, b.getNumSamples())); }
static double brightness (const juce::AudioBuffer<float>& b, int from)
{
    double d = 0, e = 0;
    for (int i = from + 1; i < b.getNumSamples(); ++i) { const double x = b.getSample (0, i), y = x - b.getSample (0, i - 1); d += y * y; e += x * x; }
    return d / std::max (1e-12, e);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    // ---- SAMMA
    {
        Params a, b;
        a.osc[0].pos = 0.3f; a.filt[0].cutoff = 0.5f; a.drive = 0.2f;
        b = a;
        Varvtal::apply (b, 0.0f);
        const bool sameParams = std::memcmp (&a, &b, sizeof (Params)) == 0;
        Ackord ack; ack.reset();
        AckordParams ap;   // AV
        juce::MidiBuffer in, out;
        in.addEvent (juce::MidiMessage::noteOn (1, 60, 0.7f), 10);
        in.addEvent (juce::MidiMessage::controllerEvent (1, 1, 64), 20);
        in.addEvent (juce::MidiMessage::noteOff (1, 60), 300);
        ack.process (ap, in, out, 512, 0.0, 124.0, 48000.0, true);
        bool sameMidi = out.getNumEvents() == in.getNumEvents();
        auto ia = in.cbegin(); auto oa = out.cbegin();
        for (; sameMidi && ia != in.cend(); ++ia, ++oa)
            sameMidi = (*ia).samplePosition == (*oa).samplePosition && (*ia).getMessage().getRawDataSize() == (*oa).getMessage().getRawDataSize()
                    && std::memcmp ((*ia).getMessage().getRawData(), (*oa).getMessage().getRawData(), (size_t) (*ia).getMessage().getRawDataSize()) == 0;
        check (sameParams, "VARVTAL 0 lämnar ljudet orört");
        check (sameMidi, "ACKORD AV släpper igenom all MIDI orörd");
    }

    // ---- VARVTAL
    {
        TurbinProcessor a, b, c;
        for (auto* p : { &a, &b, &c }) { p->setRateAndBufferSizeDetails (48000.0, 512); p->prepareToPlay (48000.0, 512); }
        b.setParam ("trog", 0.0f); b.setParam ("varv", 1.0f);
        c.setParam ("trog", 1.0f); c.setParam ("varv", 1.0f);
        const auto ra = play (a, 1.5f), rb = play (b, 1.5f), rc = play (c, 0.5f);
        const int from = 24000;
        const double la = rmsOf (ra, from), lb = rmsOf (rb, from);
        const double dbDiff = 20.0 * std::log10 (std::max (1e-9, lb) / std::max (1e-9, la));
        std::printf ("VARVTAL  ljusare %.2f -> %.2f, nivå %+.1f dB, topp %.2f, tröghet efter 0,5 s: %.0f %%\n",
                     brightness (ra, from), brightness (rb, from), dbDiff, peakOf (rb), 100.0 * c.varvNow.load());
        check (brightness (rb, from) > brightness (ra, from) * 1.15, "VARVTAL gör ljudet ljusare och fetare");
        check (dbDiff < 4.0 && dbDiff > -6.0, "nivån hålls inom rimliga gränser");
        check (peakOf (rb) <= 1.0f, "ingen topp över 0 dBFS");
        check (c.varvNow.load() < 0.25f, "TRÖGHET: turbinen tar tid på sig");
    }

    // ---- ACKORD (HÅLL, utan transport)
    {
        TurbinProcessor p; p.setRateAndBufferSizeDetails (48000.0, 512); p.prepareToPlay (48000.0, 512);
        p.setParam ("ack", (float) AckMoll7);
        play (p, 0.3f);
        const int voices = p.synth.activeVoices.load();
        std::printf ("ACKORD   MOLL 7 på en tangent: %d röster\n", voices);
        check (voices == 4, "en tangent blir fyra röster");
    }
    {
        Ackord ack; ack.reset();
        AckordParams ap; ap.typ = AckDub; ap.rytm = RStab;
        const double sr = 48000.0, bpm = 120.0; const int bs = 480;   // 480 sampel = 0,02 slag
        const double bps = bpm / 60.0 / sr;
        Counts total; double ppq = 0;
        for (int blk = 0; blk < 200; ++blk)   // 4 slag = en takt
        {
            juce::MidiBuffer in, out;
            if (blk == 0) in.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 0);
            if (blk == 199) in.addEvent (juce::MidiMessage::noteOff (1, 57), 0);
            ack.process (ap, in, out, bs, ppq, bpm, sr, true);
            const auto c = count (out); total.ons += c.ons; total.offs += c.offs;
            ppq += bs * bps;
        }
        for (int blk = 0; blk < 50; ++blk) { juce::MidiBuffer in, out; ack.process (ap, in, out, bs, ppq, bpm, sr, true); const auto c = count (out); total.ons += c.ons; total.offs += c.offs; ppq += bs * bps; }
        const bool clean = ack.shownMask[0].load() == 0 && ack.shownMask[1].load() == 0;
        std::printf ("ACKORD   STAB över en takt: %d på, %d av\n", total.ons, total.offs);
        check (total.ons == 16, "STAB: fyra stötar med fyra toner per takt");
        check (total.offs == total.ons && clean, "inga hängande toner");
    }

    // ---- SJÄLV
    {
        Ackord ack; ack.reset();
        AckordParams ap; ap.typ = AckMoll7; ap.rytm = RPuls; ap.sjalv = true;
        juce::MidiBuffer in, out;
        ack.process (ap, in, out, 24000, 0.0, 120.0, 48000.0, true);
        const int playingOns = count (out).ons;
        Ackord ack2; ack2.reset();
        ack2.process (ap, in, out, 24000, 0.0, 120.0, 48000.0, false);
        const int stoppedOns = count (out).ons;
        std::printf ("SJÄLV    spelar %d toner när låten går, %d när den står\n", playingOns, stoppedOns);
        check (playingOns > 0 && stoppedOns == 0, "SJÄLV spelar bara när låten går");
    }

    // ---- VANDRA och stopp
    {
        Ackord ack; ack.reset();
        AckordParams ap; ap.typ = AckMoll7; ap.rytm = RHall; ap.vandra = 1;   // ett steg per takt
        const double sr = 48000.0, bpm = 120.0; const int bs = 480; const double bps = bpm / 60.0 / sr;
        double ppq = 0; int lowest = 128, changes = 0;
        for (int blk = 0; blk < 300; ++blk)   // 6 slag
        {
            juce::MidiBuffer in, out;
            if (blk == 0) in.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 0);
            ack.process (ap, in, out, bs, ppq, bpm, sr, true);
            const auto c = count (out);
            if (c.ons > 0)
            {
                ++changes;
                for (int k = 0; k < 128; ++k) if (c.notes[k]) { lowest = std::min (lowest, k); break; }
            }
            ppq += bs * bps;
        }
        juce::MidiBuffer in, out;
        ack.process (ap, in, out, bs, ppq, bpm, sr, false);   // transporten stannar med tangenten nere
        const bool released = ack.shownMask[0].load() == 0 && count (out).offs == 4;
        std::printf ("VANDRA   %d ackord på 6 slag, lägsta ton %d\n", changes, lowest);
        check (changes == 2 && lowest == 55, "ackordet flyttar sig vid taktgränsen (A till G)");
        check (released, "stopp släpper ackordet");
    }

    // ---- DUB
    {
        const auto& all = presets();
        int count = 0, loud = 0; float pk = 0;
        for (int i = 0; i < (int) all.size(); ++i)
        {
            if (all[(size_t) i].category != "DUB") continue;
            TurbinProcessor p; p.setRateAndBufferSizeDetails (48000.0, 512); p.prepareToPlay (48000.0, 512);
            p.applyPreset (i);
            p.setParam ("ack", (float) AckDub);
            const auto r = play (p, 1.0f);
            ++count;
            if (rmsOf (r, 0) > 0.005) ++loud;
            pk = std::max (pk, peakOf (r));
        }
        std::printf ("DUB      %d ljud, %d hörs, högsta topp %.2f\n", count, loud, pk);
        check (count == 24 && loud == 24 && pk <= 1.0f, "alla DUB-ljud låter, inga toppar");
    }

    // ---- HALLEN: av = exakt orört, på = svans i ackordets ton, inga toppar
    {
        TurbinProcessor a, b, c;
        for (auto* p : { &a, &b, &c }) { p->setRateAndBufferSizeDetails (48000.0, 512); p->prepareToPlay (48000.0, 512); }
        b.setParam ("hall_tid", 0.9f);   // tid utan HALLEN = fortfarande orört
        c.setParam ("hallen", 0.8f); c.setParam ("hall_tid", 0.8f);
        const auto ra = play (a, 1.0f), rb = play (b, 1.0f), rc = play (c, 1.0f);
        bool same = true;
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < ra.getNumSamples(); ++i) same = same && ra.getSample (ch, i) == rb.getSample (ch, i);
        check (same, "HALLEN av: ljudet exakt som förut");
        double diff = 0; for (int i = 0; i < ra.getNumSamples(); ++i) diff += std::abs (rc.getSample (0, i) - ra.getSample (0, i));
        std::printf ("HALLEN   skillnad %.1f, topp %.2f\n", diff, peakOf (rc));
        check (diff > 10.0, "HALLEN hörs");
        check (peakOf (rc) <= 1.0f, "HALLEN: ingen topp över 0 dBFS");
        // stämningen: ett A (220 Hz) i HALLEN ska ringa på A, inte på ett annat ljud
        Hallen h; h.prepare (48000.0); h.setNotes ({ 57 });
        std::vector<float> L (48000, 0.0f), R (48000, 0.0f);
        uint32_t r = 1; for (int i = 0; i < 480; ++i) { r = r * 1664525u + 1013904223u; L[(size_t) i] = R[(size_t) i] = ((float) (r >> 9) / 4194304.0f - 1.0f) * 0.5f; }
        h.process (L.data(), R.data(), 48000, 1.0f, 0.7f, 0.5f);
        auto energyAt = [&] (double f) { double re = 0, im = 0; for (int i = 4800; i < 48000; ++i) { re += L[(size_t) i] * std::cos (2 * M_PI * f * i / 48000.0); im += L[(size_t) i] * std::sin (2 * M_PI * f * i / 48000.0); } return re * re + im * im; };
        const double onA = energyAt (220.0), offA = energyAt (247.0);
        std::printf ("HALLEN   på A %.3g, bredvid %.3g\n", onA, offA);
        check (onA > offA * 10.0, "HALLEN ringer i ackordets ton");
    }

    // ---- NÖDSTOPP: tonen sjunker och tystnar, kommer tillbaka och är sedan exakt som utan
    {
        Nodstopp ns; ns.prepare (48000.0);
        const int bs = 256; double ph = 0; bool fin = true; float maxJump = 0, prevL = 0;
        std::vector<float> L (bs), R (bs);
        int stoppedBlocks = 0; bool backExact = true;
        for (int blk = 0; blk < 48000 * 3 / bs; ++blk)
        {
            for (int i = 0; i < bs; ++i) { L[(size_t) i] = R[(size_t) i] = 0.5f * (float) std::sin (ph); ph += 2 * M_PI * 220.0 / 48000.0; }
            std::vector<float> dry = L;
            const bool hold = blk >= 40 && blk < 300;
            ns.process (L.data(), R.data(), bs, hold, 0.5f);
            for (int i = 0; i < bs; ++i) { fin = fin && std::isfinite (L[(size_t) i]); maxJump = std::max (maxJump, std::abs (L[(size_t) i] - prevL)); prevL = L[(size_t) i]; }
            if (ns.now() == Nodstopp::Stopped) ++stoppedBlocks;
            if (blk > 450) for (int i = 0; i < bs; ++i) backExact = backExact && L[(size_t) i] == dry[(size_t) i];
        }
        std::printf ("NÖDSTOPP stilla %d block, största hopp %.3f\n", stoppedBlocks, maxJump);
        check (fin && stoppedBlocks > 50, "NÖDSTOPP: turbinen stannar");
        check (backExact, "NÖDSTOPP släppt: tillbaka exakt som förut");
        check (maxJump < 0.2f, "NÖDSTOPP: inga klick");
    }

    // ---- ÖVERVARV: tonen går upp när knappen hålls och tillbaka när den släpps
    {
        TurbinProcessor p; p.setRateAndBufferSizeDetails (48000.0, 512); p.prepareToPlay (48000.0, 512);
        p.setParam ("overvarv", 1.0f);
        play (p, 1.5f);
        const float up = p.synth.tonOff;
        p.setParam ("overvarv", 0.0f);
        play (p, 2.0f);
        std::printf ("ÖVERVARV %.1f halvtoner upp, sedan %.2f\n", up, p.synth.tonOff);
        check (up > 9.0f && p.synth.tonOff < 0.05f, "ÖVERVARV skriker upp och kommer tillbaka");
    }

    std::printf ("\n%s\n", failures ? "FEL" : "ALL OK");
    return failures ? 1 : 0;
}
