#pragma once

#include "qbx_boolean.hpp"

namespace QBX {

    namespace Random {

        // Returns a pseudo-random SINGLE in the range [0, 1).
        // If n is omitted or positive, advances the sequence.
        // If n is 0, returns the previous value without advancing.
        // If n is negative, reseeds the sequence from the float's bits.
        float Rnd(float n = 1.0f);

        // Prompts for a seed, then reseeds the generator.
        void Randomize();

        // Reseeds the generator from a DOUBLE seed value.
        void Randomize(double seed);

        // Resets the generator to the start of the sequence for the given seed.
        void RandomizeUsing(double seed);

        // Resets the generator to the initial default sequence (InitialSeed).
        void Reset();

    } // namespace Random

} // namespace QBX
