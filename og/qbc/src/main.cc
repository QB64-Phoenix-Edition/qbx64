#include "compile.hh"
#include "parser.hh"
#include "binding.hh" // for ClearParseResults

#include <cstdlib>
#include <cstring> // strchr
#include <vector>
#include <deque>
#include <string>

#include <unistd.h> // execvp
#include <sys/wait.h> // waitpid

#include <iostream> // std::cout

#include "dprintf.hh"

namespace
{
    std::string argv0;

    bool verbose_exec = false;
    bool compilation  = true;
    bool keep_cpp = false;

    void GuessCompilationOptions(
        std::deque<std::string>& options,
        const std::string& default_guess,
        const std::string& cmdline1,
        const std::string& cmdline2)
    {
        bool success = false;
        auto Try = [&options,&success](const std::string& cmd)
        {
            std::string tempfn = "qbc.tmp";
            std::string s = cmd + " > " + tempfn;
            std::remove(tempfn.c_str());

            if(verbose_exec)
            {
                std::fprintf(stderr, "QBC: running %s\n", s.c_str());
            }

            if(std::system(s.c_str()) == 0)
            {
                std::FILE* fp = fopen(tempfn.c_str(), "rt");
                if(fp)
                {
                    char Buf[512];
                    while(std::fgets(Buf, sizeof(Buf), fp))
                    {
                        char* begin = Buf;
                        for(;;)
                        {
                            while(*begin == ' ' || *begin == '\t' || *begin == '\r' || *begin == '\n') ++begin;
                            char* end   = begin;
                            while(!(*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n' || *end == '\0')) ++end;
                            if(end > begin)
                            {
                                success = true;
                                options.push_back( std::string(begin,end) );
                            }
                            if(*end == '\0') break;
                            begin = end;
                        }
                    }
                    std::fclose(fp);
                }
            }
            std::remove(tempfn.c_str());
        };

        if(!success && !cmdline1.empty()) Try(cmdline1);
        if(!success && !cmdline2.empty()) Try(cmdline2);
        if(!success && !default_guess.empty()) options.push_back(default_guess);
    }
}

int main(int argc, char** argv)
{
    const char* cxx = std::getenv("CXX");
    if(!cxx) cxx = DEFAULT_CXX;

    const char* cxxflags = std::getenv("CXXFLAGS");
    if(!cxxflags) cxxflags = "";

    const char* cppflags = std::getenv("CPPFLAGS");
    if(!cppflags) cppflags = "";

    argv0 = argv[0];

    std::vector<std::string> args(argv+0, argv+argc);

    std::string opt;
    for(char c: std::string(cppflags))
    {
        if(c==' ') { if(!opt.empty()) { args.push_back(opt); opt.clear(); } continue; }
        opt += c;
    }
    if(!opt.empty()) { args.push_back(opt); opt.clear(); }
    for(char c: std::string(cxxflags))
    {
        if(c==' ') { if(!opt.empty()) { args.push_back(opt); opt.clear(); } continue; }
        opt += c;
    }
    if(!opt.empty()) { args.push_back(opt); opt.clear(); }

    bool expects_option = false;
    std::deque<std::string> gcc_options;
    std::vector<std::string> filenames;
    if(!args.empty()) args.erase(args.begin()); // Remove argv[0]

    gcc_options.push_back("-std=gnu++20");

    if(std::string(cxx).find("clang") == std::string::npos)
        gcc_options.push_back("-Wno-missing-field-initializers"); // GCC

    gcc_options.push_back("-Wno-unused-function");      // GCC and Clang++

    if(std::string(cxx).find("clang") != std::string::npos)
        gcc_options.push_back("-Wno-parentheses-equality"); // Clang++

    for(const auto& s: args)
    {
        if(expects_option && (s[0] != '-' || s=="-"))
        {
            gcc_options.push_back(s);
            expects_option = false;
            continue;
        }
        expects_option = false;

        if(s.empty()) continue;
        if(s=="-h" || s=="--help")
        {
            std::cout <<
               //12345678901234567890123456789012345678901234567890123456789012345678901234567890
                "qbc v" VERSION " - Copyright (C) 2000-2014 Joel Yliluoma (http://iki.fi/bisqwit/)\n"
                "\n"
                "Usage: " << argv[0] << " [<options>] <source file(s)..>\n"
                "\n"
                "Compiles QuickBASIC source code into an executable file through GCC.\n"
                "\n"
                "  --help, -h                  This help\n"
                "  --version, -V               Shows the program version number\n"
                "  -EE                         Prints the generated C++ code without compiling it\n"
                "  -fresume, -fno-resume       Enables/disables support for RESUME\n"
                "                              Default: enabled only if RESUME/ON ERROR are used\n"
                "  -ferl, -fno-erl             Enables/disables support line number information\n"
                "                              Default: enabled only if ERL is used\n"
                "  -fevents, -fno-events       Enables/disables support for event checking\n"
                "                              Default: enabled only if ON KEY/ON TIMER/ON PLAY\n"
                "                                       are used\n"
                "  -ferror-messages/-fno-error-messages Enable/disable the table of built-in\n"
                "                                       error messages\n"
                "  -fdiagnostics-color=[never|always|auto] Colorize diagnostics\n"
                "  -fcheck-subscripts          Check static array subscripts\n"
                "  -fstatic-functions          Generate 'static' C++ functions (produces faster code)\n"
                "  -flines, -fno-lines         Enable/disable #line lines in generated C++ code\n"
                "  -fkeep-cpp, -fno-keep-cpp   Keep/delete the C++ file generated by QBC\n"
                "\n"
                " Any other options are passed directly to the compiler.\n"
                " Note that a GCC-compatible compiler is required because of the following\n"
                " two C++ language extensions that are used by QBLIB runtime:\n"
                "   - Label address:         e.g. void* pointer = &&test2;   test2:;\n"
                "   - Computed goto:         e.g. goto *pointer;\n"
                " These extensions are required to implement RESUME and GOSUB very efficiently.\n"
                "\n"
                " The CXX, CXXFLAGS and CPPFLAGS environment variables are honored.\n"
                " This version of qbc assumes CXX=" << DEFAULT_CXX << " if not specified.\n"
                " libsdl1.2-dev and libslang2-dev must be installed.\n";
            return 0;
        }
        if(s=="-V"||s=="--version")
        {
            std::cout << VERSION"\n";
            return 0;
        }
        if(s[0] != '-' || s=="-")
        {
            filenames.push_back(s);
            continue;
        }
        if(s == "-v") { verbose_exec = true; } // Also pass this option to gcc
        if(s == "-EE") { compilation = false; continue; }
        if(s == "-fresume")    { DoResumeHandling = true; continue; }
        if(s == "-fno-resume") { DoResumeHandling = false; continue; }
        if(s == "-ferl")       { DoERLhandling = true; continue;  }
        if(s == "-fno-erl")    { DoERLhandling = false; continue; }
        if(s == "-fevents")    { DoEventChecks = true; continue;  }
        if(s == "-fno-events") { DoEventChecks = false; continue; }
        if(s == "-flines")     { MakeLineLines = true; continue;  }
        if(s == "-fno-lines")  { MakeLineLines = false; continue; }
        if(s == "-fcheck-subscripts")    { CheckStaticSubscripts = true; continue;  }
        if(s == "-fno-check-subscripts") { CheckStaticSubscripts = false; continue; }
        if(s == "-ferror-messages")      { TinyErrorMessages = false; continue;  }
        if(s == "-fno-error-messages")   { TinyErrorMessages = true; continue; }
        if(s == "-fstatic-functions")    { MakeFunctionsStatic = true; continue;  }
        if(s == "-fno-static-functions") { MakeFunctionsStatic = false; continue; }
        if(s == "-fno-diagnostics-color" || s == "-fdiagnostics-color=never") AllowColors=false;
        if(s == "-fdiagnostics-color"    || s == "-fdiagnostics-color=always") AllowColors=true;
        if(s == "-fdiagnostics-color=auto") AllowColors=maybe;
        if(s == "-fkeep-cpp")      { keep_cpp = true; continue;  }
        if(s == "-fno-keep-cpp")   { keep_cpp = false; continue; }
        if(s == "-fdelete-cpp")    { keep_cpp = false; continue;  }
        if(s == "-fno-delete-cpp") { keep_cpp = true; continue; }

        if(s=="-o" || s=="-I" || s=="-L" || s=="-x"
        || s=="-B" || s=="-F" || s=="-l"
        || s=="-Xlinker" || s=="-Xassembler" ||  s=="-Xpreprocessor"
        || s=="-dumpdir" || s=="-dumpbase" || s=="--param")
        {
            expects_option = true;
        }
        if(s.substr(0,2) == "-W")
            gcc_options.push_front(s);
        else
            gcc_options.push_back(s);
    }


    if(filenames.size() != 1)
    {
        std::fprintf(stderr, "Error: Expected exactly one filename. Got %u", (unsigned)filenames.size());
        if(!filenames.empty())
        {
            for(std::size_t a=0; a<filenames.size(); ++a)
                std::fprintf(stderr, "%s%s", a ? ", " : " (", filenames[a].c_str());
            std::fprintf(stderr, ")");
        }
        std::fprintf(stderr, "\n");
        return -1;
    }

    std::string bas_filename = filenames[0];

    if(!compilation)
    {
        if(!ParseAndCompile(bas_filename, ""))
            return -1;
        return 0;
    }

    std::size_t slash_pos = bas_filename.rfind('/');
    if(slash_pos == bas_filename.npos)
        slash_pos = 0;
    else
        ++slash_pos;
    std::size_t period_pos = bas_filename.find('.', slash_pos);

    std::string cpp_filename = bas_filename.substr(0, period_pos) + "-bas.cc";

    if(!ParseAndCompile(bas_filename, cpp_filename))
    {
        return -1;
    }

    ClearParseResults();
    ClearCompileResults();

    if(sdl_was_used)
    {
        GuessCompilationOptions(gcc_options, "-lSDL", "sdl-config --libs --cflags", "pkg-config sdl --libs --cflags");
    }

    if(slang_was_used)
    {
        GuessCompilationOptions(gcc_options, "-lslang", "pkg-config slang --libs --cflags", "");
    }

    std::vector<const char*> gcc_args;
    gcc_args.push_back(cxx);
    gcc_args.push_back(cpp_filename.c_str());

    for(const auto& s: gcc_options)
        gcc_args.push_back(s.c_str());

    if(verbose_exec)
    {
        std::fprintf(stderr, "QBC: running");
        for(auto s: gcc_args) std::fprintf(stderr, " %s", s);
        std::fprintf(stderr, "\n");
    }

    gcc_args.push_back(nullptr);

    int p = 0;
    if(!keep_cpp) p = vfork();
    if(p < 0)
        std::perror("fork");
    else if(!p)
    {
        execvp(cxx, const_cast<char**> (&gcc_args[0]));
        std::perror("execvp");
        _exit(-1);
    }
    else if(p > 0)
    {
        int status=0;
        if(waitpid(p, &status, 0) < 0)
            std::perror("waitpid");
        if(std::remove(cpp_filename.c_str()) < 0)
            std::perror("remove");
        if(WIFEXITED(status))
            return WEXITSTATUS(status);
    }
    return -1;
}
