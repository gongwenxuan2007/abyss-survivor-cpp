#include "game.hpp"

#include <chrono>

namespace {
    constexpr unsigned SAMPLE_RATE = 44100;

    std::vector<sf::Int16> makeTone(float freq, float dur, int type, float slide = 0.f) {
        const size_t n = (size_t)(SAMPLE_RATE * dur);
        std::vector<sf::Int16> out(n);
        float phase = 0.f;
        for (size_t i = 0; i < n; ++i) {
            const float t = (float)i / SAMPLE_RATE;
            const float k = dur > 0.f ? t / dur : 0.f;
            const float f = freq + slide * k;
            phase += f / SAMPLE_RATE;
            const float p = std::fmod(phase, 1.f);
            float v = 0.f;
            switch (type) {
            case 0: v = p < 0.5f ? 1.f : -1.f; break;              // square
            case 1: v = 2.f * p - 1.f; break;                       // saw
            case 2: v = std::sin(p * TAU); break;                   // sine
            default: v = std::sin(p * TAU) * 0.7f + std::sin(p * TAU * 2.f) * 0.3f; break;
            }
            const float env = std::pow(1.f - k, 1.6f) * std::min(1.f, t * 140.f);
            out[i] = (sf::Int16)(v * env * 22000.f);
        }
        return out;
    }

    std::vector<sf::Int16> makeNoise(float dur, float lowFreq = 0.f) {
        const size_t n = (size_t)(SAMPLE_RATE * dur);
        std::vector<sf::Int16> out(n);
        static std::mt19937 rng(12345);
        std::uniform_real_distribution<float> d(-1.f, 1.f);
        float prev = 0.f;
        for (size_t i = 0; i < n; ++i) {
            const float t = (float)i / SAMPLE_RATE;
            const float k = t / dur;
            const float raw = d(rng);
            if (lowFreq > 0.f) prev = prev * 0.7f + raw * 0.3f;
            const float v = lowFreq > 0.f ? prev : raw;
            const float env = std::pow(1.f - k, 2.f);
            out[i] = (sf::Int16)(v * env * 18000.f);
        }
        return out;
    }

    void mix(std::vector<sf::Int16>& dst, const std::vector<sf::Int16>& src, float vol = 1.f) {
        if (dst.size() < src.size()) dst.resize(src.size(), 0);
        for (size_t i = 0; i < src.size(); ++i) {
            const int v = (int)dst[i] + (int)(src[i] * vol);
            dst[i] = (sf::Int16)clampf((float)v, -32768.f, 32767.f);
        }
    }

    void addBuffer(std::unordered_map<std::string, sf::SoundBuffer>& buffers,
                   const std::string& name, const std::vector<sf::Int16>& samples) {
        sf::SoundBuffer b;
        if (!samples.empty()) b.loadFromSamples(samples.data(), samples.size(), 1, SAMPLE_RATE);
        buffers.emplace(name, std::move(b));
    }
}

void Game::buildSoundBuffers() {
    addBuffer(soundBuffers_, "shoot",   makeTone(920.f, 0.09f, 0, -420.f));
    addBuffer(soundBuffers_, "kill",    makeTone(320.f, 0.13f, 1, -180.f));
    addBuffer(soundBuffers_, "pickup",  makeTone(680.f, 0.12f, 2, 340.f));
    addBuffer(soundBuffers_, "eshoot",  makeTone(540.f, 0.13f, 0, -240.f));
    addBuffer(soundBuffers_, "hurt",    makeTone(190.f, 0.22f, 1, -100.f));
    addBuffer(soundBuffers_, "block",   makeTone(1280.f, 0.11f, 2, -560.f));
    addBuffer(soundBuffers_, "heart",   makeTone(540.f, 0.16f, 2, 240.f));
    addBuffer(soundBuffers_, "nova",    makeTone(280.f, 0.38f, 3, 720.f));
    addBuffer(soundBuffers_, "levelup", makeTone(440.f, 0.42f, 3, 520.f));
    addBuffer(soundBuffers_, "boss",    makeTone(120.f, 0.55f, 1, -60.f));

    {
        auto s = makeNoise(0.30f, 240.f);
        mix(s, makeTone(90.f, 0.30f, 2, -40.f), 0.8f);
        addBuffer(soundBuffers_, "explode", s);
    }

    // 预创建播放池
    sounds_.reserve(32);
    for (int i = 0; i < 32; ++i) sounds_.emplace_back();
}

void Game::sfx(const std::string& name) {
    if (muted_ || masterVol_ <= 0.f) return;

    // 同一音效的节流，避免密集触发造成爆音
    static const std::unordered_map<std::string, float> gaps = {
        { "shoot", 0.07f }, { "kill", 0.06f }, { "pickup", 0.05f },
        { "explode", 0.09f }, { "eshoot", 0.10f }, { "hurt", 0.10f },
        { "block", 0.09f }, { "nova", 0.14f }
    };
    auto it = soundBuffers_.find(name);
    if (it == soundBuffers_.end()) return;

    const float now = std::chrono::duration<float>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    auto gi = gaps.find(name);
    if (gi != gaps.end()) {
        float& last = sfxLast_[name];
        if (now - last < gi->second) return;
        last = now;
    }

    for (sf::Sound& s : sounds_) {
        if (s.getStatus() != sf::Sound::Playing) {
            s.setBuffer(it->second);
            s.setVolume(70.f * masterVol_);
            s.play();
            return;
        }
    }
}

void Game::playTone(float freq, float dur, int type, float vol, float slide) {
    (void)freq; (void)dur; (void)type; (void)vol; (void)slide;
    // 预留：动态音效。当前音效均由 buildSoundBuffers 预生成。
}

void Game::playNoise(float dur, float vol) {
    (void)dur; (void)vol;
}
