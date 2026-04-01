    template<typename CharP>
    void SkipSpace(CharP& input)
    {
        for(;;)
            switch(*input)
            {
                case ' ':  case '\t':
                case '\v':
                case '\r': case '\n':
                    ++input;
                    break;
                default:
                    return;
            }
    }

    template<typename T, bool TrapErrors>
    void B_ReadGeneric(T& target, const char* input)
    {
        constexpr bool FloatType    = B_IsFloatType<T>::value;
        //constexpr bool UnsignedType = B_IsUnsignedType<T>::value;
        constexpr auto minvalue = B_MinValue<T>::value;
        constexpr auto maxvalue = B_MaxValue<T>::value;

        long double         longdouble_result;
        unsigned long long  longlong_result;
        bool negative           = false;
        bool definitely_integer = false;
        unsigned integer_base   = 10;

        SkipSpace(input);

        if(*input == '-') { negative = true; ++input; }
        if(*input == '+') ++input;

        if(*input == '&' && (input[1] == 'H' || input[1] == 'h'))
            { integer_base = 16; definitely_integer = true; input += 2; }
        else if(*input == '&' && (input[1] == 'O' || input[1] == 'o'))
            { integer_base =  8; definitely_integer = true; input += 2; }
        else if(*input == '&' && (input[1] == 'B' || input[1] == 'b'))
            { integer_base =  2; definitely_integer = true; input += 2; }
        else if(*input == '0' && (input[1] == 'X' || input[1] == 'x'))
            { integer_base = 16; definitely_integer = true; input += 2; }
        else if(*input == '0' && (input[1] == 'B' || input[1] == 'b'))
            { integer_base =  2; definitely_integer = true; input += 2; }

        if(!*input) [[unlikely]] { err: if(TrapErrors) B_ERROR(2); return; } // SYNTAX ERROR

        char*end = 0;
        longlong_result = std::strtoll(input, &end, integer_base);

        /* FIXME: Should support 'd' / 'D' here */
        if(!definitely_integer && (*end == '.' || *end == 'e' || *end == 'E'))
        {
            longdouble_result = std::strtold(input, &end);
            definitely_integer = false;
            if(*end == '!' || *end == '#') ++end;
        }
        else
        {
            longdouble_result = 0.l;
            switch(*end)
            {
                case '%':
                    ++end;
                    definitely_integer = true;
                    longlong_result = (signed short) longlong_result;
                    break;
                case '&':
                    ++end;
                    definitely_integer = true;
                    longlong_result = (signed long) longlong_result;
                    break;
                case '!':
                case '#':
                    if(definitely_integer) break;
                    ++end;
                    longdouble_result =  longlong_result;
                    definitely_integer = false;
                    break;
                default:
                    if(!definitely_integer)
                        longdouble_result = longlong_result;
                    if(definitely_integer && !negative && longlong_result <= 0xFFFFl)
                    {
                        signed short v = longlong_result;
                        if(v < 0) { negative=true; longlong_result = -(long long)v; } else longlong_result = v;
                    }
                    else if(definitely_integer && !negative && longlong_result <= 0xFFFFFFFFl)
                    {
                        signed long v = longlong_result;
                        if(v < 0) { negative=true; longlong_result = -(long long)v; } else longlong_result = v;
                    }
            }
        }

        SkipSpace(end);
        if(*end && TrapErrors) goto err;
        //fprintf(stderr, "VAL(%s) = %llu / %lf\n", input, longlong_result, longdouble_result);

        switch(negative*2 + definitely_integer)
        {
            case 0: // not negative, not integer
                target = longdouble_result;
                if(TrapErrors && !FloatType && longdouble_result > maxvalue) [[unlikely]] B_ERROR(6); // overflow
                break;
            case 1: // not negative, integer
                target = longlong_result;
                if(TrapErrors && !FloatType && longlong_result > maxvalue) [[unlikely]] B_ERROR(6); // overflow
                break;
            case 2: // negative, not integer
                target = -longdouble_result;
                if(TrapErrors && !FloatType && longdouble_result > -minvalue) [[unlikely]] B_ERROR(6); // overflow
                break;
            case 3: // negative, integer
                target = (-(long long)longlong_result);
                if(TrapErrors && !FloatType && longlong_result > -minvalue) [[unlikely]] B_ERROR(6); // overflow
                break;
            default: __builtin_unreachable();
        }
    }
