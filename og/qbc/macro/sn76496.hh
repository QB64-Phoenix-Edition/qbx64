#include "macro/mixer.hh"

    struct SN76496
    {
        static constexpr unsigned MAX_OUTPUT = 0x7FFF;
        static constexpr unsigned STEP       = 0x10000;
        /* noise feedback for white noise mode (verified on real SN76489 by John Kortink) */
        static constexpr unsigned FB_WNOISE  = 0x14002;   /* (16bits) bit16 = bit0(out) ^ bit2 ^ bit15 */
        /* noise feedback for periodic noise mode */
        static constexpr unsigned FB_PNOISE  = 0x08000;   /* JH 981127 - fixes Do Run Run */
        /* noise generator start preset (for periodic noise) */
        static constexpr unsigned NG_PRESET = 0x0F35;

        int SampleRate;
        unsigned int UpdateStep;
        int VolTable[16];   /* volume table         */
        int Register[8];    /* registers */
        int LastRegister;   /* last register written */
        int Volume[4];      /* volume of voice 0-2 and noise */
        unsigned int RNG;   /* noise generator      */
        int NoiseFB;        /* noise feedback mask */
        int Period[4];
        int Count[4];
        int Output[4];

        void Initialize(unsigned rate)
        {
            /* increase max output basing on gain (0.2 dB per step) */
            double out = MAX_OUTPUT / 3;
            for(int gain=1; gain-- > 0; ) out *= 1.023292992;
            /* build volume table (2dB per step) */
            for (int i = 0;i < 15; ++i)
            {
                /* limit volume to avoid clipping */
                if (out > MAX_OUTPUT / 3) VolTable[i] = MAX_OUTPUT / 3;
                else VolTable[i] = (int)out;
                out /= 1.258925412; /* = 10 ^ (2/20) = 2dB */
            }
            VolTable[15] = 0;
            SampleRate = rate;
            unsigned clock = 3579545;
            UpdateStep = (unsigned int)(((double)STEP * SampleRate * 16) / clock);
            for(unsigned i=0; i<4; ++i)
            {
                Volume[i] = Output[i] = 0;
                Period[i] = Count[i] = UpdateStep;
                Register[i*2+0] = 0;
                Register[i*2+1] = 0x0F;
            }
            RNG       = NG_PRESET;
            NoiseFB   = FB_WNOISE;
            Output[3] = RNG&1;
        }
    };
    class NoisePlayer: private SN76496
    {
        std::size_t sound_channel = std::size_t(-1);
    public:
        void GenerateNoise(int mode, int volume, int duration)
        {
            Initialize();

            Poke(0xE0 + mode);
            Poke(0xFF ^ volume);
            unsigned n_samples = duration * double(SampleRate) / double(PITrate);
            std::vector<short> buffer(n_samples);
            GenerateTo(&buffer[0], n_samples);

            mixer.AddSamples(sound_channel, &buffer[0], n_samples);

            Poke(0xFF);

            // FIXME: We don't emulate the interaction between the third PLAY channel
            //        and NOISE yet.
        }

    private:
        void Initialize()
        {
            if(sound_channel == std::size_t(-1)) [[unlikely]]
            {
                sound_channel = mixer.GetMonoChannel();
                SN76496::Initialize( mixer.GetRate() );
            }
        }

        void Poke(unsigned char data)
        {
            if(data & 0x80)
            {
                int r = (data & 0x70) >> 4, c = r/2;
                LastRegister = r;
                Register[r] = (Register[r] & 0x3F0) | (data & 0x0F);
                switch(r)
                {
                    case 0: case 2: case 4: /* tone frequency */
                        Period[c] = UpdateStep * Register[r];
                        if(Period[c] == 0) Period[c] = 0x3FE;
                        if(r == 4 && (Register[6] & 3) == 3)
                            Period[3] = 2 * Period[2];
                        break;
                    case 1: case 3: case 5: case 7: /* volumes */
                        Volume[c] = VolTable[data & 0x0F];
                        break;
                    case 6: /* noise frequency & mode */
                        int n = Register[6];
                        NoiseFB = (n & 4) ? FB_WNOISE : FB_PNOISE;
                        n &= 3;
                        Period[3] = (n == 3) ? 2 * Period[2] : (UpdateStep << (5+n));
                }
            }
            else
            {
                int r = LastRegister, c = r/2;
                switch(r)
                {
                    case 0: case 2: case 4: /* tone frequency */
                        Register[r] = (Register[r] & 0x0F) | ((data & 0x3F) << 4);
                        Period[c] = UpdateStep * Register[r];
                        if(Period[c] == 0) Period[c] = 0x3FE;
                        if(r == 4 && (Register[6] & 3) == 3)
                            Period[3] = 2 * Period[2];
                }
            }
        }

        void GenerateTo(short* buffer, unsigned length)
        {
            /* Uses:  Count, Period, RNG, NoiseFB, Output
            */
            for(int i=0; i<4; ++i)
            {
                if(Volume[i] == 0)
                    if (Count[i] <= (int)length*(int)STEP) Count[i] += length*STEP;
            }
            for(unsigned count=length; count--; )
            {
                int vol[4], left;
                unsigned int out;

                /* vol[] keeps track of how long each square wave stays */
                /* in the 1 position during the sample period. */
                vol[0] = vol[1] = vol[2] = vol[3] = 0;

                for (unsigned i = 0;i < 3;i++)
                {
                    if (Output[i]) vol[i] += Count[i];
                    Count[i] -= STEP;
                    /* Period[i] is the half period of the square wave. Here, in each */
                    /* loop I add Period[i] twice, so that at the end of the loop the */
                    /* square wave is in the same status (0 or 1) it was at the start. */
                    /* vol[i] is also incremented by Period[i], since the wave has been 1 */
                    /* exactly half of the time, regardless of the initial position. */
                    /* If we exit the loop in the middle, Output[i] has to be inverted */
                    /* and vol[i] incremented only if the exit status of the square */
                    /* wave is 1. */
                    while (Count[i] <= 0)
                    {
                        Count[i] += Period[i];
                        if (Count[i] > 0)
                        {
                            Output[i] ^= 1;
                            if (Output[i]) vol[i] += Period[i];
                            break;
                        }
                        Count[i] += Period[i];
                        vol[i] += Period[i];
                    }
                    if (Output[i]) vol[i] -= Count[i];
                }

                left = STEP;
                do
                {
                    int nextevent;


                    if (Count[3] < left) nextevent = Count[3];
                    else nextevent = left;

                    if (Output[3]) vol[3] += Count[3];
                    Count[3] -= nextevent;
                    if (Count[3] <= 0)
                    {
                        if (RNG & 1) RNG ^= NoiseFB;
                        RNG >>= 1;
                        Output[3] = RNG & 1;
                        Count[3] += Period[3];
                        if (Output[3]) vol[3] += Period[3];
                    }
                    if (Output[3]) vol[3] -= Count[3];

                    left -= nextevent;
                } while (left > 0);

                out = vol[0] * Volume[0] + vol[1] * Volume[1] +
                      vol[2] * Volume[2] + vol[3] * Volume[3];

                if (out > MAX_OUTPUT * STEP) out = MAX_OUTPUT * STEP;

                *(buffer++) = (short)(out / STEP);
            }
        }
    } noise_player;
