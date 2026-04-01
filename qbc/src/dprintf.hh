#ifndef bqtDprintfHH
#define bqtDprintfHH

#include "tristate"
#include "printf.hh"

extern tristate AllowColors;

enum dprintf_type
{
    dp_rulecomego,
    dp_rulematch,
    dp_lexer,
    dp_lexer_important,
    dp_declare,
    dp_param_tracking,
    dp_warnings,
    dp_errors
};
#define dprintf dbg_printf

template<typename... T>
void dprintf(dprintf_type type, const std::string& format, T&& ...args)
{
    dprintf(type, Printf(format, std::forward<T>(args)...).c_str());
}

void dprintf(dprintf_type type, const char* message);

#endif
