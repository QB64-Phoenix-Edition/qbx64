#include "macro/mixer.hh"
#include "macro/Blip_Buffer.hh"

    static constexpr unsigned long PITrate = 0x1234DD;

    class SquareWavePlayer
    {
    private:
        Blip_Buffer                       Blip;
        Blip_Synth<blip_high_quality,100> Synth;
        blip_time_t time = 0;
        int amplitude = -1;

        unsigned long running_rate;
        std::size_t sound_channel = std::size_t(-1);
    public:
        SquareWavePlayer(unsigned long rate): running_rate(rate)
        {
            // The longest SOUND that can be processed is 65535 ticks,
            // which equals to about 1 hour.
            // For sake of convenience, we quantize it to about 0.05 seconds.
            Blip.set_sample_rate(mixer.GetRate(), 1000);
            Blip.clock_rate(running_rate);
            Synth.output(&Blip);
            Synth.volume(100);
        }

        void SetVolume(int n) // range: 0..100. Default: 100
        {
            Synth.volume(n);
        }

        void FlushAudio()
        {
            long count = Blip.samples_avail();
            if(count <= 0) [[likely]] return;

            std::vector<blip_sample_t> Audio(count);
            Blip.read_samples(&Audio[0], count);

            mixer.AddSamples(GetMixerHandle(), &Audio[0], Audio.size());;
        }

        void Generate(int freq, int duration) // Duration in PIT ticks: running_rate ticks per second. 0=generate pause.
        {
            int wave_length = duration;
            if(freq)
            {
                wave_length = running_rate / freq;
            }
            /*fprintf(stderr, "Frequency is %d Hz; wave_length is %d. Duration = %d ticks\n",
                freq, wave_length, duration); fflush(stderr);*/

            blip_time_t flush_time = time + running_rate/8;
            blip_time_t end_time   = time + duration;
            int wlhalf = wave_length/2;
            while(time < end_time)
            {
                Synth.update(time, amplitude);

                if(time >= flush_time) [[unlikely]]
                {
                    Blip.end_frame(time);
                    end_time -= time;
                    time = 0;
                    flush_time = time + running_rate/8;
                    FlushAudio();
                }

                time += wlhalf;

                wlhalf = wave_length - wlhalf;
                amplitude = -amplitude;
            }

            Blip.end_frame(end_time);
            time -= end_time;

            FlushAudio();
        }

        std::size_t GetMixerHandle()
        {
            if(sound_channel == std::size_t(-1)) [[unlikely]]
                sound_channel = mixer.GetMonoChannel();

            return sound_channel;
        }
    };
