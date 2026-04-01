#include <cmath>
#include <memory>
#include <chrono>
#include <thread>

#include "macro/mixer.hh"
#include "macro/dbopl.hh"

    void AdlibMonoAudio(Bitu,Bit32s*);
    void AdlibStereoAudio(Bitu,Bit32s*);
    class AdlibEmulator
    {
    private:
        DBOPL::Handler opl;
        std::size_t sound_channel = std::size_t(-1);
        Bit32u oplregno=0;
        unsigned char oplretval=0;
        std::unique_ptr<std::thread> synthesizer;

    private:
        void Initialize()
        {
            if(sound_channel == std::size_t(-1)) [[unlikely]]
            {
                sound_channel = mixer.GetStereoChannel();
                opl.Init(mixer.GetRate());

                Activate();
            }
        }

        void Activate()
        {
            if(synthesizer) return;
            synthesizer.reset( new std::thread( [this]()
            {
                //std::high_resolution_clock timer;
                std::chrono::high_resolution_clock timer; // For some reason this is in such namespace in GCC.
                //std::system_clock timer;

                long double carry = 0;

                auto previous = timer.now();
                for(;;)
                {
                    std::this_thread::sleep_for(std::milliseconds(10)); // run 100 times in second

                    auto current = timer.now();
                    auto elapsed = current - previous;
                    auto seconds = elapsed.count() * decltype(elapsed)::period::num
                                     / (long double)(decltype(elapsed)::period::den);
                    long double samples = seconds * mixer.GetRate() + carry;
                    std::size_t num_samples = samples;
                    carry    = samples - num_samples;
                    previous = std::move(current);

                    while(num_samples > 0)
                    {
                        std::size_t n_generated = num_samples;
                        if(n_generated > 512) n_generated = 512; // dbopl limit
                        //fprintf(stderr, "Generates %u adlib samples\n", (unsigned)n_generated);
                        opl.Generate(AdlibMonoAudio, AdlibStereoAudio, n_generated);
                        num_samples -= n_generated;
                    }
                }
            }));
        }
        void Deactivate()
        {
            synthesizer.reset( nullptr );
        }
    public:
        std::size_t GetChannel()  const
        {
            return sound_channel;
        }

        unsigned char Input(unsigned char)
        {
            return oplretval;
        }

        void Output(unsigned char index, unsigned char value)
        {
            Initialize();
            //fprintf(stderr, "OPL(%02X,%02X)\n",index,value);
            switch(index & 3)
            {
                case 0: case 2:
                    oplregno = opl.WriteAddr(index, value);
                    break;
                case 1: case 3:
                    opl.WriteReg( oplregno, value);
                    if(oplregno == 4) { if(value == 0x80) oplretval = 0x02;
                                   else if(value == 0x21) oplretval = 0xC0; }
            }
        }
    } AdlibEmulator;
    void AdlibMonoAudio(Bitu n, Bit32s* src)
    {
        std::vector<short> buffer(n*2);
        for(unsigned a=0; a<n; ++a) buffer[a*2+0] = buffer[a*2+1] = src[a];// / 65536;
        mixer.AddSamples(AdlibEmulator.GetChannel(), &buffer[0], n);
    }
    void AdlibStereoAudio(Bitu n, Bit32s* src)
    {
        std::vector<short> buffer(n*2);
        for(unsigned a=0; a<n*2; ++a) buffer[a] = src[a];// / 65536;
        mixer.AddSamples(AdlibEmulator.GetChannel(), &buffer[0], n);
    }
