#include "qbx_audio.hpp"
#include "qbx_memory.hpp"

#include "audio_backend.hpp"
#include "sample.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <limits>
#include <map>
#include <mutex>
#include <queue>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace QBX {
    namespace Audio {
        namespace {
            constexpr float Pi = 3.14159265358979323846f;
            constexpr uint32_t DeviceSampleRate = 44100;
            constexpr double TimerTicksPerSecond = 18.2;

            enum class SoundKind {
                None,
                Music,
                Raw,
                RawPipe,
                Placeholder,
            };

            struct MusicStream;

            struct SoundHandle {
                SoundKind kind = SoundKind::None;
                std::shared_ptr<MusicStream> music;
                std::string fileName;
                std::vector<uint8_t> memoryData;
                std::string mode;
                uint32_t frames = 0;
                int32_t channels = 0;
                int32_t bits = 0;
                uint32_t sampleRate = 0;
                std::vector<uint8_t> data;
                bool looping = false;
                bool paused = false;
                bool playing = false;
                bool autoKill = false;
                double limitSeconds = 0.0;
                double limitEnd = 0.0;
                float volume = 1.0f;
                float pan = 0.0f;
                bool isPlaceholder = false;
                bool isRawPipe = false;
            };

            std::map<int64_t, SoundHandle> g_soundHandles;
            std::mutex g_handlesMutex;
            int64_t g_nextHandle = 1;

            std::unique_ptr<OutputBackend> g_backend;
            bool g_backendInitialized = false;
            bool g_mixerHooked = false;

            struct MusicStream {
                std::shared_ptr<Sample> sample;
                std::atomic<bool> playing{false};
                std::atomic<bool> paused{false};
                std::atomic<bool> looping{false};
                std::atomic<float> volume{1.0f};
                std::atomic<float> pan{0.0f};
                std::atomic<double> framePosition{0.0};
                std::atomic<double> limitEnd{0.0};

                double GetLength() const {
                    return sample ? sample->Duration() : 0.0;
                }

                double GetPos() const {
                    return framePosition.load() / static_cast<double>(DeviceSampleRate);
                }
            };

            bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle) {
                if (needle.empty() || needle.size() > haystack.size()) {
                    return false;
                }
                std::string lowerHaystack;
                std::string lowerNeedle;
                lowerHaystack.reserve(haystack.size());
                lowerNeedle.reserve(needle.size());
                for (char c : haystack) {
                    lowerHaystack.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
                }
                for (char c : needle) {
                    lowerNeedle.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
                }
                return lowerHaystack.find(lowerNeedle) != std::string::npos;
            }

            bool EndsWithIgnoreCase(std::string_view text, std::string_view suffix) {
                if (suffix.size() > text.size()) {
                    return false;
                }
                std::string lowerText;
                std::string lowerSuffix;
                lowerText.reserve(text.size());
                lowerSuffix.reserve(suffix.size());
                for (char c : text) {
                    lowerText.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
                }
                for (char c : suffix) {
                    lowerSuffix.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
                }
                return lowerText.size() >= lowerSuffix.size() && lowerText.compare(lowerText.size() - lowerSuffix.size(), lowerSuffix.size(), lowerSuffix) == 0;
            }

            bool IsMidiHeader(const uint8_t *data, int64_t size) {
                if (size < 4) {
                    return false;
                }
                return data[0] == 'M' && data[1] == 'T' && data[2] == 'h' && data[3] == 'd';
            }

            bool IsMidiSource(const DString &source, const DString &mode) {
                const bool fromMemory = ContainsIgnoreCase(std::string_view(mode.Data(), static_cast<std::size_t>(mode.Length())), "memory");
                if (fromMemory) {
                    return IsMidiHeader(reinterpret_cast<const uint8_t *>(source.Data()), source.Length());
                }
                const std::string_view fileName(source.Data(), static_cast<std::size_t>(source.Length()));
                return EndsWithIgnoreCase(fileName, ".mid") || EndsWithIgnoreCase(fileName, ".midi") || EndsWithIgnoreCase(fileName, ".kar") ||
                       EndsWithIgnoreCase(fileName, ".rmi");
            }

            bool IsValidMp3Sync(const uint8_t *data, int64_t size, int64_t offset) {
                if (offset + 4 > size) {
                    return false;
                }
                const uint8_t b1 = data[offset + 1];
                if (data[offset] != 0xFF || (b1 & 0xE0) != 0xE0) {
                    return false;
                }
                const uint8_t version = (b1 >> 3) & 0x3;
                const uint8_t layer = (b1 >> 1) & 0x3;
                const uint8_t byte2 = data[offset + 2];
                const uint8_t bitrateIndex = (byte2 >> 4) & 0xF;
                const uint8_t sampleRateIndex = (byte2 >> 2) & 0x3;
                if (version == 0x1 || layer == 0x0 || bitrateIndex == 0x0 || bitrateIndex == 0xF || sampleRateIndex == 0x3) {
                    return false;
                }
                return true;
            }

            std::string DetectMemoryFileTypeImpl(const uint8_t *data, int64_t size) {
                if (size < 4) {
                    return ".mp3";
                }

                if (data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F') {
                    if (size >= 12 && data[8] == 'W' && data[9] == 'A' && data[10] == 'V' && data[11] == 'E') {
                        return ".wav";
                    }
                }

                if (data[0] == 'O' && data[1] == 'g' && data[2] == 'g' && data[3] == 'S') {
                    return ".ogg";
                }

                if (data[0] == 'f' && data[1] == 'L' && data[2] == 'a' && data[3] == 'C') {
                    return ".flac";
                }

                if (data[0] == 'I' && data[1] == 'D' && data[2] == '3') {
                    return ".mp3";
                }

                const int64_t probeLimit = std::min<int64_t>(4096, size - 3);
                for (int64_t i = 0; i < probeLimit; ++i) {
                    if (IsValidMp3Sync(data, size, i)) {
                        return ".mp3";
                    }
                }

                return ".mp3";
            }

            std::string DetectMemoryFileType(const DString &source) {
                return DetectMemoryFileTypeImpl(reinterpret_cast<const uint8_t *>(source.Data()), source.Length());
            }

            int32_t SoundTypeFromBits(int32_t bits) {
                if (bits == 32) {
                    return 4 + 256; // FP32
                }
                if (bits == 16) {
                    return 2 + 128; // signed int16
                }
                if (bits == 8) {
                    return 1 + 128 + 1024; // unsigned int8
                }
                return 0;
            }

            int64_t AllocateHandle() {
                return g_nextHandle++;
            }

            bool IsAudioDeviceReady() {
                return g_backend && g_backendInitialized && g_backend->IsReady();
            }

            void EnsureAudioDevice() {
                if (!g_backend) {
                    g_backend = CreateOutputBackend();
                }
                if (!g_backendInitialized) {
                    g_backendInitialized = g_backend->Initialize();
                }
            }

            extern "C" void QbxAudioRenderCallback(float *bufferData, uint32_t frames, void *userData);

            void EnsureMixerHook() {
                if (!g_mixerHooked && IsAudioDeviceReady()) {
                    g_backend->SetCallback(QbxAudioRenderCallback, nullptr);
                    g_mixerHooked = true;
                }
            }

            // ── PSG / Raw mixed-stream renderer ───────────────────────────────

            struct PsgEvent {
                enum class Type { Note, Rest, NoOp } type = Type::NoOp;
                float frequency = 0.0f;
                int32_t samples = 0;
                float volume = 1.0f;
                float pan = 0.0f;
                int32_t waveform = 1;
                float waveformParam = 0.0f;
            };

            class Mixer;
            static Mixer *g_mixer = nullptr;

            class Mixer {
              public:
                static constexpr uint32_t SampleRate = DeviceSampleRate;

                struct Voice {
                    std::mutex mtx;
                    std::condition_variable cv;
                    std::queue<PsgEvent> queue;
                    PsgEvent current;
                    int32_t samplesRemaining = 0;
                    double phase = 0.0;
                    float noiseState = 0.0f;

                    // Voice state
                    int32_t octave = 2;
                    int32_t defaultLength = 8;
                    int32_t tempo = 120;
                    int32_t volume = 50;
                    int32_t pan = 50;
                    int32_t waveform = 1;
                    float waveformParam = 0.0f;
                    bool legato = false;
                    bool staccato = false;
                    bool normal = true;
                };

                struct RawPipe {
                    std::mutex mtx;
                    std::deque<float> buffer;
                    bool active = true;
                };

                std::array<Voice, 4> voices;
                std::mutex rawMtx;
                std::unordered_map<int64_t, std::shared_ptr<RawPipe>> rawPipes;
                RawPipe internalRaw;
                int64_t nextRawHandle = 1;

                std::vector<std::shared_ptr<MusicStream>> music;
                std::mutex musicMtx;

                std::atomic<bool> backgroundMusic{false};
                std::atomic<bool> soundWait{false};
                std::mt19937 rng{std::random_device{}()};
                std::uniform_real_distribution<float> noiseDist{-1.0f, 1.0f};

                Mixer() {
                    g_mixer = this;
                }

                ~Mixer() {
                    g_mixer = nullptr;
                }

                void AddMusic(const std::shared_ptr<MusicStream> &stream) {
                    std::lock_guard<std::mutex> lock(musicMtx);
                    music.push_back(stream);
                }

                void RemoveMusic(const std::shared_ptr<MusicStream> &stream) {
                    std::lock_guard<std::mutex> lock(musicMtx);
                    std::erase(music, stream);
                }

                float PanLeft(float pan) const {
                    return 0.5f * (1.0f - pan);
                }

                float PanRight(float pan) const {
                    return 0.5f * (1.0f + pan);
                }

                float WaveformValue(int32_t waveform, double phase, float param, float &noiseState) {
                    switch (waveform) {
                    case 2: // sawtooth
                        return static_cast<float>(2.0 * (phase / (2.0 * Pi) - std::floor(phase / (2.0 * Pi) + 0.5)));
                    case 3: // triangle
                    {
                        double t = phase / (2.0 * Pi);
                        double saw = 2.0 * (t - std::floor(t + 0.5));
                        return static_cast<float>(2.0 * std::abs(saw) - 1.0);
                    }
                    case 4: // sine
                        return static_cast<float>(std::sin(phase));
                    case 5: // white noise
                        noiseState = noiseDist(rng);
                        return noiseState;
                    case 6: // pink noise (approximation)
                        noiseState = 0.7f * noiseState + 0.3f * noiseDist(rng);
                        return noiseState;
                    case 7: // brownian noise
                        noiseState = 0.9f * noiseState + 0.1f * noiseDist(rng);
                        return noiseState;
                    case 8: // LFSR noise (use white noise approximation)
                        return noiseDist(rng);
                    case 9: { // pulse with duty cycle
                        float duty = param;
                        if (duty < 0.0f || duty > 1.0f) {
                            duty = 0.5f;
                        }
                        double t = phase / (2.0 * Pi);
                        return static_cast<float>((t - std::floor(t) < duty) ? 1.0f : -1.0f);
                    }
                    case 10: // custom waveform placeholder (square)
                    case 1:  // square
                    default:
                        return static_cast<float>((phase < Pi) ? 1.0f : -1.0f);
                    }
                }

                int32_t NoteToNumber(char note, int32_t octave, char accidental) {
                    int32_t base = 0;
                    switch (std::tolower(static_cast<unsigned char>(note))) {
                    case 'c':
                        base = 0;
                        break;
                    case 'd':
                        base = 2;
                        break;
                    case 'e':
                        base = 4;
                        break;
                    case 'f':
                        base = 5;
                        break;
                    case 'g':
                        base = 7;
                        break;
                    case 'a':
                        base = 9;
                        break;
                    case 'b':
                        base = 11;
                        break;
                    default:
                        return -1;
                    }
                    if (accidental == '#' || accidental == '+') {
                        base++;
                    } else if (accidental == '-') {
                        base--;
                    }
                    // C4 = 48 in MIDI-ish numbering; align so A4=440
                    return base + (octave + 1) * 12;
                }

                float NoteNumberToFrequency(int32_t noteNumber) {
                    // A4 = note 69 = 440 Hz
                    return 440.0f * static_cast<float>(std::pow(2.0, static_cast<double>(noteNumber - 69) / 12.0));
                }

                int32_t ParseNumber(const char *&p, const char *end, int32_t defaultValue) {
                    if (p >= end) {
                        return defaultValue;
                    }
                    if (*p == '=') {
                        size_t pos = 0;
                        std::string_view sv(p + 1, static_cast<size_t>(end - (p + 1)));
                        double num = 0.0;
                        const DString *str = nullptr;
                        if (Memory::TryUnpackVarPtr(sv, pos, num, str)) {
                            p += 1 + pos;
                            if (p < end && *p == ';') {
                                ++p;
                            }
                            return static_cast<int32_t>(std::round(num));
                        }
                    }
                    if (!std::isdigit(static_cast<unsigned char>(*p))) {
                        return defaultValue;
                    }
                    int32_t value = 0;
                    while (p < end && std::isdigit(static_cast<unsigned char>(*p))) {
                        value = value * 10 + (*p - '0');
                        ++p;
                    }
                    return value;
                }

                int32_t SamplesForNote(int32_t length, int32_t tempo, bool staccato, bool legato) {
                    if (length <= 0) {
                        length = 8;
                    }
                    // length is denominator (1=whole, 4=quarter, 8=eighth)
                    double seconds = (240.0 / static_cast<double>(length * tempo));
                    if (staccato) {
                        seconds *= 0.75;
                    }
                    // legato uses full length
                    (void)legato;
                    return static_cast<int32_t>(seconds * SampleRate);
                }

                // Returns total seconds consumed by note/rest events in this MML string.
                double ParseMmlString(const DString &mml, Voice &voice, std::vector<PsgEvent> &events, int recursionDepth = 0) {
                    const char *p = mml.Data();
                    const char *end = p + mml.Length();
                    double totalSeconds = 0.0;

                    while (p < end) {
                        char c = static_cast<char>(std::toupper(static_cast<unsigned char>(*p)));
                        ++p;
                        if (std::isspace(static_cast<unsigned char>(c)) || c == '\0') {
                            continue;
                        }

                        if (c == ' ' || c == '\t') {
                            continue;
                        }

                        if (c == 'X') {
                            size_t pos = 0;
                            std::string_view sv(p, static_cast<size_t>(end - p));
                            double num = 0.0;
                            const DString *str = nullptr;
                            if (Memory::TryUnpackVarPtr(sv, pos, num, str) && str != nullptr) {
                                p += pos;
                                if (p < end && *p == ';') {
                                    ++p;
                                }
                                if (recursionDepth < 16) {
                                    totalSeconds += ParseMmlString(*str, voice, events, recursionDepth + 1);
                                }
                            } else {
                                while (p < end && *p != ';') {
                                    ++p;
                                }
                                if (p < end && *p == ';') {
                                    ++p;
                                }
                            }
                            continue;
                        }

                        if (c == 'O') {
                            int32_t value = ParseNumber(p, end, voice.octave);
                            voice.octave = std::clamp(value, 0, 6);
                            continue;
                        }

                        if (c == '<') {
                            voice.octave = std::clamp(voice.octave - 1, 0, 6);
                            continue;
                        }
                        if (c == '>') {
                            voice.octave = std::clamp(voice.octave + 1, 0, 6);
                            continue;
                        }

                        if (c == 'L') {
                            voice.defaultLength = std::clamp(ParseNumber(p, end, voice.defaultLength), 1, 64);
                            continue;
                        }

                        if (c == 'T') {
                            voice.tempo = std::clamp(ParseNumber(p, end, voice.tempo), 32, 255);
                            continue;
                        }

                        if (c == 'V') {
                            voice.volume = std::clamp(ParseNumber(p, end, voice.volume), 0, 100);
                            continue;
                        }

                        if (c == 'S') {
                            voice.pan = std::clamp(ParseNumber(p, end, voice.pan), 0, 100);
                            continue;
                        }

                        if (c == 'W' || c == '@') {
                            voice.waveform = std::clamp(ParseNumber(p, end, voice.waveform), 1, 10);
                            continue;
                        }

                        if (c == 'Y') {
                            voice.waveformParam = static_cast<float>(ParseNumber(p, end, 0));
                            continue;
                        }

                        if (c == 'Q') {
                            // volume ramp ignored
                            (void)ParseNumber(p, end, 0);
                            continue;
                        }

                        if (c == 'M') {
                            if (p >= end) {
                                continue;
                            }
                            char m = static_cast<char>(std::toupper(static_cast<unsigned char>(*p)));
                            ++p;
                            if (m == 'B') {
                                backgroundMusic.store(true);
                            } else if (m == 'F') {
                                backgroundMusic.store(false);
                            } else if (m == 'N') {
                                voice.normal = true;
                                voice.legato = false;
                                voice.staccato = false;
                            } else if (m == 'L') {
                                voice.normal = false;
                                voice.legato = true;
                                voice.staccato = false;
                            } else if (m == 'S') {
                                voice.normal = false;
                                voice.legato = false;
                                voice.staccato = true;
                            }
                            continue;
                        }

                        if (c == 'A' || c == 'B' || c == 'C' || c == 'D' || c == 'E' || c == 'F' || c == 'G' || c == 'N' || c == 'R' || c == 'P') {
                            int32_t noteNumber = -1;
                            if (c == 'N') {
                                noteNumber = std::clamp(ParseNumber(p, end, 0), 0, 84);
                            } else if (c == 'R' || c == 'P') {
                                // rest
                            } else {
                                char accidental = 0;
                                if (p < end && (*p == '#' || *p == '+' || *p == '-')) {
                                    accidental = *p;
                                    ++p;
                                }
                                noteNumber = NoteToNumber(c, voice.octave, accidental);
                                if (noteNumber < 0) {
                                    continue;
                                }
                            }

                            int32_t length = voice.defaultLength;
                            if (p < end && std::isdigit(static_cast<unsigned char>(*p))) {
                                length = ParseNumber(p, end, length);
                                if (length <= 0) {
                                    length = voice.defaultLength;
                                }
                            }

                            // Dots
                            int32_t dots = 0;
                            while (p < end && *p == '.') {
                                ++dots;
                                ++p;
                            }

                            int32_t samples = SamplesForNote(length, voice.tempo, voice.staccato, voice.legato);
                            double multiplier = 1.0;
                            double add = 0.5;
                            for (int i = 0; i < dots; ++i) {
                                multiplier += add;
                                add *= 0.5;
                            }
                            samples = static_cast<int32_t>(samples * multiplier);

                            PsgEvent ev;
                            ev.samples = samples;
                            if (c == 'R' || c == 'P' || noteNumber < 0) {
                                ev.type = PsgEvent::Type::Rest;
                            } else {
                                ev.type = PsgEvent::Type::Note;
                                ev.frequency = NoteNumberToFrequency(noteNumber);
                                ev.volume = voice.volume / 100.0f;
                                ev.pan = (voice.pan - 50) / 50.0f;
                                ev.waveform = voice.waveform;
                                ev.waveformParam = voice.waveformParam;
                            }
                            events.push_back(ev);
                            totalSeconds += static_cast<double>(samples) / SampleRate;
                            continue;
                        }

                        if (c == 'X') {
                            // Variable indirection not supported; skip to next non-whitespace token
                            while (p < end && std::isspace(static_cast<unsigned char>(*p))) {
                                ++p;
                            }
                            // skip a single token
                            while (p < end && !std::isspace(static_cast<unsigned char>(*p))) {
                                ++p;
                            }
                            continue;
                        }

                        // Unknown command: ignore.
                    }
                    return totalSeconds;
                }

                void Render(float *buffer, uint32_t frames) {
                    std::vector<std::shared_ptr<MusicStream>> activeMusic;
                    {
                        std::lock_guard<std::mutex> lock(musicMtx);
                        activeMusic = music;
                    }

                    for (uint32_t i = 0; i < frames; ++i) {
                        float left = 0.0f;
                        float right = 0.0f;

                        for (std::size_t v = 0; v < voices.size(); ++v) {
                            Voice &voice = voices[v];
                            std::lock_guard<std::mutex> lock(voice.mtx);

                            if (voice.samplesRemaining <= 0 && !voice.queue.empty() && !soundWait.load()) {
                                voice.current = voice.queue.front();
                                voice.queue.pop();
                                voice.samplesRemaining = voice.current.samples;
                                voice.phase = 0.0;
                            }

                            if (voice.samplesRemaining > 0 && voice.current.type != PsgEvent::Type::Rest) {
                                float sample = WaveformValue(voice.current.waveform, voice.phase, voice.current.waveformParam, voice.noiseState);
                                voice.phase += 2.0 * Pi * static_cast<double>(voice.current.frequency) / static_cast<double>(SampleRate);
                                if (voice.phase >= 2.0 * Pi) {
                                    voice.phase -= 2.0 * Pi;
                                }
                                float vol = voice.current.volume;
                                left += sample * vol * PanLeft(voice.current.pan);
                                right += sample * vol * PanRight(voice.current.pan);
                            }

                            if (voice.samplesRemaining > 0) {
                                --voice.samplesRemaining;
                            }
                            if (voice.samplesRemaining == 0) {
                                voice.cv.notify_all();
                            }
                        }

                        {
                            std::lock_guard<std::mutex> lock(rawMtx);
                            for (auto &entry : rawPipes) {
                                std::shared_ptr<RawPipe> pipe = entry.second;
                                if (pipe && pipe->active) {
                                    std::lock_guard<std::mutex> plock(pipe->mtx);
                                    if (pipe->buffer.size() >= 2) {
                                        left += pipe->buffer.front();
                                        pipe->buffer.pop_front();
                                        right += pipe->buffer.front();
                                        pipe->buffer.pop_front();
                                    }
                                }
                            }
                            {
                                std::lock_guard<std::mutex> plock(internalRaw.mtx);
                                if (internalRaw.active && internalRaw.buffer.size() >= 2) {
                                    left += internalRaw.buffer.front();
                                    internalRaw.buffer.pop_front();
                                    right += internalRaw.buffer.front();
                                    internalRaw.buffer.pop_front();
                                }
                            }
                        }

                        // Mix active music streams.
                        for (auto &stream : activeMusic) {
                            if (!stream || !stream->playing.load() || stream->paused.load() || !stream->sample) {
                                continue;
                            }
                            const Sample &sample = *stream->sample;
                            if (sample.data.empty()) {
                                continue;
                            }

                            const uint32_t totalFrames = sample.Frames();
                            if (totalFrames == 0) {
                                continue;
                            }

                            double pos = stream->framePosition.load();
                            const double limitEnd = stream->limitEnd.load();
                            if (limitEnd > 0.0 && pos >= limitEnd * DeviceSampleRate) {
                                stream->playing.store(false);
                                continue;
                            }

                            uint32_t index = static_cast<uint32_t>(pos);
                            if (index >= totalFrames) {
                                if (stream->looping.load()) {
                                    pos = 0.0;
                                    index = 0;
                                } else {
                                    stream->playing.store(false);
                                    continue;
                                }
                            }

                            const float vol = stream->volume.load();
                            const float pan = stream->pan.load();
                            const float leftGain = vol * PanLeft(pan);
                            const float rightGain = vol * PanRight(pan);
                            const std::size_t sampleOffset = static_cast<std::size_t>(index) * sample.channels;
                            left += sample.data[sampleOffset] * leftGain;
                            right += sample.data[sampleOffset + 1] * rightGain;

                            stream->framePosition.store(pos + 1.0);
                        }

                        buffer[2 * i] += left;
                        buffer[2 * i + 1] += right;
                    }
                }

                int64_t OpenRawPipe() {
                    std::lock_guard<std::mutex> lock(rawMtx);
                    int64_t handle = nextRawHandle++;
                    rawPipes[handle] = std::make_shared<RawPipe>();
                    return static_cast<int64_t>(handle);
                }

                void CloseRawPipe(int64_t handle) {
                    std::lock_guard<std::mutex> lock(rawMtx);
                    rawPipes.erase(handle);
                }

                std::shared_ptr<RawPipe> GetRawPipe(int64_t handle) {
                    if (handle <= 0) {
                        return std::shared_ptr<RawPipe>(&internalRaw, [](RawPipe *) {});
                    }
                    std::lock_guard<std::mutex> lock(rawMtx);
                    auto it = rawPipes.find(handle);
                    return (it != rawPipes.end()) ? it->second : nullptr;
                }

                int64_t RawPipeLength(int64_t handle) {
                    std::shared_ptr<RawPipe> pipe = GetRawPipe(handle);
                    if (!pipe) {
                        return 0.0;
                    }
                    std::lock_guard<std::mutex> lock(pipe->mtx);
                    // Each frame is two floats (stereo)
                    return static_cast<double>(pipe->buffer.size() / 2) / static_cast<double>(SampleRate);
                }

                void PushRaw(float left, float right, int64_t handle) {
                    std::shared_ptr<RawPipe> pipe = GetRawPipe(handle);
                    if (!pipe) {
                        return;
                    }
                    std::lock_guard<std::mutex> lock(pipe->mtx);
                    pipe->buffer.push_back(left);
                    pipe->buffer.push_back(right);
                }

                void PushRawBatch(const float *data, int32_t channels, int64_t handle, int64_t frames) {
                    std::shared_ptr<RawPipe> pipe = GetRawPipe(handle);
                    if (!pipe || frames <= 0 || !data) {
                        return;
                    }
                    std::lock_guard<std::mutex> lock(pipe->mtx);
                    for (int64_t i = 0; i < frames; ++i) {
                        float left = data[i * channels];
                        float right = (channels >= 2) ? data[i * channels + 1] : left;
                        pipe->buffer.push_back(left);
                        pipe->buffer.push_back(right);
                    }
                }
            };

            static Mixer g_mixerInstance;

            extern "C" void QbxAudioRenderCallback(float *bufferData, uint32_t frames, void * /*userData*/) {
                if (bufferData && frames > 0) {
                    std::fill(bufferData, bufferData + static_cast<std::size_t>(frames) * 2, 0.0f);
                }
                if (g_mixer && bufferData) {
                    g_mixer->Render(bufferData, frames);
                }
            }

        } // namespace

        // ── Public audio handle API ─────────────────────────────────────────

        int64_t Open(const DString &source, const DString &mode) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            if (source.Length() == 0) {
                return 0;
            }

            if (IsMidiSource(source, mode)) {
                const int64_t handle = AllocateHandle();
                SoundHandle sh;
                sh.isPlaceholder = true;
                g_soundHandles[handle] = std::move(sh);
                return static_cast<int64_t>(handle);
            }

            EnsureAudioDevice();
            EnsureMixerHook();

            const bool fromMemory = ContainsIgnoreCase(std::string_view(mode.Data(), static_cast<std::size_t>(mode.Length())), "memory");

            auto sample = std::make_shared<Sample>();
            std::vector<uint8_t> memoryData;
            std::string fileName;

            bool loaded = false;
            if (fromMemory) {
                const std::string fileType = DetectMemoryFileType(source);
                memoryData.resize(static_cast<std::size_t>(source.Length()));
                if (!memoryData.empty()) {
                    std::memcpy(memoryData.data(), source.Data(), memoryData.size());
                }
                loaded = sample->LoadFromMemory(memoryData.data(), memoryData.size(), fileType.c_str());
            } else {
                fileName = std::string(source.Data(), static_cast<std::size_t>(source.Length()));
                loaded = sample->LoadFromFile(fileName.c_str());
            }

            if (!loaded || sample->IsEmpty()) {
                return 0;
            }

            auto stream = std::make_shared<MusicStream>();
            stream->sample = std::move(sample);

            const int64_t handle = AllocateHandle();
            SoundHandle &sh = g_soundHandles[handle];
            sh.kind = SoundKind::Music;
            sh.music = stream;
            sh.fileName = std::move(fileName);
            sh.memoryData = std::move(memoryData);
            sh.mode = std::string(mode.Data(), static_cast<std::size_t>(mode.Length()));
            sh.volume = 1.0f;
            sh.pan = 0.0f;

            g_mixerInstance.AddMusic(stream);
            return static_cast<int64_t>(handle);
        }

        int64_t Copy(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.isPlaceholder) {
                return 0;
            }
            const SoundHandle &src = it->second;

            if (src.kind == SoundKind::Music && src.music && src.music->sample) {
                auto stream = std::make_shared<MusicStream>();
                stream->sample = src.music->sample;

                const int64_t newHandle = AllocateHandle();
                SoundHandle &sh = g_soundHandles[newHandle];
                sh.kind = SoundKind::Music;
                sh.music = stream;
                sh.fileName = src.fileName;
                sh.memoryData = src.memoryData;
                sh.mode = src.mode;
                sh.volume = src.volume;
                sh.pan = src.pan;

                g_mixerInstance.AddMusic(stream);
                return static_cast<int64_t>(newHandle);
            }

            if (src.kind == SoundKind::Raw) {
                const int32_t newHandle = AllocateHandle();
                SoundHandle sh;
                sh.kind = SoundKind::Raw;
                sh.frames = src.frames;
                sh.channels = src.channels;
                sh.bits = src.bits;
                sh.sampleRate = src.sampleRate;
                sh.data = src.data;
                sh.volume = src.volume;
                sh.pan = src.pan;
                g_soundHandles[newHandle] = std::move(sh);
                return static_cast<int64_t>(newHandle);
            }

            return 0;
        }

        double Len(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end()) {
                return 0.0;
            }
            SoundHandle &sh = it->second;
            if (sh.kind == SoundKind::Music && sh.music) {
                return sh.music->GetLength();
            }
            if (sh.kind == SoundKind::Raw && sh.sampleRate != 0) {
                return static_cast<double>(sh.frames) / static_cast<double>(sh.sampleRate);
            }
            return 0.0;
        }

        double GetPos(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end()) {
                return 0.0;
            }
            SoundHandle &sh = it->second;
            if (sh.kind == SoundKind::Music && sh.music) {
                return sh.music->GetPos();
            }
            return 0.0;
        }

        int64_t New(int64_t frames, int32_t channels, int32_t bits, int64_t sampleRate) {
            if (frames <= 0 || (channels != 1 && channels != 2) || (bits != 8 && bits != 16 && bits != 32)) {
                return 0;
            }

            const int32_t bytesPerSample = bits / 8;
            const uint64_t elementSize = static_cast<uint64_t>(channels) * static_cast<uint64_t>(bytesPerSample);
            const uint64_t totalBytes = elementSize * static_cast<uint64_t>(frames);
            if (totalBytes > static_cast<uint64_t>(std::numeric_limits<std::size_t>::max())) {
                return 0;
            }

            const uint32_t rate = sampleRate > 0 ? static_cast<uint32_t>(sampleRate) : DeviceSampleRate;

            std::lock_guard<std::mutex> lock(g_handlesMutex);
            SoundHandle sh;
            sh.kind = SoundKind::Raw;
            sh.frames = static_cast<uint32_t>(frames);
            sh.channels = channels;
            sh.bits = bits;
            sh.sampleRate = rate;
            sh.data.resize(static_cast<std::size_t>(totalBytes), 0);

            const int64_t handle = AllocateHandle();
            g_soundHandles[handle] = std::move(sh);
            return static_cast<int64_t>(handle);
        }

        type_mem_block MemSound(int64_t handle, int32_t targetChannel) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            type_mem_block mb{};
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Raw) {
                return mb;
            }
            if (targetChannel != 0 && targetChannel != 1) {
                return mb;
            }
            (void)targetChannel;

            const SoundHandle &sh = it->second;
            const int32_t bytesPerSample = sh.bits / 8;
            const int64_t elementSize = static_cast<int64_t>(sh.channels) * static_cast<int64_t>(bytesPerSample);
            mb.offset = reinterpret_cast<intptr_t>(sh.data.data());
            mb.size = static_cast<int64_t>(sh.data.size());
            mb.type = SoundTypeFromBits(sh.bits);
            mb.elementsize = elementSize;
            mb.image = 0;
            mb.sound = handle;
            return mb;
        }

        void Close(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end()) {
                return;
            }
            if (it->second.kind == SoundKind::Music && it->second.music) {
                g_mixerInstance.RemoveMusic(it->second.music);
            }
            g_soundHandles.erase(it);
        }

        void LoadMidiSoundBank(const DString &bank, const DString &options) {
            (void)bank;
            (void)options;
        }

        int64_t OpenRaw() {
            EnsureAudioDevice();
            EnsureMixerHook();
            return g_mixerInstance.OpenRawPipe();
        }

        int64_t Rate() {
            return static_cast<int64_t>(DeviceSampleRate);
        }

        // ── Music playback control ───────────────────────────────────────────

        void Play(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            SoundHandle &sh = it->second;
            std::shared_ptr<MusicStream> stream = sh.music;
            stream->paused.store(false);
            stream->looping.store(false);
            stream->framePosition.store(0.0);
            stream->playing.store(true);
            if (sh.limitSeconds > 0.0) {
                stream->limitEnd.store(sh.limitSeconds);
            } else {
                stream->limitEnd.store(0.0);
            }
            sh.playing = true;
            sh.paused = false;
        }

        void Loop(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            SoundHandle &sh = it->second;
            std::shared_ptr<MusicStream> stream = sh.music;
            stream->paused.store(false);
            stream->looping.store(true);
            stream->framePosition.store(0.0);
            stream->playing.store(true);
            if (sh.limitSeconds > 0.0) {
                stream->limitEnd.store(sh.limitSeconds);
            } else {
                stream->limitEnd.store(0.0);
            }
            sh.playing = true;
            sh.paused = false;
        }

        void Stop(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            SoundHandle &sh = it->second;
            std::shared_ptr<MusicStream> stream = sh.music;
            stream->playing.store(false);
            stream->paused.store(false);
            stream->framePosition.store(0.0);
            stream->limitEnd.store(0.0);
            sh.playing = false;
            sh.paused = false;
            sh.limitEnd = 0.0;
        }

        void Pause(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            SoundHandle &sh = it->second;
            std::shared_ptr<MusicStream> stream = sh.music;
            if (sh.playing && !sh.paused) {
                stream->paused.store(true);
                stream->playing.store(false);
                sh.paused = true;
                sh.playing = false;
            }
        }

        QBBool IsPlaying(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return QBFalse;
            }
            return ToQBBool(it->second.music->playing.load());
        }

        QBBool IsPaused(int64_t handle) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end()) {
                return QBFalse;
            }
            return ToQBBool(it->second.paused);
        }

        void SetPos(int64_t handle, double seconds) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            const double frames = seconds * static_cast<double>(DeviceSampleRate);
            it->second.music->framePosition.store(frames < 0.0 ? 0.0 : frames);
        }

        void SetLimit(int64_t handle, double seconds) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            SoundHandle &sh = it->second;
            sh.limitSeconds = seconds;
            if (sh.playing && !sh.paused && seconds > 0.0) {
                sh.music->limitEnd.store(seconds);
            } else if (seconds <= 0.0) {
                sh.music->limitEnd.store(0.0);
            }
        }

        void SetVolume(int64_t handle, float volume) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            volume = std::clamp(volume, 0.0f, 1.0f);
            it->second.volume = volume;
            it->second.music->volume.store(volume);
        }

        void SetBalance(int64_t handle, float x, float y, float z, int32_t channel) {
            (void)y;
            (void)z;
            (void)channel;
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            x = std::clamp(x, -1.0f, 1.0f);
            it->second.pan = x;
            it->second.music->pan.store(x);
        }

        void PlayCopy(int64_t handle, float volume, float x, float y, float z) {
            int64_t copy = Copy(handle);
            if (copy <= 0) {
                return;
            }
            if (volume < 0.0f) {
                volume = 1.0f;
            }
            SetVolume(static_cast<int64_t>(copy), volume);
            SetBalance(static_cast<int64_t>(copy), x, y, z, 0);
            Play(static_cast<int64_t>(copy));
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(static_cast<int64_t>(copy));
            if (it != g_soundHandles.end()) {
                it->second.autoKill = true;
            }
        }

        void PlayFile(const DString &fileName, int32_t sync, float volume) {
            (void)sync;
            int64_t handle = Open(fileName);
            if (handle <= 0) {
                return;
            }
            SetVolume(static_cast<int64_t>(handle), volume < 0.0f ? 1.0f : volume);
            Play(static_cast<int64_t>(handle));
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(static_cast<int64_t>(handle));
            if (it != g_soundHandles.end()) {
                it->second.autoKill = true;
            }
        }

        // ── Raw audio streaming ────────────────────────────────────────────

        double RawLen(int64_t handle) {
            return static_cast<double>(g_mixerInstance.RawPipeLength(handle));
        }

        void Raw(float left, float right, int64_t handle) {
            EnsureAudioDevice();
            EnsureMixerHook();
            g_mixerInstance.PushRaw(left, right, handle);
        }

        void RawBatch(const void *data, int32_t channels, int64_t handle, int64_t frames) {
            EnsureAudioDevice();
            EnsureMixerHook();
            if (!data || frames <= 0) {
                return;
            }
            g_mixerInstance.PushRawBatch(static_cast<const float *>(data), channels, handle, frames);
        }

        void RawDone(int64_t handle) {
            (void)handle;
        }

        // ── PSG (SOUND / PLAY) ─────────────────────────────────────────────

        void Sound(float frequency, float duration, float volume, float pan, int32_t waveform, float waveformParam, int32_t voice) {
            EnsureAudioDevice();
            EnsureMixerHook();
            if (voice < 0 || voice >= 4) {
                voice = 0;
            }
            Mixer::Voice &v = g_mixerInstance.voices[static_cast<std::size_t>(voice)];

            {
                std::lock_guard<std::mutex> lock(v.mtx);
                if (volume >= 0.0f) {
                    v.volume = std::clamp(static_cast<int32_t>(volume * 100.0f), 0, 100);
                }
                if (!std::isnan(pan)) {
                    v.pan = std::clamp(static_cast<int32_t>((pan + 1.0f) * 50.0f), 0, 100);
                }
                if (waveform >= 0) {
                    v.waveform = std::clamp(waveform, 1, 10);
                }
                if (waveformParam >= 0.0f) {
                    v.waveformParam = waveformParam;
                }
            }

            if (duration > 0.0f) {
                const double seconds = duration / TimerTicksPerSecond;
                const int32_t samples = static_cast<int32_t>(seconds * Mixer::SampleRate);

                PsgEvent ev;
                ev.samples = samples;
                if (frequency > 0.0f && frequency < 20000.0f) {
                    ev.type = PsgEvent::Type::Note;
                    ev.frequency = frequency;
                    {
                        std::lock_guard<std::mutex> lock(v.mtx);
                        ev.volume = v.volume / 100.0f;
                        ev.pan = (v.pan - 50) / 50.0f;
                        ev.waveform = v.waveform;
                        ev.waveformParam = v.waveformParam;
                    }
                } else {
                    ev.type = PsgEvent::Type::Rest;
                }

                {
                    std::lock_guard<std::mutex> lock(v.mtx);
                    v.queue.push(ev);
                }

                if (!g_mixerInstance.backgroundMusic.load()) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int64_t>(seconds * 1000.0)));
                }
            }
        }

        void SetSoundWait(bool wait) {
            g_mixerInstance.soundWait.store(wait);
        }

        void Play(const DString &mml1, const DString &mml2, const DString &mml3, const DString &mml4) {
            EnsureAudioDevice();
            EnsureMixerHook();
            const DString *strings[4] = {&mml1, &mml2, &mml3, &mml4};
            double maxSeconds = 0.0;
            for (int i = 0; i < 4; ++i) {
                if (strings[i]->Length() == 0) {
                    continue;
                }
                Mixer::Voice &voice = g_mixerInstance.voices[static_cast<std::size_t>(i)];
                std::vector<PsgEvent> events;
                double seconds = g_mixerInstance.ParseMmlString(*strings[i], voice, events);
                {
                    std::lock_guard<std::mutex> lock(voice.mtx);
                    for (auto &ev : events) {
                        voice.queue.push(std::move(ev));
                    }
                }
                if (seconds > maxSeconds) {
                    maxSeconds = seconds;
                }
            }
            if (!g_mixerInstance.backgroundMusic.load() && maxSeconds > 0.0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int64_t>(maxSeconds * 1000.0)));
            }
        }

        double PlayRemaining(int32_t voice) {
            if (voice < 0 || voice >= 4) {
                voice = 0;
            }
            Mixer::Voice &v = g_mixerInstance.voices[static_cast<std::size_t>(voice)];
            std::lock_guard<std::mutex> lock(v.mtx);
            int32_t remaining = v.samplesRemaining;
            std::queue<PsgEvent> temp = v.queue;
            while (!temp.empty()) {
                remaining += temp.front().samples;
                temp.pop();
            }
            return static_cast<double>(remaining) / static_cast<double>(Mixer::SampleRate);
        }

        void Wave(int32_t voice, const void *data, int64_t frames) {
            (void)voice;
            (void)data;
            (void)frames;
        }

        // ── Per-frame update ─────────────────────────────────────────────────

        void Update() {
            static auto lastUpdate = std::chrono::steady_clock::now();
            const auto now = std::chrono::steady_clock::now();
            const double elapsed = std::chrono::duration<double>(now - lastUpdate).count();
            lastUpdate = now;

            const bool backendReady = IsAudioDeviceReady();

            std::lock_guard<std::mutex> lock(g_handlesMutex);
            std::vector<int64_t> toErase;
            for (auto &entry : g_soundHandles) {
                SoundHandle &sh = entry.second;
                if (sh.kind == SoundKind::Music && sh.music) {
                    std::shared_ptr<MusicStream> stream = sh.music;

                    // When no audio device is available, advance position from the main loop
                    // so time queries still behave roughly correctly.
                    if (!backendReady && stream->playing.load() && !stream->paused.load()) {
                        double pos = stream->framePosition.load() + elapsed * DeviceSampleRate;
                        const double lengthFrames = stream->GetLength() * DeviceSampleRate;
                        const double limit = stream->limitEnd.load() * DeviceSampleRate;
                        if (limit > 0.0 && pos >= limit) {
                            pos = limit;
                            stream->playing.store(false);
                            sh.playing = false;
                        } else if (lengthFrames > 0.0 && pos >= lengthFrames) {
                            if (stream->looping.load()) {
                                pos = std::fmod(pos, lengthFrames);
                            } else {
                                pos = lengthFrames;
                                stream->playing.store(false);
                                sh.playing = false;
                            }
                        }
                        stream->framePosition.store(pos);
                    }

                    if (sh.autoKill && !stream->playing.load()) {
                        g_mixerInstance.RemoveMusic(stream);
                        sh.kind = SoundKind::None;
                        toErase.push_back(entry.first);
                    }
                }
            }
            for (int64_t h : toErase) {
                g_soundHandles.erase(h);
            }
        }

    } // namespace Audio
} // namespace QBX
