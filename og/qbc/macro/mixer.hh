#include <deque>
#include <map>
#include <cstring> // memcpy
#include <algorithm>

#include <SDL_audio.h>
//#include <SDL_mixer.h>

    static const unsigned PreferredFrequency = 44100;
    static const unsigned PreferredChunkSize = 2048;

    static void AudioCallback(void* udata, Uint8* stream, int len);

    struct AudioLock
    {
        AudioLock()  { SDL_LockAudio();  }
        ~AudioLock() { SDL_UnlockAudio(); }
    };

    class Mixer
    {
    private:
        bool initialized = false;
        int     output_rate;
        Uint16  output_channels;
        Uint16  output_format;
        unsigned num_active_channels;

        struct Channel
        {
            Mixer& mix;
            std::deque<Uint8> data; // Same format as output.

            SDL_AudioCVT convert_input;
            bool mono;
        public:
            Channel(Mixer& m, int num_channels) : mix(m), mono(num_channels==1)
            {
                SDL_BuildAudioCVT(&convert_input,
                    AUDIO_S16SYS,      mono ? 1 : 2,        mix.output_rate,
                    mix.output_format, mix.output_channels, mix.output_rate);
            }
            Channel(const Channel&) = delete;
            Channel(Channel&& b) = default;

            void Feed(const short* ptr, std::size_t num_samples)
            {
                AudioLock lock;
                std::size_t num_bytes_input  = num_samples * (mono ? 1 : 2) * 2;
                std::size_t num_bytes_output = num_samples * mix.output_channels * ((mix.output_format & 0xFF) / 8);

                /*fprintf(stderr, "Feeding to channel %p: %u samples; converting %u->%u\n",
                    this, (unsigned)num_samples,
                    (unsigned)num_bytes_input, (unsigned)num_bytes_output);*/

                std::vector<Uint8> output_buffer( std::max(num_bytes_input, num_bytes_output) );
                std::memcpy(&output_buffer[0], ptr, num_bytes_input);
                convert_input.buf = &output_buffer[0];
                convert_input.len = num_bytes_input;
                SDL_ConvertAudio(&convert_input);

                data.insert(data.end(), output_buffer.begin(), output_buffer.begin() + num_bytes_output);
                SDL_PauseAudio(0);
            }

            void FeedBlank(std::size_t num_bytes_output)
            {
                AudioLock lock;
                //fprintf(stderr, "Feeding to channel %p: %u bytes of blank\n", this, (unsigned)num_bytes_output);
                data.insert(data.end(), num_bytes_output, Uint8(0));
            }

            void MixInto(Uint8* stream, std::size_t length, double volume_factor)
            {
                std::size_t eat = std::min(length, data.size());

                //fprintf(stderr, "Mixing from %p: %u->%u bytes\n", this, (unsigned)data.size(), (unsigned)eat);

                std::vector<Uint8> buffer(eat);
                std::copy(data.begin(), data.begin() + eat, &buffer[0]);

                SDL_MixAudio(stream, &buffer[0], eat, SDL_MIX_MAXVOLUME * volume_factor);

                data.erase(data.begin(), data.begin() + eat);
            }

            std::size_t GetDataSize() const
            {
                AudioLock lock;
                return data.size();
            }
        };
        std::map<std::size_t, Channel> channels;

    public:
        Mixer()
        {
        }
        ~Mixer()
        {
/*
            if(initialized) Mix_CloseAudio();
            Mix_Quit();
*/
        }

        unsigned GetRate()
        {
            AudioLock lock;
            Initialize();
            return output_rate;
        }

        std::size_t GetMonoChannel()  { return GetNewChannel(1); }

        std::size_t GetStereoChannel() { return GetNewChannel(2); }

        void AddSamples(std::size_t channel, const short* data, std::size_t num_samples)
        {
            AudioLock lock;
            auto i = channels.find(channel);
            if(i == channels.end()) [[unlikely]]
                B_ERROR(51); // Internal error

            i->second.Feed(data, num_samples);
        }

        void Fill(Uint8* stream, int length) // SDL audio callback
        {
            AudioLock lock;
            /*fprintf(stderr, "Attempting to fill %d bytes\n", length);*/
            for(auto& c: channels)
                c.second.MixInto(stream, length, 1 / double(channels.size()));
        }

        std::size_t GetMaxQueueBytes() /*const*/
        {
            AudioLock lock;
            std::size_t result = 0;
            for(const auto& c: channels)
                result = std::max(result, c.second.GetDataSize());
            return result;
        }

        double GetMaxQueueSeconds()
        {
            AudioLock lock;
            unsigned bytes_per_sec = output_channels * output_rate * (output_format & 0xFF) / 8;
            return GetMaxQueueBytes() / double(bytes_per_sec);
        }

    private:
        std::size_t GetNewChannel(int num_channels)
        {
            AudioLock lock;
            Initialize();

            std::size_t next_num = 0;
            auto i = channels.rbegin();
            if(i != channels.rend()) next_num = i->first + 1;

            std::pair<std::size_t,Channel> e(next_num, Channel(*this,num_channels));
            auto ip = channels.emplace( std::move(e) );

            std::size_t max_queue_bytes = 0;
            for(const auto& c: channels)
                max_queue_bytes = std::max(max_queue_bytes, c.second.GetDataSize());

            ip.first->second.FeedBlank(max_queue_bytes);

            return next_num;
        }

        void Initialize()
        {
            if(initialized) [[likely]] return;

            initialized = true;

            //SDL_Init(SDL_INIT_AUDIO);

            SDL_AudioSpec wanted, obtained;
            wanted.freq     = PreferredFrequency;
            wanted.format   = AUDIO_S16SYS;
            wanted.channels = 2;
            wanted.samples  = 4096;
            wanted.callback = AudioCallback;
            wanted.userdata = NULL;

            if (SDL_OpenAudio(&wanted, &obtained) < 0)
            {
                std::fprintf(stderr, "Couldn't open audio: %s\n", SDL_GetError());
                B_ERROR(68); // Device unavailable
            }

            output_rate     = obtained.freq;
            output_channels = obtained.channels;
            output_format   = obtained.format;

            std::fprintf(stderr, "Audio is %u x %u\n", output_rate,output_channels);
        }

/*
        void InitializeMusicMixer()
        {
            SDL_Init(SDL_INIT_AUDIO);

            Mix_Init(0); // Add MIX_INIT_MP3 etc. if you need them later

            Mix_OpenAudio(PreferredFrequency, AUDIO_S16SYS, 2, PreferredChunkSize);

            int frequency, format, channels;
            if(Mix_QuerySpec(&frequency, &format, &channels))
            {
                if(frequency != PreferredFrequency)
                {
                    // There's no need to try mixing at a different rate than what
                    // the hardware supports.
                    std::fprintf(stderr, "Mixing audio at %d Hz instead of %d Hz.\n",
                        frequency, PreferredFrequency);

                    Mix_CloseAudio();
                    Mix_OpenAudio(frequency, AUDIO_S16SYS, 2, PreferredChunkSize);
                    sampling_rate = frequency;
                }
            }
        }
*/
    };
    Mixer mixer;

    void AudioCallback(void*, Uint8* stream, int len)
    {
        mixer.Fill(stream, len);
    }
