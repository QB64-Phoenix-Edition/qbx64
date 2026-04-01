#include <limits.h>
#include <assert.h>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <cstdio>


        /*
        #if INT_MAX >= 0x7FFFFFFF
            typedef int blip_long;
            typedef unsigned blip_ulong;
        #else
        */
            typedef long long blip_long;
            typedef unsigned long long blip_ulong;
        /*
        #endif
        */

    // Time unit at source clock rate
    typedef blip_long blip_time_t;

    // Output samples are 16-bit signed, with a range of -32768 to 32767
    typedef short blip_sample_t;
    enum { blip_sample_max = 32767 };

    class Blip_Buffer {
    public:
        typedef const char* blargg_err_t;

        // Set output sample rate and buffer length in milliseconds (1/1000 sec, defaults
        // to 1/4 second), then clear buffer. Returns NULL on success, otherwise if there
        // isn't enough memory, returns error without affecting current buffer setup.
        blargg_err_t set_sample_rate( long samples_per_sec, int msec_length = 1000 / 4 );

        // Set number of source time units per second
        void clock_rate( double );

        // End current time frame of specified duration and make its samples available
        // (along with any still-unread samples) for reading with read_samples(). Begins
        // a new time frame at the end of the current frame.
        void end_frame( blip_time_t time );

        // Read at most 'max_samples' out of buffer into 'dest', removing them from from
        // the buffer. Returns number of samples actually read and removed. If stereo is
        // true, increments 'dest' one extra time after writing each sample, to allow
        // easy interleving of two channels into a stereo output buffer.
        long read_samples( blip_sample_t* dest, long max_samples, int stereo = 0 );

    // Additional optional features

        // Current output sample rate
        long sample_rate() const;

        // Length of buffer, in milliseconds
        int length() const;

        // Number of source time units per second
        double clock_rate() const;

        // Set frequency high-pass filter frequency, where higher values reduce bass more
        void bass_freq( int frequency );

        // Number of samples delay from synthesis to samples read out
        int output_latency() const;

        // Remove all available samples and clear buffer to silence. If 'entire_buffer' is
        // false, just clears out any samples waiting rather than the entire buffer.
        void clear( int entire_buffer = 1 );

        // Number of samples available for reading with read_samples()
        long samples_avail() const;

        // Remove 'count' samples from those waiting to be read
        void remove_samples( long count );

    // Experimental features

        // Count number of clocks needed until 'count' samples will be available.
        // If buffer can't even hold 'count' samples, returns number of clocks until
        // buffer becomes full.
        blip_time_t count_clocks( long count ) const;

        // Number of raw samples that can be mixed within frame of specified duration.
        long count_samples( blip_time_t duration ) const;

        // Mix 'count' samples from 'buf' into buffer.
        void mix_samples( blip_sample_t const* buf, long count );

        // not documented yet
        void set_modified() { modified_ = 1; }
        int clear_modified() { int b = modified_; modified_ = 0; return b; }
        typedef blip_ulong blip_resampled_time_t;
        void remove_silence( long count );
        blip_resampled_time_t resampled_duration( int t ) const     { return t * factor_; }
        blip_resampled_time_t resampled_time( blip_time_t t ) const { return t * factor_ + offset_; }
        blip_resampled_time_t clock_rate_factor( double clock_rate ) const;
    public:
        Blip_Buffer();
        ~Blip_Buffer();

        // Deprecated
        typedef blip_resampled_time_t resampled_time_t;
        blargg_err_t sample_rate( long r ) { return set_sample_rate( r ); }
        blargg_err_t sample_rate( long r, int msec ) { return set_sample_rate( r, msec ); }
    private:
        // noncopyable
        Blip_Buffer( const Blip_Buffer& );
        Blip_Buffer& operator = ( const Blip_Buffer& );
    public:
        typedef blip_time_t buf_t_;
        blip_ulong factor_;
        blip_resampled_time_t offset_;
        buf_t_* buffer_;
        blip_long buffer_size_;
        blip_long reader_accum_;
        int bass_shift_;
    private:
        long sample_rate_;
        double clock_rate_;
        int bass_freq_;
        int length_;
        int modified_;
        friend class Blip_Reader;
    };

    // Number of bits in resample ratio fraction. Higher values give a more accurate ratio
    // but reduce maximum buffer size.
    #ifndef BLIP_BUFFER_ACCURACY
        #define BLIP_BUFFER_ACCURACY 28
    #endif

    // Number bits in phase offset. Fewer than 6 bits (64 phase offsets) results in
    // noticeable broadband noise when synthesizing high frequency square waves.
    // Affects size of Blip_Synth objects since they store the waveform directly.
    #ifndef BLIP_PHASE_BITS
        #if BLIP_BUFFER_FAST
            #define BLIP_PHASE_BITS 7
        #else
            #define BLIP_PHASE_BITS 7
        #endif
    #endif

        // Internal
        typedef blip_ulong blip_resampled_time_t;
        int const blip_widest_impulse_ = 16;
        int const blip_buffer_extra_ = blip_widest_impulse_ + 2;
        int const blip_res = 1 << BLIP_PHASE_BITS;
        class blip_eq_t;

        class Blip_Synth_Fast_ {
        public:
            Blip_Buffer* buf;
            int last_amp;
            int delta_factor;

            void volume_unit( double );
            Blip_Synth_Fast_();
            void treble_eq( blip_eq_t const& ) { }
        };

        class Blip_Synth_ {
        public:
            Blip_Buffer* buf;
            int last_amp;
            int delta_factor;

            void volume_unit( double );
            Blip_Synth_( short* impulses, int width );
            void treble_eq( blip_eq_t const& );
        private:
            double volume_unit_;
            short* const impulses;
            int const width;
            blip_long kernel_unit;
            int impulses_size() const { return blip_res / 2 * width + 1; }
            void adjust_impulse();
        };

    // Quality level. Start with blip_good_quality.
    const int blip_med_quality  = 8;
    const int blip_good_quality = 12;
    const int blip_high_quality = 16;

    // Range specifies the greatest expected change in amplitude. Calculate it
    // by finding the difference between the maximum and minimum expected
    // amplitudes (max - min).
    template<int quality,int range>
    class Blip_Synth {
    public:
        // Set overall volume of waveform
        void volume( double v ) { impl.volume_unit( v * (1.0 / (range < 0 ? -range : range)) ); }

        // Configure low-pass filter (see blip_buffer.txt)
        void treble_eq( blip_eq_t const& eq )       { impl.treble_eq( eq ); }

        // Get/set Blip_Buffer used for output
        Blip_Buffer* output() const                 { return impl.buf; }
        void output( Blip_Buffer* b )               { impl.buf = b; impl.last_amp = 0; }

        // Update amplitude of waveform at given time. Using this requires a separate
        // Blip_Synth for each waveform.
        void update( blip_time_t time, int amplitude );

    // Low-level interface

        // Add an amplitude transition of specified delta, optionally into specified buffer
        // rather than the one set with output(). Delta can be positive or negative.
        // The actual change in amplitude is delta * (volume / range)
        void offset( blip_time_t, int delta, Blip_Buffer* ) const;
        void offset( blip_time_t t, int delta ) const { offset( t, delta, impl.buf ); }

        // Works directly in terms of fractional output samples. Contact author for more info.
        void offset_resampled( blip_resampled_time_t, int delta, Blip_Buffer* ) const;

        // Same as offset(), except code is inlined for higher performance
        void offset_inline( blip_time_t t, int delta, Blip_Buffer* buf ) const {
            offset_resampled( t * buf->factor_ + buf->offset_, delta, buf );
        }
        void offset_inline( blip_time_t t, int delta ) const {
            offset_resampled( t * impl.buf->factor_ + impl.buf->offset_, delta, impl.buf );
        }

    private:
    #if BLIP_BUFFER_FAST
        Blip_Synth_Fast_ impl;
    #else
        Blip_Synth_ impl;
        typedef short imp_t;
        imp_t impulses [blip_res * (quality / 2) + 1];
    public:
        Blip_Synth() : impl( impulses, quality ) { }
    #endif
    };

    // Low-pass equalization parameters
    class blip_eq_t {
    public:
        // Logarithmic rolloff to treble dB at half sampling rate. Negative values reduce
        // treble, small positive values (0 to 5.0) increase treble.
        blip_eq_t( double treble_db = 0 );

        // See blip_buffer.txt
        blip_eq_t( double treble, long rolloff_freq, long sample_rate, long cutoff_freq = 0 );

    private:
        double treble;
        long rolloff_freq;
        long sample_rate;
        long cutoff_freq;
        void generate( float* out, int count ) const;
        friend class Blip_Synth_;
    };

    int const blip_sample_bits = 30;

    // Dummy Blip_Buffer to direct sound output to, for easy muting without
    // having to stop sound code.
    class Silent_Blip_Buffer : public Blip_Buffer {
        buf_t_ buf [blip_buffer_extra_ + 1];
    public:
        // The following cannot be used (an assertion will fail if attempted):
        blargg_err_t set_sample_rate( long samples_per_sec, int msec_length );
        blip_time_t count_clocks( long count ) const;
        void mix_samples( blip_sample_t const* buf, long count );

        Silent_Blip_Buffer();
    };

        #if defined (__GNUC__) || _MSC_VER >= 1100
            #define BLIP_RESTRICT __restrict
        #else
            #define BLIP_RESTRICT
        #endif

    // Optimized reading from Blip_Buffer, for use in custom sample output

    // Begin reading from buffer. Name should be unique to the current block.
    #define BLIP_READER_BEGIN( name, blip_buffer ) \
        const Blip_Buffer::buf_t_* BLIP_RESTRICT name##_reader_buf = (blip_buffer).buffer_;\
        blip_long name##_reader_accum = (blip_buffer).reader_accum_

    // Get value to pass to BLIP_READER_NEXT()
    #define BLIP_READER_BASS( blip_buffer ) ((blip_buffer).bass_shift_)

    // Constant value to use instead of BLIP_READER_BASS(), for slightly more optimal
    // code at the cost of having no bass control
    int const blip_reader_default_bass = 9;

    // Current sample
    #define BLIP_READER_READ( name )        (name##_reader_accum >> (blip_sample_bits - 16))

    // Current raw sample in full internal resolution
    #define BLIP_READER_READ_RAW( name )    (name##_reader_accum)

    // Advance to next sample
    #define BLIP_READER_NEXT( name, bass ) \
        (void) (name##_reader_accum += *name##_reader_buf++ - (name##_reader_accum >> (bass)))

    // End reading samples from buffer. The number of samples read must now be removed
    // using Blip_Buffer::remove_samples().
    #define BLIP_READER_END( name, blip_buffer ) \
        (void) ((blip_buffer).reader_accum_ = name##_reader_accum)


    // Compatibility with older version
    const long blip_unscaled = 65535;
    const int blip_low_quality  = blip_med_quality;
    const int blip_best_quality = blip_high_quality;

    // Deprecated; use BLIP_READER macros as follows:
    // Blip_Reader r; r.begin( buf ); -> BLIP_READER_BEGIN( r, buf );
    // int bass = r.begin( buf )      -> BLIP_READER_BEGIN( r, buf ); int bass = BLIP_READER_BASS( buf );
    // r.read()                       -> BLIP_READER_READ( r )
    // r.read_raw()                   -> BLIP_READER_READ_RAW( r )
    // r.next( bass )                 -> BLIP_READER_NEXT( r, bass )
    // r.next()                       -> BLIP_READER_NEXT( r, blip_reader_default_bass )
    // r.end( buf )                   -> BLIP_READER_END( r, buf )
    class Blip_Reader {
    public:
        int begin( Blip_Buffer& );
        blip_long read() const          { return accum >> (blip_sample_bits - 16); }
        blip_long read_raw() const      { return accum; }
        void next( int bass_shift = 9 )         { accum += *buf++ - (accum >> bass_shift); }
        void end( Blip_Buffer& b )              { b.reader_accum_ = accum; }

    private:
        const Blip_Buffer::buf_t_* buf;
        blip_long accum;
    };

    // End of public interface


    template<int quality,int range>
    inline void Blip_Synth<quality,range>::offset_resampled( blip_resampled_time_t time,
            int delta, Blip_Buffer* blip_buf ) const
    {
        // Fails if time is beyond end of Blip_Buffer, due to a bug in caller code or the
        // need for a longer buffer as set by set_sample_rate().
        assert( (blip_long) (time >> BLIP_BUFFER_ACCURACY) < blip_buf->buffer_size_ );
        delta *= impl.delta_factor;
        blip_long* BLIP_RESTRICT buf = blip_buf->buffer_ + (time >> BLIP_BUFFER_ACCURACY);
        int phase = (int) (time >> (BLIP_BUFFER_ACCURACY - BLIP_PHASE_BITS) & (blip_res - 1));

    #if BLIP_BUFFER_FAST
        blip_long left = buf [0] + delta;

        // Kind of crappy, but doing shift after multiply results in overflow.
        // Alternate way of delaying multiply by delta_factor results in worse
        // sub-sample resolution.
        blip_long right = (delta >> BLIP_PHASE_BITS) * phase;
        left  -= right;
        right += buf [1];

        buf [0] = left;
        buf [1] = right;
    #else

        int const fwd = (blip_widest_impulse_ - quality) / 2;
        int const rev = fwd + quality - 2;
        int const mid = quality / 2 - 1;

        imp_t const* BLIP_RESTRICT imp = impulses + blip_res - phase;

        #if defined (_M_IX86) || defined (_M_IA64) || defined (__i486__) || \
                defined (__x86_64__) || defined (__ia64__) || defined (__i386__)

        // straight forward implementation resulted in better code on GCC for x86

        #define ADD_IMP( out, in ) \
            buf [out] += (blip_long) imp [blip_res * (in)] * delta

        #define BLIP_FWD( i ) {\
            ADD_IMP( fwd     + i, i     );\
            ADD_IMP( fwd + 1 + i, i + 1 );\
        }
        #define BLIP_REV( r ) {\
            ADD_IMP( rev     - r, r + 1 );\
            ADD_IMP( rev + 1 - r, r     );\
        }

            BLIP_FWD( 0 )
            if ( quality > 8  ) BLIP_FWD( 2 )
            if ( quality > 12 ) BLIP_FWD( 4 )
            {
                ADD_IMP( fwd + mid - 1, mid - 1 );
                ADD_IMP( fwd + mid    , mid     );
                imp = impulses + phase;
            }
            if ( quality > 12 ) BLIP_REV( 6 )
            if ( quality > 8  ) BLIP_REV( 4 )
            BLIP_REV( 2 )

            ADD_IMP( rev    , 1 );
            ADD_IMP( rev + 1, 0 );

        #else

        // for RISC processors, help compiler by reading ahead of writes

        #define BLIP_FWD( i ) {\
            blip_long t0 =                       i0 * delta + buf [fwd     + i];\
            blip_long t1 = imp [blip_res * (i + 1)] * delta + buf [fwd + 1 + i];\
            i0 =           imp [blip_res * (i + 2)];\
            buf [fwd     + i] = t0;\
            buf [fwd + 1 + i] = t1;\
        }
        #define BLIP_REV( r ) {\
            blip_long t0 =                 i0 * delta + buf [rev     - r];\
            blip_long t1 = imp [blip_res * r] * delta + buf [rev + 1 - r];\
            i0 =           imp [blip_res * (r - 1)];\
            buf [rev     - r] = t0;\
            buf [rev + 1 - r] = t1;\
        }

            blip_long i0 = *imp;
            BLIP_FWD( 0 )
            if ( quality > 8  ) BLIP_FWD( 2 )
            if ( quality > 12 ) BLIP_FWD( 4 )
            {
                blip_long t0 =                   i0 * delta + buf [fwd + mid - 1];
                blip_long t1 = imp [blip_res * mid] * delta + buf [fwd + mid    ];
                imp = impulses + phase;
                i0 = imp [blip_res * mid];
                buf [fwd + mid - 1] = t0;
                buf [fwd + mid    ] = t1;
            }
            if ( quality > 12 ) BLIP_REV( 6 )
            if ( quality > 8  ) BLIP_REV( 4 )
            BLIP_REV( 2 )

            blip_long t0 =   i0 * delta + buf [rev    ];
            blip_long t1 = *imp * delta + buf [rev + 1];
            buf [rev    ] = t0;
            buf [rev + 1] = t1;
        #endif

    #endif
    }

    #undef BLIP_FWD
    #undef BLIP_REV

    template<int quality,int range>
    #if BLIP_BUFFER_FAST
        inline
    #endif
    void Blip_Synth<quality,range>::offset( blip_time_t t, int delta, Blip_Buffer* buf ) const
    {
        offset_resampled( t * buf->factor_ + buf->offset_, delta, buf );
    }

    template<int quality,int range>
    #if BLIP_BUFFER_FAST
        inline
    #endif
    void Blip_Synth<quality,range>::update( blip_time_t t, int amp )
    {
        int delta = amp - impl.last_amp;
        impl.last_amp = amp;
        offset_resampled( t * impl.buf->factor_ + impl.buf->offset_, delta, impl.buf );
    }

    inline blip_eq_t::blip_eq_t( double t ) :
            treble( t ), rolloff_freq( 0 ), sample_rate( 44100 ), cutoff_freq( 0 ) { }
    inline blip_eq_t::blip_eq_t( double t, long rf, long sr, long cf ) :
            treble( t ), rolloff_freq( rf ), sample_rate( sr ), cutoff_freq( cf ) { }

    inline int  Blip_Buffer::length() const         { return length_; }
    inline long Blip_Buffer::samples_avail() const  { return (long) (offset_ >> BLIP_BUFFER_ACCURACY); }
    inline long Blip_Buffer::sample_rate() const    { return sample_rate_; }
    inline int  Blip_Buffer::output_latency() const { return blip_widest_impulse_ / 2; }
    inline double Blip_Buffer::clock_rate() const     { return clock_rate_; }
    inline void Blip_Buffer::clock_rate( double cps ) { factor_ = clock_rate_factor( clock_rate_ = cps ); }

    inline int Blip_Reader::begin( Blip_Buffer& blip_buf )
    {
        buf = blip_buf.buffer_;
        accum = blip_buf.reader_accum_;
        return blip_buf.bass_shift_;
    }

    int const blip_max_length = 0;
    int const blip_default_length = 250;

    /* Copyright (C) 2003-2006 Shay Green. This module is free software; you
    can redistribute it and/or modify it under the terms of the GNU Lesser
    General Public License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version. This
    module is distributed in the hope that it will be useful, but WITHOUT ANY
    WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
    FOR A PARTICULAR PURPOSE. See the GNU Lesser General Public License for more
    details. You should have received a copy of the GNU Lesser General Public
    License along with this module; if not, write to the Free Software Foundation,
    Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA */

    int const silent_buf_size = 1; // size used for Silent_Blip_Buffer

    Blip_Buffer::Blip_Buffer()
    {
        factor_       = LONG_MAX;
        offset_       = 0;
        buffer_       = 0;
        buffer_size_  = 0;
        sample_rate_  = 0;
        reader_accum_ = 0;
        bass_shift_   = 0;
        clock_rate_   = 0;
        bass_freq_    = 16;
        length_       = 0;

        // assumptions code makes about implementation-defined features
        #ifndef NDEBUG
            // right shift of negative value preserves sign
            buf_t_ i = -0x7FFFFFFE;
            assert( (i >> 1) == -0x3FFFFFFF );

            // casting to short truncates to 16 bits and sign-extends
            i = 0x18000;
            assert( (short) i == -0x8000 );
        #endif
    }

    Blip_Buffer::~Blip_Buffer()
    {
        if ( buffer_size_ != silent_buf_size )
            std::free( buffer_ );
    }

    Silent_Blip_Buffer::Silent_Blip_Buffer()
    {
        factor_      = 0;
        buffer_      = buf;
        buffer_size_ = silent_buf_size;
        std::memset( buf, 0, sizeof buf ); // in case machine takes exception for signed overflow
    }

    void Blip_Buffer::clear( int entire_buffer )
    {
        offset_      = 0;
        reader_accum_ = 0;
        modified_    = 0;
        if ( buffer_ )
        {
            long count = (entire_buffer ? buffer_size_ : samples_avail());
            std::memset( buffer_, 0, (count + blip_buffer_extra_) * sizeof (buf_t_) );
        }
    }

    Blip_Buffer::blargg_err_t Blip_Buffer::set_sample_rate( long new_rate, int msec )
    {
        if ( buffer_size_ == silent_buf_size )
        {
            assert( 0 );
            return "Internal (tried to resize Silent_Blip_Buffer)";
        }

        // start with maximum length that resampled time can represent
        long long new_size = (ULONG_MAX >> BLIP_BUFFER_ACCURACY) - blip_buffer_extra_ - 64;
        if ( msec != blip_max_length )
        {
            long s = (new_rate * (msec + 1) + 999) / 1000;
            std::fprintf(stderr, "s=%ld, new_size=%ld\n", s, (long)new_size);
            if ( s < new_size )
                new_size = s;
            else
                assert( 0 ); // fails if requested buffer length exceeds limit
        }

        if ( buffer_size_ != new_size )
        {
            void* p = std::realloc( buffer_, (new_size + blip_buffer_extra_) * sizeof *buffer_ );
            if ( !p )
                return "Out of memory";
            buffer_ = (buf_t_*) p;
        }

        buffer_size_ = new_size;
        assert( buffer_size_ != silent_buf_size );

        // update things based on the sample rate
        sample_rate_ = new_rate;
        length_ = new_size * 1000 / new_rate - 1;
        if ( msec )
            assert( length_ == msec ); // ensure length is same as that passed in
        if ( clock_rate_ != 0.0 )
            clock_rate( clock_rate_ );
        bass_freq( bass_freq_ );

        clear();

        return 0; // success
    }

    blip_resampled_time_t Blip_Buffer::clock_rate_factor( double rate ) const
    {
        double ratio = (double) sample_rate_ / rate;
        blip_long factor = (blip_long) floor( ratio * (1L << BLIP_BUFFER_ACCURACY) + 0.5 );
        assert( factor > 0 || !sample_rate_ ); // fails if clock/output ratio is too large
        return (blip_resampled_time_t) factor;
    }

    void Blip_Buffer::bass_freq( int freq )
    {
        bass_freq_ = freq;
        int shift = 31;
        if ( freq > 0 )
        {
            shift = 13;
            long f = (freq << 16) / sample_rate_;
            while ( (f >>= 1) && --shift ) { }
        }
        bass_shift_ = shift;
    }

    void Blip_Buffer::end_frame( blip_time_t t )
    {
        offset_ += t * factor_;
        assert( samples_avail() <= (long) buffer_size_ ); // time outside buffer length
    }

    void Blip_Buffer::remove_silence( long count )
    {
        assert( count <= samples_avail() ); // tried to remove more samples than available
        offset_ -= (blip_resampled_time_t) count << BLIP_BUFFER_ACCURACY;
    }

    long Blip_Buffer::count_samples( blip_time_t t ) const
    {
        unsigned long last_sample  = resampled_time( t ) >> BLIP_BUFFER_ACCURACY;
        unsigned long first_sample = offset_ >> BLIP_BUFFER_ACCURACY;
        return (long) (last_sample - first_sample);
    }

    blip_time_t Blip_Buffer::count_clocks( long count ) const
    {
        if ( !factor_ )
        {
            assert( 0 ); // sample rate and clock rates must be set first
            return 0;
        }

        if ( count > buffer_size_ )
            count = buffer_size_;
        blip_resampled_time_t time = (blip_resampled_time_t) count << BLIP_BUFFER_ACCURACY;
        return (blip_time_t) ((time - offset_ + factor_ - 1) / factor_);
    }

    void Blip_Buffer::remove_samples( long count )
    {
        if ( count )
        {
            remove_silence( count );

            // copy remaining samples to beginning and clear old samples
            long remain = samples_avail() + blip_buffer_extra_;
            memmove( buffer_, buffer_ + count, remain * sizeof *buffer_ );
            std::memset( buffer_ + remain, 0, count * sizeof *buffer_ );
        }
    }

    // Blip_Synth_

    Blip_Synth_Fast_::Blip_Synth_Fast_()
    {
        buf = 0;
        last_amp = 0;
        delta_factor = 0;
    }

    void Blip_Synth_Fast_::volume_unit( double new_unit )
    {
        delta_factor = int (new_unit * (1L << blip_sample_bits) + 0.5);
    }

    #if !BLIP_BUFFER_FAST

    Blip_Synth_::Blip_Synth_( short* p, int w ) :
        impulses( p ),
        width( w )
    {
        volume_unit_ = 0.0;
        kernel_unit = 0;
        buf = 0;
        last_amp = 0;
        delta_factor = 0;
    }

    #define BLIP_PI 3.1415926535897932384626433832795029

    static void gen_sinc( float* out, int count, double oversample, double treble, double cutoff )
    {
        if ( cutoff >= 0.999 )
            cutoff = 0.999;

        if ( treble < -300.0 )
            treble = -300.0;
        if ( treble > 5.0 )
            treble = 5.0;

        double const maxh = 4096.0;
        double const rolloff = std::pow( 10.0, 1.0 / (maxh * 20.0) * treble / (1.0 - cutoff) );
        double const pow_a_n = std::pow( rolloff, maxh - maxh * cutoff );
        double const to_angle = BLIP_PI / 2 / maxh / oversample;
        for ( int i = 0; i < count; i++ )
        {
            double angle = ((i - count) * 2 + 1) * to_angle;
            double c = rolloff * std::cos( (maxh - 1.0) * angle ) - std::cos( maxh * angle );
            double cos_nc_angle = std::cos( maxh * cutoff * angle );
            double cos_nc1_angle = std::cos( (maxh * cutoff - 1.0) * angle );
            double cos_angle = std::cos( angle );

            c = c * pow_a_n - rolloff * cos_nc1_angle + cos_nc_angle;
            double d = 1.0 + rolloff * (rolloff - cos_angle - cos_angle);
            double b = 2.0 - cos_angle - cos_angle;
            double a = 1.0 - cos_angle - cos_nc_angle + cos_nc1_angle;

            out [i] = (float) ((a * d + c * b) / (b * d)); // a / b + c / d
        }
    }

    void blip_eq_t::generate( float* out, int count ) const
    {
        // lower cutoff freq for narrow kernels with their wider transition band
        // (8 points->1.49, 16 points->1.15)
        double oversample = blip_res * 2.25 / count + 0.85;
        double half_rate = sample_rate * 0.5;
        if ( cutoff_freq )
            oversample = half_rate / cutoff_freq;
        double cutoff = rolloff_freq * oversample / half_rate;

        gen_sinc( out, count, blip_res * oversample, treble, cutoff );

        // apply (half of) hamming window
        double to_fraction = BLIP_PI / (count - 1);
        for ( int i = count; i--; )
            out [i] *= 0.54f - 0.46f * (float) std::cos( i * to_fraction );
    }

    void Blip_Synth_::adjust_impulse()
    {
        // sum pairs for each phase and add error correction to end of first half
        int const size = impulses_size();
        for ( int p = blip_res; p-- >= blip_res / 2; )
        {
            int p2 = blip_res - 2 - p;
            long error = kernel_unit;
            for ( int i = 1; i < size; i += blip_res )
            {
                error -= impulses [i + p ];
                error -= impulses [i + p2];
            }
            if ( p == p2 )
                error /= 2; // phase = 0.5 impulse uses same half for both sides
            impulses [size - blip_res + p] += (short) error;
            //printf( "error: %ld\n", error );
        }

        //for ( int i = blip_res; i--; printf( "\n" ) )
        //  for ( int j = 0; j < width / 2; j++ )
        //      printf( "%5ld,", impulses [j * blip_res + i + 1] );
    }

    void Blip_Synth_::treble_eq( blip_eq_t const& eq )
    {
        float fimpulse [blip_res / 2 * (blip_widest_impulse_ - 1) + blip_res * 2];

        int const half_size = blip_res / 2 * (width - 1);
        eq.generate( &fimpulse [blip_res], half_size );

        int i;

        // need mirror slightly past center for calculation
        for ( i = blip_res; i--; )
            fimpulse [blip_res + half_size + i] = fimpulse [blip_res + half_size - 1 - i];

        // starts at 0
        for ( i = 0; i < blip_res; i++ )
            fimpulse [i] = 0.0f;

        // find rescale factor
        double total = 0.0;
        for ( i = 0; i < half_size; i++ )
            total += fimpulse [blip_res + i];

        //double const base_unit = 44800.0 - 128 * 18; // allows treble up to +0 dB
        //double const base_unit = 37888.0; // allows treble to +5 dB
        double const base_unit = 32768.0; // necessary for blip_unscaled to work
        double rescale = base_unit / 2 / total;
        kernel_unit = (long) base_unit;

        // integrate, first difference, rescale, convert to int
        double sum = 0.0;
        double next = 0.0;
        int const impulses_size = this->impulses_size();
        for ( i = 0; i < impulses_size; i++ )
        {
            impulses [i] = (short) floor( (next - sum) * rescale + 0.5 );
            sum += fimpulse [i];
            next += fimpulse [i + blip_res];
        }
        adjust_impulse();

        // volume might require rescaling
        double vol = volume_unit_;
        if ( vol )
        {
            volume_unit_ = 0.0;
            volume_unit( vol );
        }
    }

    void Blip_Synth_::volume_unit( double new_unit )
    {
        if ( new_unit != volume_unit_ )
        {
            // use default eq if it hasn't been set yet
            if ( !kernel_unit )
                treble_eq( -8.0 );

            volume_unit_ = new_unit;
            double factor = new_unit * (1L << blip_sample_bits) / kernel_unit;

            if ( factor > 0.0 )
            {
                int shift = 0;

                // if unit is really small, might need to attenuate kernel
                while ( factor < 2.0 )
                {
                    shift++;
                    factor *= 2.0;
                }

                if ( shift )
                {
                    kernel_unit >>= shift;
                    assert( kernel_unit > 0 ); // fails if volume unit is too low

                    // keep values positive to avoid round-towards-zero of sign-preserving
                    // right shift for negative values
                    long offset = 0x8000 + (1 << (shift - 1));
                    long offset2 = 0x8000 >> shift;
                    for ( int i = impulses_size(); i--; )
                        impulses [i] = (short) (((impulses [i] + offset) >> shift) - offset2);
                    adjust_impulse();
                }
            }
            delta_factor = (int) floor( factor + 0.5 );
            //printf( "delta_factor: %d, kernel_unit: %d\n", delta_factor, kernel_unit );
        }
    }
    #endif

    long Blip_Buffer::read_samples( blip_sample_t* BLIP_RESTRICT out, long max_samples, int stereo )
    {
        long count = samples_avail();
        if ( count > max_samples )
            count = max_samples;

        if ( count )
        {
            int const bass = BLIP_READER_BASS( *this );
            BLIP_READER_BEGIN( reader, *this );

            if ( !stereo )
            {
                for ( blip_long n = count; n; --n )
                {
                    blip_long s = BLIP_READER_READ( reader );
                    if ( (blip_sample_t) s != s )
                        s = 0x7FFF - (s >> 24);
                    *out++ = (blip_sample_t) s;
                    BLIP_READER_NEXT( reader, bass );
                }
            }
            else
            {
                for ( blip_long n = count; n; --n )
                {
                    blip_long s = BLIP_READER_READ( reader );
                    if ( (blip_sample_t) s != s )
                        s = 0x7FFF - (s >> 24);
                    *out = (blip_sample_t) s;
                    out += 2;
                    BLIP_READER_NEXT( reader, bass );
                }
            }
            BLIP_READER_END( reader, *this );

            remove_samples( count );
        }
        return count;
    }

    void Blip_Buffer::mix_samples( blip_sample_t const* in, long count )
    {
        if ( buffer_size_ == silent_buf_size )
        {
            assert( 0 );
            return;
        }

        buf_t_* out = buffer_ + (offset_ >> BLIP_BUFFER_ACCURACY) + blip_widest_impulse_ / 2;

        int const sample_shift = blip_sample_bits - 16;
        int prev = 0;
        while ( count-- )
        {
            blip_long s = (blip_long) *in++ << sample_shift;
            *out += s - prev;
            prev = s;
            ++out;
        }
        *out -= prev;
    }

