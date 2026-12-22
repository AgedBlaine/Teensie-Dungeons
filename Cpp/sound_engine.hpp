#pragma once
namespace fx {
constexpr int rate = 24000;
using PCM = vector<float>;
using Anchor = array<float, 2>;
constexpr array<int, 10> eqHz{31, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 10000};
struct Edit {
    float vibrato = 0, vibratoHz = 5, tremolo = 0, tremoloHz = 5;
    array<float, eqHz.size()> eqDb{};
    float start = 0, end = 1, volume = 0, speed = 1, pitch = 0, jitter = 5, low = 12000, high = 0,
          intensity = 0, wet = .25f;
    vector<Anchor> points = {{0, 1}, {1, 1}};
    bool operator==(const Edit &) const = default;
};
void to_json(nlohmann::json &j, const Edit &e) {
    j["start"] = e.start;
    j["end"] = e.end;
    j["volume"] = e.volume;
    j["speed"] = e.speed;
    j["pitch"] = e.pitch;
    j["jitter"] = e.jitter;
    j["low"] = e.low;
    j["high"] = e.high;
    j["intensity"] = e.intensity;
    j["wet"] = e.wet;
    j["points"] = e.points;
    j["vibrato"] = e.vibrato;
    j["vibratoHz"] = e.vibratoHz;
    j["tremolo"] = e.tremolo;
    j["tremoloHz"] = e.tremoloHz;
    j["eqDb"] = e.eqDb;
}
void from_json(const nlohmann::json &j, Edit &e) {
    e = Edit{};
    j.at("start").get_to(e.start);
    j.at("end").get_to(e.end);
    j.at("volume").get_to(e.volume);
    j.at("speed").get_to(e.speed);
    j.at("pitch").get_to(e.pitch);
    j.at("jitter").get_to(e.jitter);
    j.at("low").get_to(e.low);
    j.at("high").get_to(e.high);
    j.at("intensity").get_to(e.intensity);
    j.at("wet").get_to(e.wet);
    j.at("points").get_to(e.points);
    if (j.contains("eqDb") && (!j.at("eqDb").is_array() || j.at("eqDb").size() != eqHz.size()))
        throw runtime_error("Expected ten EQ bands");
    e.vibrato = j.value("vibrato", e.vibrato);
    e.vibratoHz = j.value("vibratoHz", e.vibratoHz);
    e.tremolo = j.value("tremolo", e.tremolo);
    e.tremoloHz = j.value("tremoloHz", e.tremoloHz);
    e.eqDb = j.value("eqDb", e.eqDb);
}
struct Layer {
    VS pool;
    float volumeDb = 0, pitchSt = 0, delayMs = 0;
    bool operator==(const Layer &) const = default;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Layer, pool, volumeDb, pitchSt, delayMs)
using Layers = vector<Layer>;
struct Library {
    map<string, Edit> edits;
    map<string, Layers> pools;
    bool operator==(const Library &) const = default;
};
// Keep the first pool readable by games built before layering.
void to_json(nlohmann::json &j, const Library &b) {
    j = {{"edits", b.edits}, {"pools", nlohmann::json::object()}};
    for (auto &[id, layers] : b.pools) {
        j["pools"][id] = layers.at(0).pool;
        if (layers.size() > 1 || layers[0].volumeDb || layers[0].pitchSt || layers[0].delayMs)
            j["layers"][id] = layers;
    }
}
void from_json(const nlohmann::json &j, Library &b) {
    j.at("edits").get_to(b.edits);
    b.pools.clear();
    for (auto &[id, pool] : j.at("pools").get<map<string, VS>>())
        b.pools[id] = {Layer{pool}};
    if (j.contains("layers")) {
        for (auto &[id, layers] : j.at("layers").get<map<string, Layers>>()) {
            if (layers.empty() || layers.front().pool != b.pools.at(id).front().pool)
                throw runtime_error("Inconsistent event layers: " + id);
            b.pools[id] = move(layers);
        }
    }
    for (auto &[id, layers] : b.pools)
        for (auto &l : layers) {
            if (l.pool.empty() || !(abs(l.pitchSt) <= 12 && l.volumeDb >= -48 && l.volumeDb <= 12 &&
                                    l.delayMs >= 0 && l.delayMs <= 5000))
                throw runtime_error("Invalid layer: " + id);
            for (auto &name : l.pool)
                if (count(l.pool.begin(), l.pool.end(), name) != 1)
                    throw runtime_error("Duplicate sample: " + id);
        }
}
Library live, draft;
map<string, PCM> clips;
map<string, VS> last;
mt19937 randomEngine{random_device{}()};
fs::path file;
void validate(const Edit &e) {
    if (!(e.start >= 0 && e.end <= 1 && e.end - e.start >= .0049f && abs(e.pitch) <= 12 && e.speed >= .5f &&
          e.speed <= 2 && e.volume >= -48 && e.volume <= 12 && e.low >= 100 && e.low <= 12000 &&
          e.high >= 0 && e.high <= 8000 && e.jitter >= 0 && e.jitter <= 30 && e.wet >= 0 && e.wet <= 1 &&
          e.intensity >= 0 && e.intensity <= 1 && e.points.size() >= 2 && e.points.size() <= 64 &&
          e.points.front()[0] == 0 && e.points.back()[0] == 1))
        throw runtime_error("Invalid sound settings");
    if (!(e.vibrato >= 0 && e.vibrato <= 100 && e.tremolo >= 0 && e.tremolo <= 100 &&
          e.vibratoHz >= .1f && e.vibratoHz <= 20 && e.tremoloHz >= .1f && e.tremoloHz <= 20))
        throw runtime_error("Invalid modulation settings");
    for (float db : e.eqDb)
        if (!(abs(db) <= 12))
            throw runtime_error("Invalid EQ gain");
    float prev = -1;
    for (auto [x, y] : e.points) {
        if (!(x > prev && y >= 0 && y <= 1))
            throw runtime_error("Invalid fade anchors");
        prev = x;
    }
}
float gain(const Edit &e, float t) {
    for (size_t i = 1; i < e.points.size(); i++) {
        auto [x, y] = e.points[i];
        auto [a, b] = e.points[i - 1];
        if (t <= x)
            return b + (y - b) * clamp((t - a) / (x - a), 0.f, 1.f);
    }
    return e.points.back()[1];
}
// Resample for pitch, then use waveform-similarity overlap-add to restore the requested duration.
PCM tempo(const PCM &src, int length) {
    if (length == src.size())
        return src;
    PCM out(length);
    int hop = min({360, length / 3, int(src.size() / 3)});
    if (hop < 12) {
        for (int i = 0; i < length; i++)
            out[i] = src[size_t(i) * src.size() / length];
        return out;
    }
    for (int at = 0; at < length; at += hop) {
        int expected = int(double(at) * src.size() / length), limit = int(src.size()) - 2 * hop;
        int best = min(limit, expected);
        if (at) {
            float score = -1e9f;
            for (int k = max(0, best - 84), end = min(limit, best + 84); k <= end; k++) {
                float dot = 0, a = .000001f, b = .000001f;
                for (int j = 0; j < hop && at + j < length; j += 4) {
                    float x = src[k + j], y = out[at + j];
                    dot += x * y;
                    a += x * x;
                    b += y * y;
                }
                float match = dot / sqrtf(a * b) - .0006f * abs(k - expected);
                if (match > score) {
                    score = match;
                    best = k;
                }
            }
        }
        for (int j = 0; j < hop * 2 && at + j < length; j++) {
            float fade = at ? min(1.f, float(j) / hop) : 1.f;
            out[at + j] += fade * (src[best + j] - out[at + j]);
        }
    }
    return out;
}
PCM process(const PCM &raw, const Edit &e) {
    validate(e);
    int begin = int(raw.size() * e.start), count = max(1, int(raw.size() * e.end) - begin);
    float ratio = exp2f(e.pitch / 12);
    PCM shifted(max(1, int(roundf(count / ratio))));
    for (int i = 0; i < shifted.size(); i++) {
        float x = min(float(count - 1), i * ratio);
        int a = int(x);
        shifted[i] = raw[begin + a] + (x - a) * (raw[begin + min(count - 1, a + 1)] - raw[begin + a]);
    }
    auto output = tempo(shifted, max(1, int(roundf(count / e.speed))));
    int dry = output.size();
    if (e.vibrato > 0) {
        // Integrate a sinusoidal rate deviation of up to 6%. Taper displacement at the end.
        const PCM source = output;
        double step = 2.0 * PI * e.vibratoHz / rate;
        for (int i = 0; i < dry; ++i) {
            double offset = .0006 * e.vibrato * sin(step * i) / step;
            double x = i + offset * min(1.0, (dry - 1 - i) * step);
            int a = int(x);
            output[i] = source[a] + float(x - a) * (source[min(a + 1, dry - 1)] - source[a]);
        }
    }
    // Peaking biquads, roughly one octave wide. Skip flat bands entirely.
    for (size_t k = 0; k < eqHz.size(); ++k) {
        if (e.eqDb[k] == 0)
            continue;
        double w = 2.0 * PI * eqHz[k] / rate, A = pow(10.0, e.eqDb[k] / 40.0);
        double alpha = sin(w) / (2 * 1.41421356), norm = 1 / (1 + alpha / A);
        double b0 = (1 + alpha * A) * norm, b1 = -2 * cos(w) * norm;
        double b2 = (1 - alpha * A) * norm, a2 = (1 - alpha / A) * norm;
        double z1 = 0, z2 = 0;
        for (float &x : output) {
            double y = b0 * x + z1;
            z1 = b1 * (x - y) + z2;
            z2 = b2 * x - a2 * y;
            x = float(y);
        }
    }
    bool space = e.intensity > 0 && e.wet > 0;
    if (space)
        output.resize(dry + int(rate * (.18f + 1.25f * e.intensity)));
    float lp = 0, hp = 0, l = 1 - expf(-2 * PI * e.low / rate), h = 1 - expf(-2 * PI * e.high / rate),
          amp = powf(10, e.volume / 20);
    array<PCM, 5> lines;
    if (space) {
        int j = 0;
        for (int n : {607, 733, 853, 1031, 1171})
            lines[j++].resize(n);
    }
    for (int i = 0; i < output.size(); i++) {
        float v = output[i] * gain(e, i / float(max(1, dry - 1)));
        if (e.tremolo > 0)
            v *= 1 - .005f * e.tremolo * (1 - cosf(2 * PI * e.tremoloHz * i / rate));
        if (e.high > 0) {
            hp += h * (v - hp);
            v -= hp;
        }
        if (e.low < 12000) {
            lp += l * (v - lp);
            v = lp;
        }
        if (space) {
            float echo = 0;
            for (auto &line : lines) {
                auto &z = line[i % line.size()];
                echo += z;
                z = v + z * (.14f + .69f * e.intensity);
            }
            v = (1 - e.wet) * v + e.wet * echo * .34f * sqrtf(e.intensity);
        }
        output[i] = clamp(v * amp * min({1.f, i / 12.f, (output.size() - i - 1) / 32.f}), -1.f, 1.f);
    }
    return output;
}
string chooseSample(const VS &pool, string &previous) {
    if (pool.empty())
        return "";
    auto k = randomEngine() % pool.size();
    if (pool.size() > 1 && pool[k] == previous)
        k = (k + 1 + randomEngine() % (pool.size() - 1)) % pool.size();
    return previous = pool[k];
}
float randomPitch(float percent) {
    return 1 + uniform_real_distribution<float>(-percent, percent)(randomEngine) / 100;
}
// Mix against one sample clock so DSP and loading time never stagger the starts.
void addLayer(PCM &mix, const PCM &src, const Layer &l, float jitter) {
    double speed = exp2(l.pitchSt / 12.0) * jitter;
    float amp = powf(10, l.volumeDb / 20);
    size_t start = size_t(round(l.delayMs * rate / 1000.0));
    size_t length = size_t(ceil(src.size() / speed));
    mix.resize(max(mix.size(), start + length));
    for (size_t i = 0; i < length; ++i) {
        double x = min(double(src.size() - 1), i * speed);
        size_t a = size_t(x);
        mix[start + i] += amp * (src[a] + float(x - a) * (src[min(a + 1, src.size() - 1)] - src[a]));
    }
}
PCM mixEvent(const Library &bank, const string &id, VS &previous) {
    auto &layers = bank.pools.at(id);
    previous.resize(layers.size());
    PCM mix;
    for (size_t i = 0; i < layers.size(); ++i) {
        auto &l = layers[i];
        auto name = chooseSample(l.pool, previous[i]);
        auto &edit = bank.edits.at(name);
        addLayer(mix, process(clips.at(name), edit), l, randomPitch(edit.jitter));
    }
    for (auto &v : mix)
        v = clamp(v, -1.f, 1.f);
    return mix;
}
bool eventPreview = false;
array<Sound, 16> voices{};
int cursor = 0;
Sound monitor{};
Sound rollVoice{};
double started = 0, duration = 0;
void releaseVoice(Sound &s) {
    if (s.frameCount) {
        StopSound(s);
        UnloadSound(s);
        s = {};
    }
}
void playPCM(PCM &pcm, float speed, bool preview, Sound *dedicated = nullptr) {
    Sound &s = dedicated ? *dedicated : preview ? monitor : voices[cursor++ % voices.size()];
    releaseVoice(s);
    Wave w{(unsigned)pcm.size(), rate, 32, 1, pcm.data()};
    s = LoadSoundFromWave(w);
    if (!s.frameCount)
        return;

    SetSoundPitch(s, speed);
    PlaySound(s);
    if (preview) {
        started = GetTime();
        duration = pcm.size() / double(rate) / speed;
    }
}
void play(const string &name, const Edit &e, bool preview = false) {
    if (testing || mute || !IsAudioDeviceReady() || !clips.count(name))
        return;
    auto pcm = process(clips.at(name), e);
    if (preview)
        eventPreview = false;
    playPCM(pcm, randomPitch(e.jitter), preview);
}
void close() {
    releaseVoice(rollVoice);
    releaseVoice(monitor);
    for (auto &s : voices)
        releaseVoice(s);
}
void loadFolder(const fs::path &folder, const set<string> *requested = nullptr) {
    for (auto &p : fs::directory_iterator(folder)) {
        if (p.path().extension() != ".wav" || !p.is_regular_file() || p.file_size() > 8000000)
            continue;
        if (requested && !requested->count(p.path().stem().string()))
            continue;
        Wave w = LoadWave(p.path().string().c_str());
        if (!w.data)
            continue;
        if (w.sampleRate && w.frameCount >= w.sampleRate / 50 && w.frameCount <= w.sampleRate * 10) {
            WaveFormat(&w, rate, 32, 1);
            if (w.data && w.sampleSize == 32 && w.channels == 1 && w.frameCount > 0) {
                float *samples = (float *)w.data;
                clips[p.path().stem().string()] = PCM(samples, samples + w.frameCount);
            }
        }
        UnloadWave(w);
    }
}
} // namespace fx
