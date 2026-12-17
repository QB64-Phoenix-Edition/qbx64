// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_audio.hpp"
#include "memory/qbx_memory.hpp"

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
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <mutex>
#include <queue>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#if defined(__clang__) || defined(__GNUC__)
#    pragma GCC diagnostic push
#    pragma GCC diagnostic ignored "-Wunused-function"
#    pragma GCC diagnostic ignored "-Wunused-parameter"
#    pragma GCC diagnostic ignored "-Wsign-compare"
#    pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#    pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#    ifdef __clang__
#        pragma clang diagnostic ignored "-Wcast-function-type"
#        pragma clang diagnostic ignored "-Wnull-pointer-subtraction"
#    endif
#endif

extern "C" {
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
}

#define TSF_STATIC
#define TSF_IMPLEMENTATION
#include "tsf.h"

#define TML_STATIC
#define TML_IMPLEMENTATION
#include "tml.h"

#if defined(__clang__) || defined(__GNUC__)
#    pragma GCC diagnostic pop
#endif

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

            struct MidiSequence {
                tml_message *messages = nullptr;
                uint32_t lengthMs = 0;

                ~MidiSequence() {
                    if (messages) {
                        tml_free(messages);
                        messages = nullptr;
                    }
                }
            };

            struct MusicStream {
                std::shared_ptr<Sample> sample;
                std::shared_ptr<MidiSequence> midi;
                std::mutex midiMtx;
                tsf *midiSynth = nullptr;
                tml_message *midiCursor = nullptr;
                double midiTimeMs = 0.0;

                std::atomic<bool> playing{false};
                std::atomic<bool> paused{false};
                std::atomic<bool> looping{false};
                std::atomic<float> volume{1.0f};
                std::atomic<float> pan{0.0f};
                std::atomic<float> leftBalance{1.0f};
                std::atomic<float> rightBalance{1.0f};
                std::atomic<double> framePosition{0.0};
                std::atomic<double> limitEnd{0.0};

                ~MusicStream() {
                    std::lock_guard<std::mutex> lock(midiMtx);
                    if (midiSynth) {
                        tsf_close(midiSynth);
                        midiSynth = nullptr;
                    }
                }

                void ApplyMidiMessageLocked(const tml_message *msg, bool applyNotes) {
                    if (!midiSynth || !msg) {
                        return;
                    }
                    const int ch = static_cast<int>(msg->channel);
                    switch (msg->type) {
                    case TML_PROGRAM_CHANGE:
                        tsf_channel_set_presetnumber(midiSynth, ch, static_cast<int>(msg->program), (ch == 9) ? 1 : 0);
                        break;
                    case TML_CONTROL_CHANGE:
                        tsf_channel_midi_control(midiSynth, ch, static_cast<int>(msg->control), static_cast<int>(msg->control_value));
                        break;
                    case TML_PITCH_BEND:
                        tsf_channel_set_pitchwheel(midiSynth, ch, static_cast<int>(msg->pitch_bend));
                        break;
                    case TML_NOTE_ON:
                        if (applyNotes) {
                            if (msg->velocity > 0) {
                                tsf_channel_note_on(midiSynth, ch, static_cast<int>(msg->key), static_cast<float>(msg->velocity) / 127.0f);
                            } else {
                                tsf_channel_note_off(midiSynth, ch, static_cast<int>(msg->key));
                            }
                        }
                        break;
                    case TML_NOTE_OFF:
                        if (applyNotes) {
                            tsf_channel_note_off(midiSynth, ch, static_cast<int>(msg->key));
                        }
                        break;
                    default:
                        break;
                    }
                }

                void InitDefaultMidiChannelsLocked() {
                    if (!midiSynth) {
                        return;
                    }
                    for (int ch = 0; ch < 16; ++ch) {
                        tsf_channel_set_presetnumber(midiSynth, ch, 0, (ch == 9) ? 1 : 0);
                    }
                }

                void SeekMidiLocked(double seconds) {
                    if (!midiSynth || !midi) {
                        return;
                    }
                    const double targetMs = std::max(0.0, seconds * 1000.0);
                    tsf_reset(midiSynth);
                    InitDefaultMidiChannelsLocked();
                    tml_message *msg = midi->messages;
                    while (msg && static_cast<double>(msg->time) < targetMs) {
                        ApplyMidiMessageLocked(msg, false);
                        msg = msg->next;
                    }
                    midiCursor = msg;
                    midiTimeMs = targetMs;
                }

                double GetLength() const {
                    if (sample) {
                        return sample->Duration();
                    }
                    if (midi) {
                        return static_cast<double>(midi->lengthMs) / 1000.0;
                    }
                    return 0.0;
                }

                double GetPos() const {
                    return framePosition.load() / static_cast<double>(DeviceSampleRate);
                }
            };

            std::mutex g_sfMutex;
            tsf *g_activeSoundFont = nullptr;
            bool g_soundBankInvalid = false;

            std::filesystem::path Utf8ToPath(const std::string &pathStr) {
                std::u8string u8;
                u8.reserve(pathStr.size());
                for (unsigned char ch : pathStr) {
                    u8.push_back(static_cast<char8_t>(ch));
                }
                return std::filesystem::path(u8);
            }

            bool ReadBinaryFile(const std::string &pathStr, std::vector<uint8_t> &out) {
                std::error_code ec;
                const std::filesystem::path p = Utf8ToPath(pathStr);
                std::ifstream ifs(p, std::ios::binary | std::ios::ate);
                if (!ifs.is_open()) {
                    return false;
                }
                const std::streamoff sz = ifs.tellg();
                if (sz <= 0 || static_cast<uint64_t>(sz) > static_cast<uint64_t>(std::numeric_limits<int>::max())) {
                    return false;
                }
                ifs.seekg(0, std::ios::beg);
                out.resize(static_cast<std::size_t>(sz));
                return static_cast<bool>(ifs.read(reinterpret_cast<char *>(out.data()), sz));
            }

            // Generates a compact valid General MIDI SoundFont2 (RIFF sfbk) in memory
            // so MIDI files play cleanly out-of-the-box without external SF2 assets.
            std::vector<uint8_t> BuildDefaultSoundFontBytes() {
                std::vector<uint8_t> buf;
                auto writeU16 = [&](uint16_t v) {
                    buf.push_back(static_cast<uint8_t>(v & 0xFF));
                    buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
                };
                auto writeI16 = [&](int16_t v) { writeU16(static_cast<uint16_t>(v)); };
                auto writeU32 = [&](uint32_t v) {
                    buf.push_back(static_cast<uint8_t>(v & 0xFF));
                    buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
                    buf.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
                    buf.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
                };
                auto writeFourCC = [&](const char tag[4]) { buf.insert(buf.end(), tag, tag + 4); };
                auto writeName20 = [&](const char *name) {
                    char tmp[20]{};
                    for (int i = 0; i < 19 && name[i] != '\0'; ++i) {
                        tmp[i] = name[i];
                    }
                    buf.insert(buf.end(), tmp, tmp + 20);
                };
                auto patchSize = [&](std::size_t sizeOffset) {
                    const uint32_t sz = static_cast<uint32_t>(buf.size() - sizeOffset - 4);
                    buf[sizeOffset] = static_cast<uint8_t>(sz & 0xFF);
                    buf[sizeOffset + 1] = static_cast<uint8_t>((sz >> 8) & 0xFF);
                    buf[sizeOffset + 2] = static_cast<uint8_t>((sz >> 16) & 0xFF);
                    buf[sizeOffset + 3] = static_cast<uint8_t>((sz >> 24) & 0xFF);
                };

                writeFourCC("RIFF");
                const std::size_t riffSizeOff = buf.size();
                writeU32(0);
                writeFourCC("sfbk");

                // INFO LIST
                writeFourCC("LIST");
                const std::size_t infoListOff = buf.size();
                writeU32(0);
                writeFourCC("INFO");
                writeFourCC("ifil");
                writeU32(4);
                writeU16(2);
                writeU16(1);
                writeFourCC("isng");
                writeU32(8);
                buf.insert(buf.end(), {'E', 'M', 'U', '8', '0', '0', '0', '\0'});
                writeFourCC("INAM");
                writeU32(16);
                buf.insert(buf.end(), {'Q', 'B', 'X', '6', '4', ' ', 'D', 'e', 'f', 'a', 'u', 'l', 't', 'G', 'M', '\0'});
                patchSize(infoListOff);

                // sdta LIST: 4 waveforms (0..99, 100..199, 200..299, 300..2347)
                writeFourCC("LIST");
                const std::size_t sdtaListOff = buf.size();
                writeU32(0);
                writeFourCC("sdta");
                writeFourCC("smpl");
                const std::size_t smplSizeOff = buf.size();
                writeU32(0);
                constexpr double twoPi = 6.28318530717958647692;
                // Sample 0: warm piano-like tone (fundamental + 2nd + 3rd harmonics)
                for (int i = 0; i < 100; ++i) {
                    const double t = static_cast<double>(i) / 100.0;
                    const double s = 0.72 * std::sin(twoPi * t) + 0.20 * std::sin(twoPi * 2.0 * t) + 0.08 * std::sin(twoPi * 3.0 * t);
                    writeI16(static_cast<int16_t>(std::clamp(s, -1.0, 1.0) * 28000.0));
                }
                // Sample 1: organ / reed (odd + even drawbars)
                for (int i = 0; i < 100; ++i) {
                    const double t = static_cast<double>(i) / 100.0;
                    const double s =
                        0.55 * std::sin(twoPi * t) + 0.25 * std::sin(twoPi * 2.0 * t) + 0.15 * std::sin(twoPi * 3.0 * t) + 0.05 * std::sin(twoPi * 4.0 * t);
                    writeI16(static_cast<int16_t>(std::clamp(s, -1.0, 1.0) * 26000.0));
                }
                // Sample 2: band-limited sawtooth for strings/brass/lead
                for (int i = 0; i < 100; ++i) {
                    const double t = static_cast<double>(i) / 100.0;
                    double s = 0.0;
                    for (int h = 1; h <= 6; ++h) {
                        s += std::sin(twoPi * static_cast<double>(h) * t) / static_cast<double>(h);
                    }
                    writeI16(static_cast<int16_t>(std::clamp(s * 0.62, -1.0, 1.0) * 26000.0));
                }
                // Sample 3: shaped drum burst (exponentially decaying body + filtered noise)
                uint32_t lfsr = 0xACE1u;
                for (int i = 0; i < 2048; ++i) {
                    lfsr = (lfsr * 1664525u) + 1013904223u;
                    const double noise = (static_cast<double>(lfsr >> 16) / 32768.0) - 1.0;
                    const double body = std::sin(twoPi * (140.0 * static_cast<double>(i) / 22050.0));
                    const double env = std::exp(-static_cast<double>(i) / 480.0);
                    const double s = env * (0.45 * body + 0.55 * noise);
                    writeI16(static_cast<int16_t>(std::clamp(s, -1.0, 1.0) * 28000.0));
                }
                patchSize(smplSizeOff);
                patchSize(sdtaListOff);

                // pdta LIST
                writeFourCC("LIST");
                const std::size_t pdtaListOff = buf.size();
                writeU32(0);
                writeFourCC("pdta");

                // 128 GM bank-0 presets + 1 GM bank-128 percussion preset + sentinel = 130
                auto instForProgram = [](int p) -> uint16_t {
                    if (p >= 16 && p <= 23) {
                        return 1; // Organ
                    }
                    if ((p >= 40 && p <= 103)) {
                        return 2; // Strings / Brass / Synth / Reed
                    }
                    if (p >= 120) {
                        return 3; // SFX / Percussive
                    }
                    return 0; // Piano / Plucked / Chromatic / Bass
                };

                // phdr (38 bytes per record)
                writeFourCC("phdr");
                writeU32(130u * 38u);
                for (int p = 0; p < 128; ++p) {
                    char name[20];
                    std::snprintf(name, sizeof(name), "GM%03d", p);
                    writeName20(name);
                    writeU16(static_cast<uint16_t>(p));
                    writeU16(0);
                    writeU16(static_cast<uint16_t>(p));
                    writeU32(0);
                    writeU32(0);
                    writeU32(0);
                }
                writeName20("StandardKit");
                writeU16(0);
                writeU16(128);
                writeU16(128);
                writeU32(0);
                writeU32(0);
                writeU32(0);
                writeName20("EOP");
                writeU16(0);
                writeU16(0);
                writeU16(129);
                writeU32(0);
                writeU32(0);
                writeU32(0);

                // pbag (4 bytes per record)
                writeFourCC("pbag");
                writeU32(130u * 4u);
                for (uint16_t i = 0; i < 130; ++i) {
                    writeU16(i);
                    writeU16(0);
                }

                // pmod (10 bytes sentinel)
                writeFourCC("pmod");
                writeU32(10u);
                for (int i = 0; i < 5; ++i) {
                    writeU16(0);
                }

                // pgen (4 bytes per record): GenInstrument (41) LAST per zone
                writeFourCC("pgen");
                writeU32(130u * 4u);
                for (int p = 0; p < 128; ++p) {
                    writeU16(41); // GenInstrument
                    writeU16(instForProgram(p));
                }
                writeU16(41);
                writeU16(3); // Drum kit -> inst 3
                writeU16(0);
                writeU16(0);

                // inst (22 bytes per record: 4 instruments + EOI sentinel)
                const char *instNames[4] = {"Piano", "Organ", "Saw", "Drums"};
                // Each inst has 4 generators (SampleModes, Decay, Sustain, Release, SampleID -> 5)
                constexpr uint16_t gensPerInst = 5;
                writeFourCC("inst");
                writeU32(5u * 22u);
                for (uint16_t i = 0; i < 4; ++i) {
                    writeName20(instNames[i]);
                    writeU16(i);
                }
                writeName20("EOI");
                writeU16(4);

                // ibag (4 bytes per record)
                writeFourCC("ibag");
                writeU32(5u * 4u);
                for (uint16_t i = 0; i < 5; ++i) {
                    writeU16(static_cast<uint16_t>(i * gensPerInst));
                    writeU16(0);
                }

                // imod (10 bytes sentinel)
                writeFourCC("imod");
                writeU32(10u);
                for (int i = 0; i < 5; ++i) {
                    writeU16(0);
                }

                // igen (4 * 5 + 1 sentinel = 21 records * 4 bytes)
                writeFourCC("igen");
                writeU32((4u * gensPerInst + 1u) * 4u);
                // Inst 0: Plucked / Piano (loop=1, decay=-500 (~0.75s), sustain=350 (35dB drop), release=-1800 (~0.35s))
                writeU16(54);
                writeU16(1);
                writeU16(36);
                writeI16(-500);
                writeU16(37);
                writeI16(350);
                writeU16(38);
                writeI16(-1800);
                writeU16(53);
                writeU16(0);
                // Inst 1: Organ (loop=1, decay=0, sustain=0, release=-3200 (~0.16s))
                writeU16(54);
                writeU16(1);
                writeU16(36);
                writeI16(-3000);
                writeU16(37);
                writeI16(0);
                writeU16(38);
                writeI16(-3200);
                writeU16(53);
                writeU16(1);
                // Inst 2: Strings/Brass (loop=1, decay=-1000, sustain=50, release=-1500)
                writeU16(54);
                writeU16(1);
                writeU16(36);
                writeI16(-1000);
                writeU16(37);
                writeI16(50);
                writeU16(38);
                writeI16(-1500);
                writeU16(53);
                writeU16(2);
                // Inst 3: Drums (loop=0, scaleTuning=56->15 cents/key, decay=-2000, release=-2000)
                writeU16(54);
                writeU16(0);
                writeU16(56);
                writeU16(15);
                writeU16(36);
                writeI16(-2000);
                writeU16(38);
                writeI16(-2000);
                writeU16(53);
                writeU16(3);
                // Sentinel
                writeU16(0);
                writeU16(0);

                // shdr (46 bytes per record: 4 samples + EOS)
                struct SampleDef {
                    const char *name;
                    uint32_t start;
                    uint32_t end;
                    uint32_t loopStart;
                    uint32_t loopEnd;
                    uint32_t rate;
                    uint8_t pitch;
                };

                const SampleDef sdefs[4] = {
                    {"WarmSine", 0, 100, 0, 100, 44000, 69},
                    {"Organ", 100, 200, 100, 200, 44000, 69},
                    {"Saw", 200, 300, 200, 300, 44000, 69},
                    {"DrumNoise", 300, 2348, 300, 2348, 22050, 60},
                };
                writeFourCC("shdr");
                writeU32(5u * 46u);
                for (int i = 0; i < 4; ++i) {
                    writeName20(sdefs[i].name);
                    writeU32(sdefs[i].start);
                    writeU32(sdefs[i].end);
                    writeU32(sdefs[i].loopStart);
                    writeU32(sdefs[i].loopEnd);
                    writeU32(sdefs[i].rate);
                    buf.push_back(sdefs[i].pitch);
                    buf.push_back(0); // pitchCorrection
                    writeU16(0);      // sampleLink
                    writeU16(1);      // monoSample
                }
                writeName20("EOS");
                for (int i = 0; i < 26; ++i) {
                    buf.push_back(0);
                }

                patchSize(pdtaListOff);
                patchSize(riffSizeOff);
                return buf;
            }

            tsf *AcquireSoundFontLocked() {
                if (g_soundBankInvalid) {
                    return nullptr;
                }
                if (!g_activeSoundFont) {
                    const std::vector<uint8_t> sfBytes = BuildDefaultSoundFontBytes();
                    g_activeSoundFont = tsf_load_memory(sfBytes.data(), static_cast<int>(sfBytes.size()));
                }
                return g_activeSoundFont ? tsf_copy(g_activeSoundFont) : nullptr;
            }

            std::shared_ptr<Sample> RenderMidiToSample(const MidiSequence &midi, tsf *synth) {
                if (!synth || !midi.messages) {
                    return nullptr;
                }
                // Cap offline PCM expansion to 15 minutes at 44100 Hz to stay bounded.
                const double durSec = std::clamp(static_cast<double>(midi.lengthMs) / 1000.0, 0.0, 900.0);
                const uint32_t totalFrames = std::max<uint32_t>(1, static_cast<uint32_t>(std::ceil(durSec * DeviceSampleRate)));

                tsf *clone = nullptr;
                {
                    std::lock_guard<std::mutex> lock(g_sfMutex);
                    clone = tsf_copy(synth);
                }
                if (!clone) {
                    return nullptr;
                }
                tsf_reset(clone);
                tsf_set_output(clone, TSF_STEREO_INTERLEAVED, static_cast<int>(DeviceSampleRate), 0.0f);
                tsf_set_max_voices(clone, 256);
                for (int ch = 0; ch < 16; ++ch) {
                    tsf_channel_set_presetnumber(clone, ch, 0, (ch == 9) ? 1 : 0);
                }

                auto sample = std::make_shared<Sample>();
                sample->sampleRate = DeviceSampleRate;
                sample->channels = 2;
                sample->data.resize(static_cast<std::size_t>(totalFrames) * 2);

                tml_message *msg = midi.messages;
                double timeMs = 0.0;
                uint32_t rendered = 0;
                constexpr uint32_t blockSize = 64;
                while (rendered < totalFrames) {
                    const uint32_t chunk = std::min(blockSize, totalFrames - rendered);
                    timeMs += (static_cast<double>(chunk) * 1000.0) / static_cast<double>(DeviceSampleRate);
                    while (msg && static_cast<double>(msg->time) <= timeMs) {
                        const int ch = static_cast<int>(msg->channel);
                        switch (msg->type) {
                        case TML_PROGRAM_CHANGE:
                            tsf_channel_set_presetnumber(clone, ch, static_cast<int>(msg->program), (ch == 9) ? 1 : 0);
                            break;
                        case TML_CONTROL_CHANGE:
                            tsf_channel_midi_control(clone, ch, static_cast<int>(msg->control), static_cast<int>(msg->control_value));
                            break;
                        case TML_PITCH_BEND:
                            tsf_channel_set_pitchwheel(clone, ch, static_cast<int>(msg->pitch_bend));
                            break;
                        case TML_NOTE_ON:
                            if (msg->velocity > 0) {
                                tsf_channel_note_on(clone, ch, static_cast<int>(msg->key), static_cast<float>(msg->velocity) / 127.0f);
                            } else {
                                tsf_channel_note_off(clone, ch, static_cast<int>(msg->key));
                            }
                            break;
                        case TML_NOTE_OFF:
                            tsf_channel_note_off(clone, ch, static_cast<int>(msg->key));
                            break;
                        default:
                            break;
                        }
                        msg = msg->next;
                    }
                    tsf_render_float(clone, sample->data.data() + static_cast<std::size_t>(rendered) * 2, static_cast<int>(chunk), 0);
                    rendered += chunk;
                }
                tsf_close(clone);
                return sample;
            }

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
                    std::vector<float> customWave;

                    Voice() {
                        customWave.resize(256);
                        for (int i = 0; i < 256; ++i) {
                            customWave[static_cast<std::size_t>(i)] = std::sin(2.0f * Pi * static_cast<float>(i) / 256.0f);
                        }
                    }
                };

                struct RawPipe {
                    std::mutex mtx;
                    std::deque<float> buffer;
                    bool active = true;
                    bool flushed = false;
                };

                std::array<Voice, 4> voices;
                std::mutex rawMtx;
                std::unordered_map<int64_t, std::shared_ptr<RawPipe>> rawPipes;
                RawPipe internalRaw;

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

                float WaveformValue(int32_t waveform, double phase, float param, float &noiseState, const std::vector<float> &customWave) {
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
                    case 10: { // custom waveform defined via _WAVE
                        const std::size_t count = customWave.size();
                        if (count < 2) {
                            return static_cast<float>(std::sin(phase));
                        }
                        const double normPhase = phase / (2.0 * static_cast<double>(Pi));
                        const double scaled = (normPhase - std::floor(normPhase)) * static_cast<double>(count);
                        const std::size_t idx0 = static_cast<std::size_t>(scaled) % count;
                        const std::size_t idx1 = (idx0 + 1U) % count;
                        const float frac = static_cast<float>(scaled - std::floor(scaled));
                        return customWave[idx0] * (1.0f - frac) + customWave[idx1] * frac;
                    }
                    case 1: // square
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
                                float sample =
                                    WaveformValue(voice.current.waveform, voice.phase, voice.current.waveformParam, voice.noiseState, voice.customWave);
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

                        // Mix active PCM music streams sample-by-sample.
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
                            const float leftGain = vol * stream->leftBalance.load();
                            const float rightGain = vol * stream->rightBalance.load();
                            const std::size_t sampleOffset = static_cast<std::size_t>(index) * sample.channels;
                            const float sL = sample.data[sampleOffset];
                            const float sR = (sample.channels >= 2) ? sample.data[sampleOffset + 1] : sL;
                            left += sL * leftGain;
                            right += sR * rightGain;

                            stream->framePosition.store(pos + 1.0);
                        }

                        buffer[2 * i] += left;
                        buffer[2 * i + 1] += right;
                    }

                    // Mix active streaming MIDI streams in sub-blocks matching tsf's render cadence.
                    std::vector<float> midiScratch;
                    for (auto &stream : activeMusic) {
                        if (!stream || !stream->midi || !stream->playing.load() || stream->paused.load()) {
                            continue;
                        }
                        std::lock_guard<std::mutex> mlock(stream->midiMtx);
                        if (!stream->midiSynth || !stream->playing.load() || stream->paused.load()) {
                            continue;
                        }

                        midiScratch.resize(static_cast<std::size_t>(frames) * 2);
                        const double limitMs = stream->limitEnd.load() * 1000.0;
                        const double lengthMs = static_cast<double>(stream->midi->lengthMs);
                        const double msPerFrame = 1000.0 / static_cast<double>(DeviceSampleRate);

                        uint32_t doneFrames = 0;
                        while (doneFrames < frames && stream->playing.load()) {
                            if (limitMs > 0.0 && stream->midiTimeMs >= limitMs) {
                                stream->playing.store(false);
                                break;
                            }
                            if (lengthMs > 0.0 && stream->midiTimeMs >= lengthMs) {
                                if (stream->looping.load()) {
                                    stream->SeekMidiLocked(0.0);
                                    stream->framePosition.store(0.0);
                                } else {
                                    stream->playing.store(false);
                                    break;
                                }
                            }

                            while (stream->midiCursor && static_cast<double>(stream->midiCursor->time) <= stream->midiTimeMs) {
                                stream->ApplyMidiMessageLocked(stream->midiCursor, true);
                                stream->midiCursor = stream->midiCursor->next;
                            }

                            uint32_t chunk = std::min<uint32_t>(64, frames - doneFrames);
                            if (stream->midiCursor) {
                                const double deltaMs = static_cast<double>(stream->midiCursor->time) - stream->midiTimeMs;
                                if (deltaMs > 0.0) {
                                    const uint32_t untilNext = static_cast<uint32_t>(std::ceil(deltaMs / msPerFrame));
                                    if (untilNext > 0 && untilNext < chunk) {
                                        chunk = untilNext;
                                    }
                                }
                            }
                            if (limitMs > 0.0) {
                                const uint32_t untilLimit = static_cast<uint32_t>(std::max(1.0, std::ceil((limitMs - stream->midiTimeMs) / msPerFrame)));
                                if (untilLimit < chunk) {
                                    chunk = untilLimit;
                                }
                            }

                            tsf_render_float(stream->midiSynth, midiScratch.data(), static_cast<int>(chunk), 0);
                            const float vol = stream->volume.load();
                            const float leftGain = vol * stream->leftBalance.load();
                            const float rightGain = vol * stream->rightBalance.load();
                            for (uint32_t f = 0; f < chunk; ++f) {
                                buffer[2 * (doneFrames + f)] += midiScratch[2 * f] * leftGain;
                                buffer[2 * (doneFrames + f) + 1] += midiScratch[2 * f + 1] * rightGain;
                            }

                            doneFrames += chunk;
                            stream->midiTimeMs += static_cast<double>(chunk) * msPerFrame;
                            stream->framePosition.store((stream->midiTimeMs / 1000.0) * static_cast<double>(DeviceSampleRate));
                        }
                    }
                }

                bool RegisterRawPipe(int64_t handle) {
                    std::lock_guard<std::mutex> lock(rawMtx);
                    rawPipes[handle] = std::make_shared<RawPipe>();
                    return true;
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

                double RawPipeLength(int64_t handle) {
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

            const std::string modeStr(mode.Data(), static_cast<std::size_t>(mode.Length()));
            const bool fromMemory = ContainsIgnoreCase(modeStr, "memory");

            EnsureAudioDevice();
            EnsureMixerHook();

            if (IsMidiSource(source, mode)) {
                std::vector<uint8_t> midiBytes;
                std::string fileName;
                if (fromMemory) {
                    midiBytes.assign(reinterpret_cast<const uint8_t *>(source.Data()),
                                     reinterpret_cast<const uint8_t *>(source.Data()) + static_cast<std::size_t>(source.Length()));
                } else {
                    fileName = std::string(source.Data(), static_cast<std::size_t>(source.Length()));
                    if (!ReadBinaryFile(fileName, midiBytes)) {
                        return 0;
                    }
                }
                if (midiBytes.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
                    return 0;
                }

                tsf *synth = nullptr;
                {
                    std::lock_guard<std::mutex> sfLock(g_sfMutex);
                    synth = AcquireSoundFontLocked();
                }
                if (!synth) {
                    return 0;
                }

                tml_message *messages = tml_load_memory(midiBytes.data(), static_cast<int>(midiBytes.size()));
                if (!messages) {
                    tsf_close(synth);
                    return 0;
                }

                unsigned int timeLengthMs = 0;
                tml_get_info(messages, nullptr, nullptr, nullptr, nullptr, &timeLengthMs);

                auto midiSeq = std::make_shared<MidiSequence>();
                midiSeq->messages = messages;
                midiSeq->lengthMs = timeLengthMs;

                tsf_set_output(synth, TSF_STEREO_INTERLEAVED, static_cast<int>(DeviceSampleRate), 0.0f);
                tsf_set_max_voices(synth, 256);

                auto stream = std::make_shared<MusicStream>();
                stream->midi = std::move(midiSeq);
                stream->midiSynth = synth;
                {
                    std::lock_guard<std::mutex> mlock(stream->midiMtx);
                    stream->SeekMidiLocked(0.0);
                }

                const int64_t handle = AllocateHandle();
                SoundHandle &sh = g_soundHandles[handle];
                sh.kind = SoundKind::Music;
                sh.music = stream;
                sh.fileName = std::move(fileName);
                sh.memoryData = fromMemory ? std::move(midiBytes) : std::vector<uint8_t>{};
                sh.mode = modeStr;
                sh.volume = 1.0f;
                sh.pan = 0.0f;

                g_mixerInstance.AddMusic(stream);
                return handle;
            }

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
            sh.mode = modeStr;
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

            if (src.kind == SoundKind::Music && src.music) {
                if (src.music->sample) {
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
                if (src.music->midi && src.music->midiSynth) {
                    tsf *synthCopy = nullptr;
                    {
                        std::lock_guard<std::mutex> sfLock(g_sfMutex);
                        synthCopy = tsf_copy(src.music->midiSynth);
                    }
                    if (!synthCopy) {
                        return 0;
                    }
                    tsf_set_output(synthCopy, TSF_STEREO_INTERLEAVED, static_cast<int>(DeviceSampleRate), 0.0f);
                    tsf_set_max_voices(synthCopy, 256);

                    auto stream = std::make_shared<MusicStream>();
                    stream->midi = src.music->midi;
                    stream->midiSynth = synthCopy;
                    {
                        std::lock_guard<std::mutex> mlock(stream->midiMtx);
                        stream->SeekMidiLocked(0.0);
                    }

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
                    return newHandle;
                }
            }

            if (src.kind == SoundKind::Raw) {
                const int64_t newHandle = AllocateHandle();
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
            if (it == g_soundHandles.end()) {
                return mb;
            }
            if (it->second.kind == SoundKind::Raw) {
                if (targetChannel != 0 && targetChannel != 1 && !(targetChannel == 2 && it->second.channels == 2)) {
                    return mb;
                }
                const SoundHandle &sh = it->second;
                const int32_t bytesPerSample = sh.bits / 8;
                const int64_t elementSize = static_cast<int64_t>(sh.channels) * static_cast<int64_t>(bytesPerSample);
                mb.offset = reinterpret_cast<intptr_t>(sh.data.data());
                mb.size = static_cast<int64_t>(sh.data.size());
                mb.type = SoundTypeFromBits(sh.bits);
                mb.elementsize = elementSize;
                mb.image = 0;
                mb.sound = handle;
                mb.lifetime = static_cast<uint64_t>(MemBlockState::Active);
                return mb;
            }
            if (it->second.kind == SoundKind::Music && it->second.music) {
                if (targetChannel != 0) {
                    return mb;
                }
                std::shared_ptr<MusicStream> stream = it->second.music;
                if (!stream->sample && stream->midi && stream->midiSynth) {
                    stream->sample = RenderMidiToSample(*stream->midi, stream->midiSynth);
                }
                if (!stream->sample || stream->sample->data.empty()) {
                    return mb;
                }
                const int64_t elementSize = static_cast<int64_t>(stream->sample->channels) * static_cast<int64_t>(sizeof(float));
                mb.offset = reinterpret_cast<intptr_t>(stream->sample->data.data());
                mb.size = static_cast<int64_t>(stream->sample->data.size() * sizeof(float));
                mb.type = SoundTypeFromBits(32);
                mb.elementsize = elementSize;
                mb.image = 0;
                mb.sound = handle;
                mb.lifetime = static_cast<uint64_t>(MemBlockState::Active);
                return mb;
            }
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
            } else if (it->second.kind == SoundKind::RawPipe || it->second.isRawPipe) {
                g_mixerInstance.CloseRawPipe(handle);
            }
            g_soundHandles.erase(it);
        }

        void LoadMidiSoundBank(const DString &bank, const DString &options) {
            std::lock_guard<std::mutex> sfLock(g_sfMutex);
            if (g_activeSoundFont) {
                tsf_close(g_activeSoundFont);
                g_activeSoundFont = nullptr;
            }

            if (bank.Length() == 0) {
                // Empty filename restores the internal default GM SoundFont.
                g_soundBankInvalid = false;
                const std::vector<uint8_t> sfBytes = BuildDefaultSoundFontBytes();
                g_activeSoundFont = tsf_load_memory(sfBytes.data(), static_cast<int>(sfBytes.size()));
                return;
            }

            const std::string optStr(options.Data(), static_cast<std::size_t>(options.Length()));
            const bool fromMemory = ContainsIgnoreCase(optStr, "memory");

            tsf *loaded = nullptr;
            if (fromMemory) {
                if (bank.Length() > 0 && bank.Length() <= std::numeric_limits<int>::max()) {
                    loaded = tsf_load_memory(bank.Data(), static_cast<int>(bank.Length()));
                }
            } else {
                std::vector<uint8_t> bankBytes;
                const std::string pathStr(bank.Data(), static_cast<std::size_t>(bank.Length()));
                if (ReadBinaryFile(pathStr, bankBytes) && !bankBytes.empty()) {
                    loaded = tsf_load_memory(bankBytes.data(), static_cast<int>(bankBytes.size()));
                }
            }

            if (!loaded) {
                // Per QB64-PE spec: missing/corrupt/unsupported banks do not raise immediately,
                // instead subsequent MIDI _SNDOPEN calls fail.
                g_soundBankInvalid = true;
                return;
            }

            g_soundBankInvalid = false;
            g_activeSoundFont = loaded;
        }

        int64_t OpenRaw() {
            EnsureAudioDevice();
            EnsureMixerHook();
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            const int64_t handle = AllocateHandle();
            SoundHandle sh;
            sh.kind = SoundKind::RawPipe;
            sh.isRawPipe = true;
            g_soundHandles[handle] = std::move(sh);
            g_mixerInstance.RegisterRawPipe(handle);
            return handle;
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
            const bool wasPaused = stream->paused.load();
            stream->paused.store(false);
            stream->looping.store(false);
            if (!wasPaused) {
                stream->framePosition.store(0.0);
                if (stream->midi) {
                    std::lock_guard<std::mutex> mlock(stream->midiMtx);
                    stream->SeekMidiLocked(0.0);
                }
            }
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
            const bool wasPaused = stream->paused.load();
            stream->paused.store(false);
            stream->looping.store(true);
            if (!wasPaused) {
                stream->framePosition.store(0.0);
                if (stream->midi) {
                    std::lock_guard<std::mutex> mlock(stream->midiMtx);
                    stream->SeekMidiLocked(0.0);
                }
            }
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
            if (stream->midi) {
                std::lock_guard<std::mutex> mlock(stream->midiMtx);
                stream->SeekMidiLocked(0.0);
            }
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
            if (stream->playing.load() && !stream->paused.load()) {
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
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return QBFalse;
            }
            return ToQBBool(it->second.music->paused.load());
        }

        void SetPos(int64_t handle, double seconds) {
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            const double clampedSec = seconds < 0.0 ? 0.0 : seconds;
            const double frames = clampedSec * static_cast<double>(DeviceSampleRate);
            it->second.music->framePosition.store(frames);
            if (it->second.music->midi) {
                std::lock_guard<std::mutex> mlock(it->second.music->midiMtx);
                it->second.music->SeekMidiLocked(clampedSec);
            }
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
            std::lock_guard<std::mutex> lock(g_handlesMutex);
            auto it = g_soundHandles.find(handle);
            if (it == g_soundHandles.end() || it->second.kind != SoundKind::Music || !it->second.music) {
                return;
            }
            const float dist = std::sqrt(x * x + y * y + z * z);
            float distAtten = 1.0f;
            if (dist > 1.0f) {
                distAtten = (dist >= 1000.0f) ? 0.0f : (1.0f - (dist - 1.0f) / 999.0f);
            }
            const float effPan = std::clamp((dist > 1.0f) ? (x / dist) : x, -1.0f, 1.0f);
            const float leftGain = (effPan <= 0.0f ? 1.0f : (1.0f - effPan)) * distAtten;
            const float rightGain = (effPan >= 0.0f ? 1.0f : (1.0f + effPan)) * distAtten;

            std::shared_ptr<MusicStream> stream = it->second.music;
            it->second.pan = effPan;
            stream->pan.store(effPan);
            if (channel == 1) {
                stream->leftBalance.store(leftGain);
            } else if (channel == 2) {
                stream->rightBalance.store(rightGain);
            } else {
                stream->leftBalance.store(leftGain);
                stream->rightBalance.store(rightGain);
            }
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
            // Historical sync capability flag retained only for QB64-PE API signature compatibility.
            (void)sync;
            int64_t handle = Open(fileName);
            if (handle <= 0) {
                return;
            }
            const float effectiveVolume = (volume < 0.0f || volume > 1.0f) ? 1.0f : volume;
            SetVolume(static_cast<int64_t>(handle), effectiveVolume);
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
            EnsureAudioDevice();
            EnsureMixerHook();
            std::shared_ptr<Mixer::RawPipe> pipe = g_mixerInstance.GetRawPipe(handle);
            if (!pipe) {
                return;
            }
            std::lock_guard<std::mutex> plock(pipe->mtx);
            if ((pipe->buffer.size() % 2) != 0) {
                pipe->buffer.push_back(pipe->buffer.back());
            }
            pipe->flushed = true;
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

        void WaveBlock(int32_t voice, const type_mem_block &block, int64_t frames) {
            if (voice < 0 || voice >= 4 || !block.offset || block.elementsize <= 0) {
                return;
            }
            const int64_t available = block.size / block.elementsize;
            const int64_t count = (frames > 0) ? std::min(frames, available) : available;
            if (count < 2) {
                return;
            }
            const auto access = Memory::AcquireAccess(block, block.offset, count * block.elementsize);
            if (!access) {
                return;
            }

            const uint8_t *base = reinterpret_cast<const uint8_t *>(block.offset);
            const int32_t bits = block.type & 255;
            const bool isFloat = (block.type & 1024) != 0;
            const bool isUnsigned = (block.type & 4096) != 0;

            std::vector<double> raw(static_cast<std::size_t>(count), 0.0);
            double maxAbs = 0.0;
            for (int64_t i = 0; i < count; ++i) {
                const uint8_t *elem = base + i * block.elementsize;
                double val = 0.0;
                if (isFloat) {
                    if (bits == 32) {
                        float f = 0.0f;
                        std::memcpy(&f, elem, sizeof(f));
                        val = static_cast<double>(f);
                    } else if (bits == 64) {
                        double d = 0.0;
                        std::memcpy(&d, elem, sizeof(d));
                        val = d;
                    } else {
                        long double ld = 0.0L;
                        std::memcpy(&ld, elem, sizeof(ld));
                        val = static_cast<double>(ld);
                    }
                } else if (bits == 8) {
                    if (isUnsigned) {
                        val = (static_cast<double>(*elem) - 128.0) / 128.0;
                    } else {
                        val = static_cast<double>(static_cast<int8_t>(*elem)) / 128.0;
                    }
                } else if (bits == 16) {
                    if (isUnsigned) {
                        uint16_t u = 0;
                        std::memcpy(&u, elem, sizeof(u));
                        val = (static_cast<double>(u) - 32768.0);
                    } else {
                        int16_t s = 0;
                        std::memcpy(&s, elem, sizeof(s));
                        val = static_cast<double>(s);
                    }
                } else if (bits == 32) {
                    if (isUnsigned) {
                        uint32_t u = 0;
                        std::memcpy(&u, elem, sizeof(u));
                        val = static_cast<double>(u);
                    } else {
                        int32_t s = 0;
                        std::memcpy(&s, elem, sizeof(s));
                        val = static_cast<double>(s);
                    }
                } else if (bits == 64) {
                    if (isUnsigned) {
                        uint64_t u = 0;
                        std::memcpy(&u, elem, sizeof(u));
                        val = static_cast<double>(u);
                    } else {
                        int64_t s = 0;
                        std::memcpy(&s, elem, sizeof(s));
                        val = static_cast<double>(s);
                    }
                }
                raw[static_cast<std::size_t>(i)] = val;
                maxAbs = std::max(maxAbs, std::abs(val));
            }

            double scale = 1.0;
            if (isFloat) {
                if (maxAbs > 1.001) {
                    scale = (maxAbs <= 128.0) ? (1.0 / 128.0) : (1.0 / maxAbs);
                }
            } else if (bits >= 16) {
                scale = (maxAbs <= 128.0) ? (1.0 / 128.0) : ((bits == 16 && maxAbs <= 32768.0) ? (1.0 / 32768.0) : (1.0 / maxAbs));
            }

            std::vector<float> table(static_cast<std::size_t>(count));
            for (int64_t i = 0; i < count; ++i) {
                table[static_cast<std::size_t>(i)] = std::clamp(static_cast<float>(raw[static_cast<std::size_t>(i)] * scale), -1.0f, 1.0f);
            }

            Mixer::Voice &v = g_mixerInstance.voices[static_cast<std::size_t>(voice)];
            std::lock_guard<std::mutex> lock(v.mtx);
            v.customWave = std::move(table);
        }

        void Wave(int32_t voice, const void *data, int64_t frames) {
            if (!data || frames < 2) {
                return;
            }
            type_mem_block mb{};
            mb.offset = reinterpret_cast<intptr_t>(data);
            mb.size = frames * static_cast<int64_t>(sizeof(float));
            mb.elementsize = static_cast<int64_t>(sizeof(float));
            mb.type = 32 | 1024;
            mb.lifetime = static_cast<uint64_t>(MemBlockState::Active);
            WaveBlock(voice, mb, frames);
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
