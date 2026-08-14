#include "sample.hpp"
#include "flac_decoder.hpp"
#include "mp3_decoder.hpp"
#include "ogg_decoder.hpp"
#include "wav_decoder.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace QBX {
    namespace Audio {

        namespace {

            bool EndsWithIgnoreCase(const char *text, const char *suffix) {
                if (!text || !suffix) {
                    return false;
                }
                const std::size_t textLen = std::strlen(text);
                const std::size_t suffixLen = std::strlen(suffix);
                if (suffixLen > textLen) {
                    return false;
                }
                for (std::size_t i = 0; i < suffixLen; ++i) {
                    if (std::tolower(static_cast<unsigned char>(text[textLen - suffixLen + i])) !=
                        std::tolower(static_cast<unsigned char>(suffix[i]))) {
                        return false;
                    }
                }
                return true;
            }

            bool IsWavHeader(const uint8_t *data, std::size_t size) {
                return size >= 12 &&
                       data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F' &&
                       data[8] == 'W' && data[9] == 'A' && data[10] == 'V' && data[11] == 'E';
            }

            bool IsOggHeader(const uint8_t *data, std::size_t size) {
                return size >= 4 &&
                       data[0] == 'O' && data[1] == 'g' && data[2] == 'g' && data[3] == 'S';
            }

            bool IsFlacHeader(const uint8_t *data, std::size_t size) {
                return size >= 4 &&
                       data[0] == 'f' && data[1] == 'L' && data[2] == 'a' && data[3] == 'C';
            }

            bool IsMp3Header(const uint8_t *data, std::size_t size) {
                if (size < 4) {
                    return false;
                }
                if (data[0] == 'I' && data[1] == 'D' && data[2] == '3') {
                    return true;
                }
                const uint8_t b1 = data[1];
                if (data[0] != 0xFF || (b1 & 0xE0) != 0xE0) {
                    return false;
                }
                const uint8_t version = (b1 >> 3) & 0x3;
                const uint8_t layer = (b1 >> 1) & 0x3;
                const uint8_t byte2 = data[2];
                const uint8_t bitrateIndex = (byte2 >> 4) & 0xF;
                const uint8_t sampleRateIndex = (byte2 >> 2) & 0x3;
                if (version == 0x1 || layer == 0x0 || bitrateIndex == 0x0 || bitrateIndex == 0xF || sampleRateIndex == 0x3) {
                    return false;
                }
                return true;
            }

            const char *DetectFormatFromData(const uint8_t *data, std::size_t size, const char *hint) {
                if (size >= 12 && IsWavHeader(data, size)) {
                    return ".wav";
                }
                if (IsOggHeader(data, size)) {
                    return ".ogg";
                }
                if (IsFlacHeader(data, size)) {
                    return ".flac";
                }
                if (IsMp3Header(data, size)) {
                    return ".mp3";
                }
                return hint ? hint : "";
            }

        } // namespace

        bool Sample::LoadFromFile(const char *path) {
            if (!path || !path[0]) {
                return false;
            }

            const char *ext = std::strrchr(path, '.');
            if (!ext) {
                ext = "";
            }

            if (EndsWithIgnoreCase(ext, ".wav")) {
                return DecodeWav(path, nullptr, 0, sampleRate, channels, data, sampleRate, channels);
            }
            if (EndsWithIgnoreCase(ext, ".mp3")) {
                return DecodeMp3(path, nullptr, 0, sampleRate, channels, data, sampleRate, channels);
            }
            if (EndsWithIgnoreCase(ext, ".ogg")) {
                return DecodeOgg(path, nullptr, 0, sampleRate, channels, data, sampleRate, channels);
            }
            if (EndsWithIgnoreCase(ext, ".flac")) {
                return DecodeFlac(path, nullptr, 0, sampleRate, channels, data, sampleRate, channels);
            }

            return false;
        }

        bool Sample::LoadFromMemory(const uint8_t *data, std::size_t size, const char *hint) {
            if (!data || size == 0) {
                return false;
            }

            const char *format = DetectFormatFromData(data, size, hint);
            if (std::strcmp(format, ".wav") == 0 || EndsWithIgnoreCase(hint, ".wav")) {
                return DecodeWav(nullptr, data, size, sampleRate, channels, this->data, sampleRate, channels);
            }
            if (std::strcmp(format, ".mp3") == 0 || EndsWithIgnoreCase(hint, ".mp3")) {
                return DecodeMp3(nullptr, data, size, sampleRate, channels, this->data, sampleRate, channels);
            }
            if (std::strcmp(format, ".ogg") == 0 || EndsWithIgnoreCase(hint, ".ogg")) {
                return DecodeOgg(nullptr, data, size, sampleRate, channels, this->data, sampleRate, channels);
            }
            if (std::strcmp(format, ".flac") == 0 || EndsWithIgnoreCase(hint, ".flac")) {
                return DecodeFlac(nullptr, data, size, sampleRate, channels, this->data, sampleRate, channels);
            }

            return false;
        }

    } // namespace Audio
} // namespace QBX
