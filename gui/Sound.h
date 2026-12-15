#pragma once
// In-memory sound effects. Nothing is read from disk and Beep() is never used:
// six short PCM WAV images are synthesised once, kept alive for the whole
// program, and played with PlaySoundW(SND_MEMORY | SND_ASYNC).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif
#endif

enum class Sfx { Click = 0, Select, Move, Reject, Win, Draw };

namespace SoundGen {

constexpr int kSampleRate = 22050;   // Hz, 16-bit mono PCM

enum class Shape { Sine, Square };

// One note of a sound. freq <= 0 means silence (a rest).
struct Note {
    double freq;
    double ms;
    double volume;   // 0..1
    Shape  shape;
};

inline void put16(std::vector<uint8_t>& v, uint16_t x) {
    v.push_back(static_cast<uint8_t>(x & 0xFF));
    v.push_back(static_cast<uint8_t>((x >> 8) & 0xFF));
}

inline void put32(std::vector<uint8_t>& v, uint32_t x) {
    put16(v, static_cast<uint16_t>(x & 0xFFFF));
    put16(v, static_cast<uint16_t>((x >> 16) & 0xFFFF));
}

inline void putTag(std::vector<uint8_t>& v, const char* tag) {
    for (int i = 0; i < 4; ++i) v.push_back(static_cast<uint8_t>(tag[i]));
}

// Renders the notes one after another into samples (signed 16-bit).
inline std::vector<int16_t> render(const std::vector<Note>& notes) {
    const double pi = 3.14159265358979323846;
    std::vector<int16_t> out;

    for (const Note& n : notes) {
        int count = static_cast<int>(n.ms * kSampleRate / 1000.0);
        int attack  = (std::max)(1, kSampleRate * 4 / 1000);    // 4 ms fade-in
        int release = (std::max)(1, kSampleRate * 6 / 1000);    // 6 ms fade-out (no clicks)

        for (int i = 0; i < count; ++i) {
            double s = 0.0;
            if (n.freq > 0.0) {
                double t = static_cast<double>(i) / kSampleRate;
                double ph = 2.0 * pi * n.freq * t;
                if (n.shape == Shape::Square) {
                    s = (std::sin(ph) >= 0.0) ? 1.0 : -1.0;
                } else {
                    s = std::sin(ph) + 0.25 * std::sin(2.0 * ph);   // soft second harmonic
                    s /= 1.25;
                }
                double env = std::exp(-3.0 * static_cast<double>(i) / count);   // natural decay
                if (i < attack)          env *= static_cast<double>(i) / attack;
                if (count - i < release) env *= static_cast<double>(count - i) / release;
                s *= env * n.volume;
            }
            double v = s * 32767.0;
            if (v > 32767.0) v = 32767.0;
            if (v < -32767.0) v = -32767.0;
            out.push_back(static_cast<int16_t>(v));
        }
    }
    return out;
}

// Wraps samples in a canonical 44-byte-header WAV image.
inline std::vector<uint8_t> toWav(const std::vector<int16_t>& samples) {
    const uint32_t dataBytes = static_cast<uint32_t>(samples.size() * 2);
    std::vector<uint8_t> wav;
    wav.reserve(44 + dataBytes);

    putTag(wav, "RIFF");
    put32(wav, 36 + dataBytes);
    putTag(wav, "WAVE");
    putTag(wav, "fmt ");
    put32(wav, 16);                         // fmt chunk size
    put16(wav, 1);                          // PCM
    put16(wav, 1);                          // mono
    put32(wav, kSampleRate);
    put32(wav, kSampleRate * 2);            // byte rate
    put16(wav, 2);                          // block align
    put16(wav, 16);                         // bits per sample
    putTag(wav, "data");
    put32(wav, dataBytes);
    for (int16_t s : samples) put16(wav, static_cast<uint16_t>(s));
    return wav;
}

inline std::vector<uint8_t> build(Sfx which) {
    using S = Shape;
    switch (which) {
    case Sfx::Click:   // short, bright tick
        return toWav(render({ { 1000.0, 30, 0.45, S::Sine } }));
    case Sfx::Select:  // a single soft note
        return toWav(render({ { 880.0, 60, 0.45, S::Sine } }));
    case Sfx::Move:    // two quick rising notes
        return toWav(render({ { 523.25, 55, 0.50, S::Sine }, { 659.25, 75, 0.50, S::Sine } }));
    case Sfx::Reject:  // low double buzz
        return toWav(render({ { 150.0, 70, 0.28, S::Square }, { 0.0, 25, 0.0, S::Sine },
                              { 120.0, 120, 0.28, S::Square } }));
    case Sfx::Win:     // rising arpeggio C-E-G-C
        return toWav(render({ { 523.25, 100, 0.50, S::Sine }, { 659.25, 100, 0.50, S::Sine },
                              { 783.99, 100, 0.50, S::Sine }, { 1046.50, 340, 0.50, S::Sine } }));
    case Sfx::Draw:    // two falling, softer notes
        return toWav(render({ { 392.00, 170, 0.45, S::Sine }, { 329.63, 280, 0.45, S::Sine } }));
    }
    return {};
}

} // namespace SoundGen

#ifdef _WIN32
class SoundManager {
public:
    // Call once at startup so the buffers are generated before the first play.
    static void init() { instance(); }

    static void play(Sfx which) { instance().playImpl(which); }

    static bool isMuted() { return instance().muted_; }

    // The mute setting lasts for the whole session (it is never saved to disk).
    static void toggleMute() {
        SoundManager& m = instance();
        m.muted_ = !m.muted_;
        if (m.muted_) PlaySoundW(nullptr, nullptr, 0);   // stop anything still playing
    }

private:
    SoundManager() {
        for (int i = 0; i < kCount; ++i) buffers_[i] = SoundGen::build(static_cast<Sfx>(i));
    }

    ~SoundManager() {
        PlaySoundW(nullptr, nullptr, 0);   // stop playback before the buffers are freed
    }

    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;

    static SoundManager& instance() {
        static SoundManager inst;
        return inst;
    }

    void playImpl(Sfx which) {
        if (muted_) return;
        const std::vector<uint8_t>& buf = buffers_[static_cast<int>(which)];
        if (buf.empty()) return;
        // The buffer is never modified or freed while the program runs, so it is
        // safe for the asynchronous playback to keep reading it.
        PlaySoundW(reinterpret_cast<LPCWSTR>(buf.data()), nullptr,
                   SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }

    static constexpr int kCount = 6;
    std::array<std::vector<uint8_t>, kCount> buffers_;
    bool muted_ = false;
};
#endif
