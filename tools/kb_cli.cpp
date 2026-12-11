// kb_cli - command line renderer / analyser for the Kick Builder engine.
#include <cstdio>
#include <cstring>
#include <string>

#include "kb_engine.h"
#include "kb_wav.h"

using namespace kb;

namespace {

struct Args {
    std::string command;
    std::string out = "kick.wav";
    int style = 0;
    float bpm = 132.f;
    unsigned long long seed = 42;
    int chaos = 0;
    bool autoGain = true;
    int stretchMode = 0;
    std::string in;
};

int usage() {
    std::printf("Kick Builder CLI\n\n"
                "  kb_cli styles                      list the techno styles\n"
                "  kb_cli render [options]            render one kick to a WAV file\n"
                "  kb_cli demo --out <dir>            render one kick per style\n"
                "  kb_cli analyse --in <file.wav>     peak / rms / f0 / key report\n\n"
                "render options:\n"
                "  --style <0..%d>    style index\n"
                "  --bpm <40..220>    tempo\n"
                "  --seed <n>         random seed\n"
                "  --chaos <0..4>     chaos layers\n"
                "  --no-autogain      disable auto gain\n"
                "  --repitch          use the repitch stretch mode\n"
                "  --out <file.wav>   output file\n", styleCount() - 1);
    return 0;
}

Args parse(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        const std::string a1 = argv[i];
        auto next = [&](const char* def) -> std::string {
            if (i + 1 < argc) return argv[++i];
            return def;
        };
        if (a1 == "--style") a.style = std::atoi(next("0").c_str());
        else if (a1 == "--bpm") a.bpm = (float) std::atof(next("132").c_str());
        else if (a1 == "--seed") a.seed = (unsigned long long) std::atoll(next("42").c_str());
        else if (a1 == "--chaos") a.chaos = std::atoi(next("0").c_str());
        else if (a1 == "--no-autogain") a.autoGain = false;
        else if (a1 == "--repitch") a.stretchMode = 1;
        else if (a1 == "--out") a.out = next("kick.wav");
        else if (a1 == "--in") a.in = next("");
        else if (a1.rfind("--", 0) != 0) a.command = a1;
    }
    return a;
}

int analyse(const Args& a) {
    WavData wav;
    if (!readWav(a.in, wav)) {
        std::printf("cannot read %s\n", a.in.c_str());
        return 1;
    }
    const size_t frames = wav.samples.size() / (size_t) wav.channels;
    std::vector<float> mono(frames);
    for (size_t i = 0; i < frames; ++i) {
        double s = 0.0;
        for (int c = 0; c < wav.channels; ++c) s += wav.samples[i * (size_t) wav.channels + (size_t) c];
        mono[i] = (float) (s / wav.channels);
    }
    std::printf("file        : %s\n", a.in.c_str());
    std::printf("sample rate : %d Hz\n", wav.sampleRate);
    std::printf("duration    : %.3f s\n", (double) frames / wav.sampleRate);
    std::printf("peak        : %.4f (%.2f dBFS)\n", peakOf(mono), linToDb(peakOf(mono)));
    std::printf("rms         : %.4f (%.2f dBFS)\n", rmsOf(mono), linToDb(rmsOf(mono)));

    // dominant frequency (brute force DFT over the first 0.5 s)
    const size_t n = std::min(frames, (size_t) (wav.sampleRate * 0.5));
    double best = 0.0, bestMag = 0.0;
    for (double f = 20.0; f <= 400.0; f += 0.5) {
        const double w = 2.0 * kPi * f / wav.sampleRate;
        double re = 0.0, im = 0.0;
        for (size_t i = 0; i < n; ++i) {
            re += mono[i] * std::cos(w * (double) i);
            im -= mono[i] * std::sin(w * (double) i);
        }
        const double mag = std::sqrt(re * re + im * im) / (double) n;
        if (mag > bestMag) { bestMag = mag; best = f; }
    }
    std::printf("body freq   : %.1f Hz\n", best);
    static const char* names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const int midi = (int) std::lround(69.0 + 12.0 * std::log2(best / 440.0));
    std::printf("note        : %s%d\n", names[((midi % 12) + 12) % 12], midi / 12 - 1);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    const Args a = parse(argc, argv);

    if (a.command == "liststyles") {
        for (int i = 0; i < styleCount(); ++i) std::printf("%s\n", styleDef(i).name);
        return 0;
    }
    if (a.command == "styles" || a.command.empty()) {
        std::printf("%-14s %-10s %-12s %s\n", "STYLE", "BPM", "TUNE Hz", "DESCRIPTION");
        for (int i = 0; i < styleCount(); ++i) {
            const auto& s = styleDef(i);
            std::printf("%-14s %3.0f - %-4.0f %2.0f - %-6.0f %s\n", s.name, s.bpm[0], s.bpm[1],
                        s.bodyTune[0], s.bodyTune[1], s.blurb);
        }
        return 0;
    }
    if (a.command == "analyse") return analyse(a);

    Engine engine;
    engine.prepare(48000.0);
    EngineParams p;
    p.style = a.style;
    p.bpm = a.bpm;
    p.chaosCount = a.chaos;
    p.autoGain = a.autoGain;
    p.stretchMode = a.stretchMode;
    engine.setParams(p);
    engine.randomize(a.seed);
    engine.renderKick(a.seed);

    if (a.command == "demo") {
        for (int i = 0; i < styleCount(); ++i) {
            EngineParams q = p;
            q.style = i;
            engine.setParams(q);
            engine.randomize(a.seed + (unsigned long long) i);
            engine.renderKick(a.seed + (unsigned long long) i);
            std::vector<float> inter;
            inter.insert(inter.end(), engine.postL().begin(), engine.postL().end());
            inter.insert(inter.end(), engine.postR().begin(), engine.postR().end());
            const std::string name = a.out + "/" + styleDef(i).name + ".wav";
            writeWav(name, inter, 2, 48000, 24);
            std::printf("%-14s -> %-40s peak %.3f key %s\n", styleDef(i).name, name.c_str(),
                        peakOf(engine.postL()), engine.detectedKeyName().c_str());
        }
        return 0;
    }

    std::vector<float> inter;
    inter.insert(inter.end(), engine.postL().begin(), engine.postL().end());
    inter.insert(inter.end(), engine.postR().begin(), engine.postR().end());
    if (!writeWav(a.out, inter, 2, 48000, 24)) {
        std::printf("cannot write %s\n", a.out.c_str());
        return 1;
    }
    std::printf("style %-13s bpm %-6.1f dur %.3f s peak %.3f rms %.4f key %s -> %s\n",
                styleDef(a.style).name, a.bpm, (double) engine.postL().size() / 48000.0,
                peakOf(engine.postL()), rmsOf(engine.postL()), engine.detectedKeyName().c_str(), a.out.c_str());
    return 0;
}
