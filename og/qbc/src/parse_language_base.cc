#include <vector>
#include <string>
#include <map>
#include <set>
#include <unordered_set>
#include <unordered_map>
#include <memory>

#include <cstring>
#include <cstdio>
#include <functional>
#include <cstdlib>
#include <cerrno>
#include <sstream>
#include <algorithm>

#include <assert.h>

#include "printf.hh"
#include "lib/zopfli/zlib_container.h"

namespace { // begin anonymous namespace

struct PatternElement
{
    enum
    {
        this_integer,       // NUMBER; fail if not match; fail if not same as info
        this_string,        // STRINGCONST; fail if not match; fail if not same as info
        file,               // HASHSYM; expression; fail if not numeric
        var,                // var_target; fail if not match
        array_var,          // IDENTIFIER; fail if not match; fail if not array
        string,             // expression; fail if not match; fail if not string
        non_array_expr,     // expression; fail if not match; fail if IS array
        optional_string,    // expression; if not match, generate string(""); else fail if not string
        numeric,            // expression; fail if not match; fail if not numeric
        optional_numeric,   // expression; if not match, generate numeric(-1); else fail if not numeric
        optional_numeric0,  // expression; if not match, generate numeric(0); else fail if not numeric
        automatic_string,   // generate string constant
        automatic_integer,  // generate numeric literal
        compact_strings,    // compact preceding string constant expressions
        discard_alternatives,// discard alternative parsings
        string_constant,    // string constant
        label,              // anylabeltarget; fail if not match
        datapointer,        // anylabeltarget; fail if not match
        specific_identifier,// IDENTIFIER; fail if not match; fail if incorrect
        token,              // (...); fail if not match
        optional_token,     // (...)
        loop_tag,           // set loop-begin; at the end of pattern, jumps back N elements
        optional_tag,       // begin alternative; alternative ends at ')' or end of pattern

        print_wp,  // see language/print.hh
        print_wf,  // see language/print.hh
        print_wu   // see language/print.hh
     } type;
    std::string info;

    template<typename T>
    explicit PatternElement(T ty): type(ty), info{} {}
    template<typename T>
    PatternElement(T ty, const std::string& i): type(ty), info{i} {}

    PatternElement() = delete;
    PatternElement(const PatternElement&) = delete;
    PatternElement(PatternElement&& ) = default;
};

struct File
{
    // Starting line number in file (begins from 1)
    unsigned first_line = 0;

    // #include <something> lines
    std::vector<std::string> system_headers;

    // #include "something" lines
    std::vector<std::string> inclusions;

    // A possible $TOKEN line:
    std::vector<std::string> tokens;

    // A possible $STATEMENT or $FUNCTION line:
    enum { none, statement, function } type = none;
    bool string_function = false;

    // A possible name pattern (if explicitly specified):
    std::string namepattern;

    // The actual macro content
    std::string content;

    // Content name and compressed size (assigned by MakeContentList)
    std::string contentname; unsigned contentsize;

    // Library item name (assigned by BuildInclusions)
    std::string libraryitemname;

    // Pattern parsing rules: See doc/LanguagePattern.txt
    std::vector<PatternElement> pattern;
};


std::string MakeCString(const std::string& s)
{
    std::string result = "\"";
    for(char c: s)
        switch(c)
        {
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            case '\\':
            case '\"': result += '\\'; [[fallthrough]];
            default: result += c; break;
        }
    result += '"';
    return result;
}

std::string MakeTokenName(const std::string& token_str, const char* ext_prefix = "ext")
{
    if(token_str == "#") return "HASHSYM";
    if(token_str == "EOF") return "qbEOF";

    std::size_t n = token_str.size(), m=0;
    std::string begin, end;
    if(token_str[n-1] == '$') { end = "_S"; --n; }
    if(token_str[n-1] == '#') { end = "F"; --n; }
    if(token_str[0]   == '$') { begin = "meta"; --n; ++m; }
    if(token_str[0]   == '_') { begin = ext_prefix; --n; ++m; }
    std::string result = begin + token_str.substr(m, n) + end;
    for(char& c: result)
        if(c == ' ') c = '_';
    return result;
}
std::string UnmakeTokenName(const std::string& token_str)
{
    if(token_str == "HASHSYM") return "'#'";
    if(token_str == "OPENPARENS") return "'('";
    if(token_str == "CLOSEPARENS") return "')'";
    if(token_str == "MINUS") return "'-'";
    if(token_str == "SEMICOLON") return "';'";
    if(token_str == "EQUALS") return "'='";
    if(token_str == "COMMA") return "','";
    if(token_str == "qbEOF") return "EOF";
    if(token_str == "STR_S") return "STR$";
    return token_str;
}


std::map<std::string/*filename*/, std::vector<File>> files;

std::set<std::string> all_tokens;
std::map<std::string, std::pair<std::string, std::string>> pair_tokens;

std::vector<std::string> system_includes_list;
std::vector<std::string> library_pieces_list;

std::map< std::pair<std::pair<std::size_t,std::size_t>/*sys_includes_list offsets*/,
                    std::pair<std::size_t,std::size_t>/*library_pieces_list offsets*/>,
          std::string> library_items;
std::unordered_set<std::string> library_item_names;

namespace PatternElements
{
    enum class category { Int,Str,V,A,ThisID,L,RL,TK,XS,XN,GS,GN,SC,CPC,PRN,Lock,Dummy };
    unsigned counter = 0;

    struct Base
    {
        unsigned id {};
        category type {};
        std::string extra {};
        std::string itemdescription {};

        mutable std::size_t hash {};
        mutable bool        hash_set = false;
        mutable std::size_t recursive_hash {};
        mutable bool        recursive_hash_set = false;
        bool jumps_backwards = false;

        std::vector<std::shared_ptr<Base>> next;

        Base()           : id(counter++) {}
        Base(unsigned i) : id(i) {}
        Base(unsigned i, category t) : id(i), type(t) {}
        Base(unsigned i, category t, const std::string& e) : id(i), type(t), extra(e) {}
        Base(category t) : id(counter++), type(t) {}
        Base(category t, const std::string& e) : id(counter++), type(t), extra(e) {}

        bool SelfIdentical(const Base& other) const
        {
            assert(this  != nullptr);
            assert(&other != nullptr);

            if(GetHash() != other.GetHash()) return false;
            // Don't compare "id"
            if(type == other.type
            && extra == other.extra
            && jumps_backwards == other.jumps_backwards) [[likely]] return true;
            return false;
        }
        bool TreeIdentical(const Base& other, unsigned recursion=0) const
        {
            if(next.size() != other.next.size()) return false;
            if(GetRecursiveHash() != other.GetRecursiveHash()) return false;

            if(!SelfIdentical(other)) [[unlikely]] return false;
            if(itemdescription != other.itemdescription) [[unlikely]] return false;

            if(!jumps_backwards)
            {
                for(std::size_t a=0; a<next.size(); ++a)
                    if(!next[a]->TreeIdentical( *other.next[a], recursion ))
                        return false;
            }
            else if(recursion < 2)
            {
                for(std::size_t a=0; a<next.size(); ++a)
                    if(!next[a]->TreeIdentical( *other.next[a], recursion+1 ))
                        return false;
            }
            else
            {
                for(std::size_t a=0; a<next.size(); ++a)
                    if(!next[a]->SelfIdentical( *other.next[a] ))
                        return false;
            }
            return true;
        }

        std::size_t GetHash() const
        {
            if(hash_set) [[likely]] return hash;
            hash_set = true;
            hash = unsigned(type)*0x51aa2u; // Don't hash "id"
            if(jumps_backwards) hash = ~hash;
            hash ^= std::hash<std::string>()(extra);
            return hash;
        }
        std::size_t GetRecursiveHash(unsigned recursion=0) const
        {
            if(recursive_hash_set) [[likely]] return recursive_hash;
            recursive_hash_set = true;
            recursive_hash = GetHash();
            recursive_hash ^= std::hash<std::string>()(itemdescription);

            if(!jumps_backwards)
                for(const auto& p: next)
                    recursive_hash = recursive_hash * 0x8088401
                                   + p->GetRecursiveHash(recursion);
            else if(recursion < 2)
                for(const auto& p: next)
                    recursive_hash = recursive_hash * 0x8088401
                                   + p->GetRecursiveHash(recursion+1);
            return recursive_hash;
        }

        bool ReplaceChildrenMatchingWith(const std::shared_ptr<Base>& reference)
        {
            /*if(reference->type == category::Dummy)
            {
                // Never merge Dummy trees (doesn't hurt, but it's just not helpful)
                return;
            }*/
            bool result = false;
            for(auto& p: next)
            {
                if(&*reference == &*p) continue;
                if(reference->TreeIdentical(*p))
                    { p = reference; result = true; }
                else if(!jumps_backwards)
                    { result |= p->ReplaceChildrenMatchingWith(reference); }
            }
            return result;
        }
    };

    void DebugPrintTree(const std::vector<std::shared_ptr<Base>>& options, unsigned indent, unsigned recursion_level)
    {
        for(const auto& o: options)
        {
            std::printf("%*s", indent,"");

            switch(o->type)
            {
                case category::Int: std::printf("%s", o->extra.c_str()); break;
                case category::Str: std::printf("\"%s\"", o->extra.c_str()); break;
                case category::V: std::printf("Var"); break;
                case category::A: std::printf("Array"); break;
                case category::ThisID: std::printf("ID: %s", o->extra.c_str()); break;
                case category::L: std::printf("Label"); break;
                case category::RL: std::printf("RestoreLabel"); break;
                case category::TK: std::printf("TK: %s", o->extra.c_str()); break;
                case category::XS: std::printf("S_EXPR"); break;
                case category::XN: std::printf("N_EXPR"); break;
                case category::SC: std::printf("Str"); break;
                case category::GS: std::printf("GenStr %s", o->extra.c_str()); break;
                case category::GN: std::printf("GenNum %s", o->extra.c_str()); break;
                case category::CPC: std::printf("Compactify"); break;
                case category::Lock: std::printf("LockAlt"); break;
                case category::PRN: std::printf("PrintSpecial %s", o->extra.c_str()); break;
                case category::Dummy: std::printf("Dummy"); break;
            }
            std::printf(" @ %p [%u, hash=%zX,recursive=%zX]", &*o, o->id, o->GetHash(),o->GetRecursiveHash());

            if(!o->itemdescription.empty())
                std::printf(" <%s>", o->itemdescription.c_str());

            std::printf("\n");

            if(!o->jumps_backwards)
                DebugPrintTree(o->next, indent+1, recursion_level);
            else
            {
                std::printf("%*s<jump back>\n\033[34m", indent,"");
                if(recursion_level < 3)
                    DebugPrintTree(o->next, indent+1, recursion_level+1);
                std::printf("\033[0m");
            }
        }
    }

    bool MergeIdenticalSiblings(std::vector<std::shared_ptr<Base>>& siblings, bool dont_recurse = false)
    {
        for(std::size_t a=0; a<siblings.size(); ++a)
            for(std::size_t b=a+1; b<siblings.size(); )
            {
                if(&*siblings[a] == &*siblings[b])
                {
                    siblings.erase(siblings.begin() + b);
                    continue;
                }
                if(siblings[b]->SelfIdentical(*siblings[a]))
                {
                    // "a" adopts all of "b"'s siblings.
                    // Then "b" is deleted.
                    //std::printf("Adopting- a (%u):\n", (unsigned)a);
                    //DebugPrintTree({siblings[a]}, 0, 0);
                    //std::printf("Adopting- b (%u):\n", (unsigned)b);
                    //DebugPrintTree({siblings[b]}, 0, 0);

                    if(siblings[a]->itemdescription != siblings[b]->itemdescription)
                    {
                        if(siblings[a]->next.empty() || siblings[b]->next.empty()) goto dont_merge;
                        if(!siblings[a]->itemdescription.empty())
                            for(auto& p: siblings[a]->next)
                            {
                                if(!p->itemdescription.empty() && p->itemdescription != siblings[a]->itemdescription)
                                    fprintf(stderr, "Internal ERROR: Replacing LibItem branch %s with %s\n",
                                        p->itemdescription.c_str(),
                                        siblings[a]->itemdescription.c_str());
                                p->itemdescription = siblings[a]->itemdescription;
                            }
                        if(!siblings[b]->itemdescription.empty())
                            for(auto& p: siblings[b]->next)
                            {
                                if(!p->itemdescription.empty() && p->itemdescription != siblings[b]->itemdescription)
                                    fprintf(stderr, "Internal ERROR: Replacing LibItem branch %s with %s\n",
                                        p->itemdescription.c_str(),
                                        siblings[b]->itemdescription.c_str());
                                p->itemdescription = siblings[b]->itemdescription;
                            }

                        siblings[a]->itemdescription.clear();
                    }

                    // FIXME: Which order to adopt them? It matters.
                    siblings[a]->next.insert(
                        siblings[a]->next.end(),
                        siblings[b]->next.begin(),
                        siblings[b]->next.end());

                    //std::printf("Adopting- outcome:\n");
                    //DebugPrintTree({siblings[a]}, 0, 0);
                    //std::printf("\n\n");

                    // Do not move b's siblings. There may be other referrers to b!

                    siblings.erase(siblings.begin() + b);
                }
                else
                    dont_merge: ++b;
            }
        if(!dont_recurse)
            for(std::size_t a=0; a<siblings.size(); ++a)
                MergeIdenticalSiblings(siblings[a]->next, siblings[a]->jumps_backwards);

        return false;
    }

    bool MergeIdenticalTrees(std::vector<std::shared_ptr<Base>>& models,
                             std::vector<std::shared_ptr<Base>>& roots,
                             bool dont_recurse = false)
    {

        // For each of these roots, replace any subtree
        // that matches some "model", with the model.
        for(std::size_t a=0; a<models.size(); ++a)
        {
            //std::printf("Before merge:\n"); DebugPrintTree(roots,0,0);

            // Note: Siblings are never be identical (ensured by MergeIdenticalSiblings)
            for(auto& r: roots)
                if(r->ReplaceChildrenMatchingWith(models[a]))
                    return true;

            //std::printf("After merge:\n"); DebugPrintTree(roots,0,0);
        }

        if(!dont_recurse)
            for(std::size_t a=0; a<models.size(); ++a)
                if(MergeIdenticalTrees(models[a]->next, roots, models[a]->jumps_backwards))
                    return true;

        return false;
    }

    void CollectUniqueTrees(const std::vector<std::shared_ptr<Base>>& source,
                            std::map<unsigned, std::shared_ptr<Base>>& target,
                            std::map<unsigned, unsigned>& num_references)
    {
        for(const auto& tree: source)
        {
            ++num_references[tree->id];

            if(target.find(tree->id) == target.end())
            {
                target[tree->id] = tree;
                CollectUniqueTrees(tree->next, target, num_references);
            }
        }
    }

    std::string MakeExpectation(const std::vector<std::shared_ptr<Base>>& r)
    {
        std::vector<std::string> options;
        for(const auto& p: r)
        {
            switch(p->type)
            {
                case category::Int: options.push_back(p->extra); break;
                case category::Str: options.push_back(MakeCString(p->extra)); break;
                case category::V:  options.push_back("variable"); break;
                case category::L:  options.push_back("label"); break;
                case category::RL: options.push_back("label"); break;
                case category::TK: options.push_back(UnmakeTokenName(p->extra)); break;
                case category::A:  options.push_back("array identifier"); break;
                case category::ThisID: options.push_back(p->extra); break;
                case category::XS: options.push_back("string expression"); break;
                case category::XN: options.push_back("numeric expression"); break;
                case category::SC: options.push_back("string constant"); break;
                case category::CPC:
                case category::GN:
                case category::GS:
                case category::Lock:
                case category::PRN:
                case category::Dummy:
                    std::string s = MakeExpectation(p->next);
                    if(!s.empty()) options.push_back( std::move(s) );
                    break;
            }
        }
        std::string result;
        for(std::size_t a=0; a<options.size(); ++a)
        {
            if(a) result += " or ";
            result += std::move(options[a]);
        }
        return result;
    }

    struct ThisInt    : public Base { ThisInt(const std::string& v):
                                                    Base{category::Int, v} {} };
    struct ThisStr    : public Base { ThisStr(const std::string& v):
                                                    Base{category::Str, v} {} };
    struct Var        : public Base { Var():        Base{category::V} {} };
    struct ArrayID    : public Base { ArrayID():    Base{category::A} {} };
    struct ThisID     : public Base { ThisID(const std::string& txt):
                                                    Base{category::ThisID, txt} {} };
    struct Label      : public Base { Label():      Base{category::L} {} };
    struct RestoreLabel:public Base { RestoreLabel():Base{category::RL} {} };
    struct Token      : public Base { Token(const std::string& tk):
                                                    Base{category::TK, tk} {} };
    struct StringExpr : public Base { StringExpr(): Base{category::XS} {} };
    struct NumberExpr : public Base { NumberExpr(): Base{category::XN} {} };
    struct StringConst: public Base { StringConst(): Base{category::SC} {} };
    struct Compacter  : public Base { Compacter():  Base{category::CPC} {} };
    struct GenString  : public Base { GenString(const std::string& str):
                                                    Base{category::GS, str} {} };
    struct GenNumber  : public Base { GenNumber(const std::string& num):
                                                    Base{category::GN, num} {} };
    struct Lock       : public Base { Lock():       Base{category::Lock} {} };
    struct Dummy      : public Base { Dummy():      Base{category::Dummy} {} }; // Accept whatever was produced

    struct GenPrintNextTAB: public Base { GenPrintNextTAB() : Base{category::PRN,"COLONCHAR"} {} };
    struct GenPrintCRLF:    public Base { GenPrintCRLF()    : Base{category::PRN,"CRLF"} {} };
    struct GenPrintSPC:     public Base { GenPrintSPC()     : Base{category::PRN,"SPC"} {} };
    struct GenPrintTAB:     public Base { GenPrintTAB()     : Base{category::PRN,"TAB"} {} };

    /*
       thisinteger: fulfilled by ThisInt
       thisstring: fulfilled by ThisStr
       file: fulfilled by Token, Expression and NumberType
       var:  fulfilled by Var
       array_var: fulfilled by Identifier and ArrayID
       non_array_expr: fulfilled by StringExpr and NumberExpr
       string: fulfilled by StringExpr
       numeric: fulfilled by NumberExpr
       optional_string: fulfilled by StringExpr and GenString
       optional_number: fulfilled by NumberExpr and GenNumber
       string_constant: fulfilled by StringConst
       label: fulfilled by Label
       datapointer: fulfilled by RestoreLabel
       specific_identifier: fulfilled by Identifier and ThisID
       token: fulfilled by Token
       optional_token: fulfilled by Token and GenNumber
       loop_tag: fulfilled by Token and ...->next
       optional_tag: fulfilled by ...->next
    */
    template<typename T, typename... U>
    std::shared_ptr<Base> Add(U&&... params)
    {
        auto result = std::make_shared<T> ( std::forward<U>(params)... );
        //all.push_back(result);
        return result;
    }
}

void MakeTokenLexingList(std::FILE *fp)
{
    for(const auto& s: all_tokens)
        if(s != "#" && s[0] != '$')
            std::fprintf(fp,
                "    { %-15s %s },\n",
                Printf("\"%s\",", s).c_str(), MakeTokenName(s).c_str());
}
void MakePairTokenLexingList(std::FILE* fp)
{
    std::fprintf(fp,
        "// List of pair-tokens that must be recognized separately.\n"
        "// This includes all tokens where the first component is DEF or ON;\n"
        "// because those must be handled separately in parser.cc, and cannot\n"
        "// go through the function parsing logic.\n");

    for(const auto& s: pair_tokens)
        std::fprintf(fp, "    { %-6s%-8s %s },\n",
            (MakeTokenName(s.second.first) + ",").c_str(),
            (MakeTokenName(s.second.second) + ",").c_str(),
            MakeTokenName(s.first).c_str());
}
void MakeTokenEnumList(std::FILE *fp)
{
    for(const auto& s: all_tokens)
        if(s != "#")
            std::fprintf(fp, "    %s, //%s\n", MakeTokenName(s).c_str(), s.c_str());
    for(const auto& s: pair_tokens)
        std::fprintf(fp, "    %s,\n", MakeTokenName(s.first).c_str());
}
void MakeTokenNamesList(std::FILE* fp)
{
    for(const auto& s: all_tokens)
        if(s != "#")
            std::fprintf(fp, "case %-15s return \"%s\";\n", (MakeTokenName(s)+":").c_str(), s.c_str());
    for(const auto& s: pair_tokens)
        std::fprintf(fp, "case %-15s return \"%s\";\n", (MakeTokenName(s.first)+":").c_str(), s.first.c_str());
}
std::vector<PatternElement> TranslatePattern(const std::string& s)
{
    std::vector<PatternElement> result;
    std::size_t a=0, b=s.size();
    while(a < b)
    {
        switch(s[a])
        {
            case '(': ++a; result.emplace_back( PatternElement::token, "OPENPARENS" ); break;
            case ')': ++a; result.emplace_back( PatternElement::token, "CLOSEPARENS" ); break;
            case '-': ++a; result.emplace_back( PatternElement::token, "MINUS" ); break;
            case ';': ++a; result.emplace_back( PatternElement::token, "SEMICOLON" ); break;
            case ',': ++a; result.emplace_back( PatternElement::token, "COMMA" ); break;
            case '#': ++a; result.emplace_back( PatternElement::token, "HASHSYM" ); break;
            case '=': ++a; result.emplace_back( PatternElement::token, "EQUALS" ); break;

            case '%': ++a; result.emplace_back( PatternElement::loop_tag ); break;
            case '?': ++a; result.emplace_back( PatternElement::optional_tag ); break;
            case ' ': case '\t': ++a; break;
            case 'N': ++a; result.emplace_back( PatternElement::numeric ); break;
            case 'S': ++a; result.emplace_back( PatternElement::string ); break;
            case 'n': ++a; result.emplace_back( PatternElement::optional_numeric ); break;
            case 'm': ++a; result.emplace_back( PatternElement::optional_numeric0 ); break;
            case 's': ++a; result.emplace_back( PatternElement::optional_string ); break;
            case 'P': ++a; result.emplace_back( PatternElement::string_constant ); break;
            case 'V': ++a; result.emplace_back( PatternElement::var ); break;
            case 'A': ++a; result.emplace_back( PatternElement::array_var ); break;
            case 'E': ++a; result.emplace_back( PatternElement::non_array_expr ); break;
            case 'L': ++a; result.emplace_back( PatternElement::label ); break;
            case 'R': ++a; result.emplace_back( PatternElement::datapointer ); break;
            case 'F': ++a; result.emplace_back( PatternElement::file ); break;
            case '!': ++a; result.emplace_back( PatternElement::discard_alternatives ); break;

            case 'W':
            {
                switch(s[a+1])
                {
                    case 'P': a+=2; result.emplace_back( PatternElement::print_wp ); break;
                    case 'F': a+=2; result.emplace_back( PatternElement::print_wf ); break;
                    case 'U': a+=2; result.emplace_back( PatternElement::print_wu ); break;
                    default: fprintf(stderr, "Syntax error in '%s': Unrecognized character '%c'\n", s.c_str(), s[a++]);
                }
                break;
            }

            case '\'':
            {
                ++a;
                std::string id;
                while(a < b && s[a] != '\'') id += s[a++];
                if(a < b) ++a;
                result.emplace_back( PatternElement::specific_identifier, id);
                break;
            }
            case '"':
            {
                ++a;
                std::string id;
                while(a < b && s[a] != '"')
                {
                    if(s[a]=='\\' && (a+1 < b)) ++a;
                    id += s[a++];
                }
                if(a < b) ++a;
                result.emplace_back( PatternElement::this_string, id);
                break;
            }
            case '+':
            {
                switch(s[++a])
                {
                    case '"':
                    {
                        ++a;
                        std::string id;
                        while(a < b && s[a] != '"')
                        {
                            if(s[a]=='\\' && (a+1 < b)) ++a;
                            id += s[a++];
                        }
                        if(a < b) ++a;
                        result.emplace_back( PatternElement::automatic_string, id);
                        break;
                    }
                    case '-':
                    case '0': case '1': case '2': case '3': case '4':
                    case '5': case '6': case '7': case '8': case '9':
                    {
                        std::string id; id += s[a++];
                        if(s[a]=='x' && s[a-1]=='0')
                        {
                            id += s[a++];
                            while(a < b && ((s[a] >= '0' && s[a] <= '9')
                                         || (s[a] >= 'A' && s[a] <= 'F')
                                         || (s[a] >= 'a' && s[a] <= 'f')
                                          )) id += s[a++];
                        }
                        else
                            while(a < b && s[a] >= '0' && s[a] <= '9') id += s[a++];
                        result.emplace_back( PatternElement::automatic_integer, id );
                        break;
                    }
                    default:
                        fprintf(stderr, "Syntax error in '%s': Expected '\"', '-' or '0'..'9' after '+'\n", s.c_str());
                }
                break;
            }
            case '0': case '1': case '2': case '3': case '4':
            case '5': case '6': case '7': case '8': case '9':
            {
                std::string id;
                while(a < b && s[a] >= '0' && s[a] <= '9') id += s[a++];
                result.emplace_back( PatternElement::this_integer, id );
                break;
            }
            case '<':
            {
                ++a;
                if(s[a] == '<')
                {
                    ++a;
                    result.emplace_back( PatternElement::compact_strings );
                    break;
                }
                std::string id;
                while(a < b && s[a] != '>') id += s[a++];
                if(a < b) ++a;
                result.emplace_back( PatternElement::token, id);
                all_tokens.insert(id);
                break;
            }
            case '[':
            {
                ++a;
                if(a >= b || s[a] != '<') fprintf(stderr, "Syntax error in '%s': Expected '<' after '['\n", s.c_str());
                if(a < b) ++a;
                std::string id;
                while(a < b && s[a] != '>') id += s[a++];
                if(a < b) ++a;
                if(a >= b || s[a] != ']') fprintf(stderr, "Syntax error in '%s': Expected ']' after '>'\n", s.c_str());
                if(a < b) ++a;
                all_tokens.insert(id);
                result.emplace_back( PatternElement::optional_token, id);
                break;
            }
            default:
                fprintf(stderr, "Syntax error in '%s': Unrecognized character '%c'\n", s.c_str(), s[a]);
                ++a;
        }
    }
    return result;
}

std::pair<std::size_t, std::size_t> AddToList(std::vector<std::string>& list, const std::vector<std::string>& elements)
{
    std::pair<std::size_t, std::size_t> result(0, elements.size());
    for(std::size_t a=0; a<=list.size(); ++a)
        for(std::size_t b=0; ; ++b)
        {
            if(a+b >= list.size() || b >= elements.size())
            {
                result.first = a;
                while(b < elements.size())
                    list.push_back(elements[b++]);
                result.second += result.first;
                return result;
            }
            if(list[a+b] != elements[b]) break;
        }
    return result;
}

namespace
{
    std::unordered_set<std::string> names;
    std::unordered_map<std::string/*content*/, std::string/*name*/> contents;
}
void MakeContentList(std::FILE* fp)
{
    std::fprintf(fp, "#line %d \"%s%s", __LINE__+1, __FILE__, R"("
#include "libpieces.hh"
#include "../src/gunzip.hh"

namespace /*content_macro*/
{
#line 9 "libpieces.cc"
)");
    unsigned line = 0;
    for(auto& files_entry: files)
        for(auto& file: files_entry.second)
        {
            std::string& content = file.content;
            // Strip trailing linefeeds
            while(content[content.size()-1] == '\r'
            ||    content[content.size()-1] == '\n'
            ||    content[content.size()-1] == ' ')
            {
                content.erase(content.size()-1);
                if(content.empty()) break;
            }

            auto i = contents.find(content);
            if(i != contents.end())
            {
                file.contentname = i->second;
                continue;
            }
            std::string contentname = files_entry.first;
            for(;;)
            {
                std::size_t p = contentname.find('/');
                if(p == contentname.npos) break;
                contentname[p] = '_';
            }
            {std::size_t p = contentname.find('.');
             if(p != contentname.npos) contentname.erase(p, contentname.npos); }

            if(names.find(contentname) != names.end())
            {
                char Buf[64];
                std::sprintf(Buf, "_%u", unsigned(names.size()));
                contentname += Buf;
            }

            contents[content] = contentname;
            names.insert(contentname);
            file.contentname = contentname;

            if(!content.empty())
                content = "#line %u \"%s\"\n%s"_f % file.first_line % files_entry.first % content;

            unsigned char* out     = nullptr;
            std::size_t    outsize = 0;
            ZopfliOptions zopt;
            ZopfliInitOptions(&zopt);
            zopt.numiterations = 15;
            ZopfliZlibCompress(&zopt, reinterpret_cast<const unsigned char*>(&content[0]), content.size(),
                                      &out, &outsize);
            if(outsize >= 4) outsize -= 4; // discard the checksum at the end, our gunzip.hh will not use it

            std::fprintf(fp, "    const unsigned char %s[%u] = {", contentname.c_str(), (unsigned)outsize);
            for(std::size_t a=0; a<outsize; ++a) std::fprintf(fp, "%s%d", a?",":"", out[a]);
            std::free(out);
            std::fprintf(fp, " };\n"); ++line;
        }

    std::fprintf(fp, "#line %d \"%s%s", __LINE__+1, __FILE__, R"("
}

std::string GetLibPiece(LibraryPiece piece_locator)
{
    std::string result;
    Deflate([&](){return *piece_locator++;},
            [&](unsigned char c) { result += c; });
    return result;
}
)");
    std::fprintf(fp, "#line %d \"libpieces.cc\"\n", 19+line);
}
void MakeContentHeader(std::FILE* fp)
{
    std::fprintf(fp, "#line %d \"%s\"%s", __LINE__+1, __FILE__, R"(
#include <utility>
#include <string>

typedef const unsigned char* LibraryPiece;
struct LibraryItem
{
    std::pair<const char*const* /*begin*/, const char*const* /*end*/ > system_includes;
    std::pair<const LibraryPiece* /*begin*/, const LibraryPiece* /*end*/> library_pieces;
};

std::string GetLibPiece(LibraryPiece piece_locator);

#line 15 "data/libpieces.hh"
)");
    for(const auto& item: library_items)
        std::fprintf(fp, "extern const LibraryItem %s;\n", item.second.c_str());
}

void SaveStringsList(std::FILE* fp)
{
    std::fprintf(fp, "namespace\n{\n");
    std::fprintf(fp, "    const char* const system_includes[%u] = {\n", unsigned(system_includes_list.size()));
    for(std::size_t a=0; a<system_includes_list.size(); ++a)
        std::fprintf(fp, "        %s, // %u\n", MakeCString(system_includes_list[a]).c_str(), (unsigned)a);
    std::fprintf(fp, "    };\n");
    std::fprintf(fp, "    const LibraryPiece library_pieces[%u] = {\n", unsigned(library_pieces_list.size()));
    for(std::size_t a=0; a<library_pieces_list.size(); ++a)
        std::fprintf(fp, "        %s, // %u\n", library_pieces_list[a].c_str(), (unsigned)a);
    std::fprintf(fp, "    };\n}\n");

    for(const auto& item: library_items)
        std::fprintf(fp, "const LibraryItem %s { { system_includes+%u, system_includes+%u },\n"
                         "                       { library_pieces+%u, library_pieces+%u } };\n",
            item.second.c_str(),
            (unsigned)item.first.first.first, (unsigned)item.first.first.second,
            (unsigned)item.first.second.first, (unsigned)item.first.second.second );
}

template<typename T>
void BuildInclusions(T type, const std::string& lib_category)
{
    for(auto& f: files)
        for(auto& file: f.second)
            if(file.type == type && !file.tokens.empty())
            {
                std::vector<std::string> syshdr_list, pieces_list;
                std::set<std::string> syshdrs_included;
                std::set<std::string> inclusions_included; // contentnames
                std::set<std::string> includes_included; // filenames
                auto AddInclusion = [&](const std::string& contentname, unsigned /*contentsize*/)
                {
                    if(contentname.empty()) return;
                    if(inclusions_included.insert(contentname).second)
                        pieces_list.push_back("/*content_macro::*/%s"_f % contentname);
                };
                auto AddSysInclude = [&](const std::string& includename)
                {
                    if(includename.empty()) return;
                    if(syshdrs_included.insert(includename).second)
                        syshdr_list.push_back(includename);
                };
                std::function<void(const std::string&)> AddInclusions = [&](const std::string& filename)
                {
                    if(includes_included.find(filename) != includes_included.end()) return;
                    includes_included.insert(filename);
                    auto i = files.find(filename);
                    if(i == files.end())
                    {
                        fprintf(stderr, "Error: file %s (included from %s) not found\n",
                            filename.c_str(), f.first.c_str());
                        return;
                    }
                    for(const auto& file: i->second)
                    {
                        for(const auto& s: file.system_headers) AddSysInclude(s);
                        for(const auto& s: file.inclusions) AddInclusions(s);
                        AddInclusion(file.contentname, file.contentsize);
                    }
                };
                for(const auto& s: file.system_headers) AddSysInclude(s);
                for(const auto& s: file.inclusions) AddInclusions(s);
                AddInclusion(file.contentname, file.contentsize);

                auto library_item = std::make_pair(AddToList(system_includes_list, syshdr_list),
                                                   AddToList(library_pieces_list,  pieces_list));

                std::string library_item_name = Printf("%s_%s", lib_category, MakeTokenName(file.tokens[0], "_"));
                if(library_item_names.find(library_item_name) != library_item_names.end())
                    library_item_name += Printf("_%u", library_items.size());
                auto i = library_items.insert( {library_item, library_item_name} );
                library_item_name = i.first->second;
                library_item_names.insert(library_item_name);
                file.libraryitemname = library_item_name;
            }
}

void BuildInclusions()
{
    BuildInclusions(File::statement, "Stmt");
    BuildInclusions(File::function, "Func");
    BuildInclusions(File::none, "Macro");
}

void MakeNonStatements(std::FILE* out)
{
    // Make a list of tokens that may begin a function but never begin a statement
    std::set<std::string> good_set;

    // Add all function tokens
    for(const auto& f: files)
        for(const auto& file: f.second)
            if(file.type == File::function)
                for(const auto& s: file.tokens)
                    good_set.insert(s);
    // Delete all statement tokens
    for(const auto& f: files)
        for(const auto& file: f.second)
            if(file.type == File::statement)
                for(const auto& s: file.tokens)
                    good_set.erase(s);
    // Output the list
    for(const auto& s: good_set)
        std::fprintf(out, "case %s:\n", MakeTokenName(s).c_str());
}

class AutoGeneratedFile
{
public:
    explicit AutoGeneratedFile(const char* filename)
    {
        fp = std::fopen(filename, "wt");
        if(!fp)
        {
            std::perror(filename);
            std::exit(errno);
        }
        std::fprintf(fp, "/* This file is automatically generated. Do not edit. */\n");
    }
    ~AutoGeneratedFile()
    {
        std::fclose(fp);
    }
    AutoGeneratedFile(const AutoGeneratedFile&) = delete;
    AutoGeneratedFile& operator=(const AutoGeneratedFile&) = delete;

    std::FILE* GetFP() const { return fp; }
private:
    FILE* fp;
};

void BuildStateMachines()
{
    using namespace PatternElements;

    std::map< decltype(File().type),
    std::unordered_map< std::string/*token*/,
                        std::vector<std::shared_ptr<Base>>
            >         > roots_per_token;

    std::map< decltype(File().type), std::vector<std::shared_ptr<Base>> > roots_per_type;

    for(const auto& f: files)
        for(const auto& file: f.second)
            if(file.type != File::none && /*!file.pattern.empty() &&*/ !file.tokens.empty())
            {
                std::vector<std::shared_ptr<Base>> roots, optional_target;

                { auto n = Add<Dummy>(); roots.push_back(std::move(n)); }
                optional_target = roots;

                auto successful_end = Add<Dummy>(); successful_end->next = roots; roots.clear(); roots.push_back(successful_end);

                for(std::size_t p = file.pattern.size(); p-- > 0; )
                    switch(file.pattern[p].type)
                    {
                        case PatternElement::this_integer:
                            { auto n = Add<ThisInt>(file.pattern[p].info); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::this_string:
                            { auto n = Add<ThisStr>(file.pattern[p].info); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::file:
                            { // NumberExpr
                              { auto n = Add<NumberExpr>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }
                              auto alt = roots;
                              auto n = Add<Token>("HASHSYM");
                              n->next = std::move(roots); roots.clear();
                              roots.push_back( std::move(n) );

                              for(auto& p: alt) roots.push_back(std::move(p));
                              break; }
                        case PatternElement::var:
                            { auto n = Add<Var>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::array_var:
                            { auto n = Add<ArrayID>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::string :
                            { auto n = Add<StringExpr>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::numeric:
                            { auto n = Add<NumberExpr>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::non_array_expr:
                            { // NumberExpr
                              // or
                              // StringExpr
                              auto alternative_target = roots;
                              // Branch 1
                              { auto n = Add<NumberExpr>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }
                              // Branch 2
                              { auto n = Add<StringExpr>(); n->next = std::move(alternative_target); roots.push_back(std::move(n)); }
                              break; }
                        case PatternElement::string_constant:
                            { auto n = Add<StringConst>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::label:
                            { { auto n = Add<Label>();      n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }
                              break; }
                        case PatternElement::datapointer:
                            { auto n = Add<RestoreLabel>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::discard_alternatives:
                            { auto n = Add<Lock>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::token:
                            { // Token. Additionally, set optional_target when '('
                              { auto n = Add<Token>(file.pattern[p].info); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }
                              if(file.pattern[p].info == "CLOSEPARENS") optional_target = roots;
                              break; }
                        case PatternElement::specific_identifier:
                            { auto n = Add<ThisID>(file.pattern[p].info); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::automatic_string:
                            { auto n = Add<GenString>(file.pattern[p].info); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::automatic_integer:
                            { auto n = Add<GenNumber>(file.pattern[p].info); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::compact_strings:
                            { auto n = Add<Compacter>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); break; }
                        case PatternElement::optional_token:
                            { // Token followed by GenNumber(1)
                              // or
                              // GenNumber(0)
                              auto alternative_target = roots;
                              // Branch 1
                              { auto n = Add<GenNumber>("1"); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }
                              { auto n = Add<Token>(file.pattern[p].info); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }
                              // Branch 2
                              { auto n = Add<GenNumber>("0"); n->next = std::move(alternative_target); roots.push_back(std::move(n)); }
                              break; }
                        case PatternElement::optional_numeric:
                            { // NumberExpr
                              // or
                              // GenNumber(-1)
                              auto alternative_target = roots;
                              // Branch 1
                              { auto n = Add<NumberExpr>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }
                              // Branch 2
                              { auto n = Add<GenNumber>("-1"); n->next = std::move(alternative_target); roots.push_back(std::move(n)); }
                              break; }
                        case PatternElement::optional_numeric0:
                            { // NumberExpr
                              // or
                              // GenNumber(-1)
                              auto alternative_target = roots;
                              // Branch 1
                              { auto n = Add<NumberExpr>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }
                              // Branch 2
                              { auto n = Add<GenNumber>("0"); n->next = std::move(alternative_target); roots.push_back(std::move(n)); }
                              break; }
                        case PatternElement::optional_string:
                            { // Expression followed by StringType
                              // or
                              // GenString("")
                              auto alternative_target = roots;
                              // Branch 1
                              { auto n = Add<StringExpr>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }
                              // Branch 2
                              { auto n = Add<GenString>(""); n->next = std::move(alternative_target); roots.push_back(std::move(n)); }
                              break; }
                        case PatternElement::optional_tag:
                            for(const auto& o: optional_target) roots.push_back(o);
                            break;
                        case PatternElement::loop_tag:
                            { // Token(',') followed by roots.
                              // Do not add anything to "roots".

                              auto n = Add<Token>("COMMA");
                              n->jumps_backwards = true;
                              n->next = roots; // Do not use std::move here. This is an alternative branch to roots.

                              successful_end->next.insert( successful_end->next.begin(), std::move(n) );
                              break; }

                        case PatternElement::print_wu:
                        {
                            // Generate a loop where the entry is at state 3, and:
                            //
                            //        state 3:   ';' or ','     lead into state 4
                            //                   other          generates special token CRLF and finishes
                            //
                            //        state 4:   non_array_expr leads into state 3
                            //                   other         finishes

                            { auto dummy = Add<Dummy>(); dummy->next = roots; roots.clear(); roots.push_back(dummy); }

                            std::vector<std::shared_ptr<Base>> state3, state4;

                            auto semicolon = Add<Token>("SEMICOLON"); state3.push_back(semicolon);
                            auto comma     = Add<Token>("COMMA");     state3.push_back(comma);
                            auto crlf      = Add<GenPrintCRLF>();     state3.push_back(crlf); crlf->next = roots;

                            auto num_expr  = Add<NumberExpr>(); state4.push_back(num_expr);
                            auto str_expr  = Add<StringExpr>(); state4.push_back(str_expr);
                            for(auto& p: roots)                 state4.push_back(p);

                            num_expr->jumps_backwards = true;
                            str_expr->jumps_backwards = true;

                            semicolon->next = state4;
                            comma->next     = state4;
                            num_expr->next  = state3;
                            str_expr->next  = state3;
                            roots = std::move(state3);

                            { auto dummy = Add<Dummy>(); dummy->next = roots; roots.clear(); roots.push_back(dummy); }
                            break;
                        }
                        case PatternElement::print_wf:
                        case PatternElement::print_wp:
                        {
                            // Generate a loop where the entry is at state 0 (for wp) or 1 (for wf), and:
                            //
                            //  state 0:    SPC (N)  -> state2  (GenPrintSPC($1))
                            //              TAB (N)  -> state2  (GenPrintTAB($1))
                            //              ;        -> state1
                            //              ,        -> state1  (GenPrintNextTAB)
                            //              STR$ (N) -> state2  (GenString(" "), $1)
                            //              _STR$(N) -> state2  $1
                            //              S        -> state2  ($1)
                            //              N        -> state2  (GenString(" "), $1, GenString(" "))
                            //              other    -> end     (GenPrintCRLF)

                            { auto dummy = Add<Compacter>(); dummy->next = roots; roots.clear(); roots.push_back(dummy); }

                            std::vector<std::shared_ptr<Base>> state0,state1,state2,state5;

                            auto spc_end   = Add<GenPrintSPC>();
                            auto spc_close = Add<Token>("CLOSEPARENS"); spc_close->next.push_back(spc_end);
                            auto spc_expr  = Add<NumberExpr>();         spc_expr->next.push_back(spc_close);
                            auto spc_open  = Add<Token>("OPENPARENS");  spc_open->next.push_back(spc_expr);
                            auto spc       = Add<Token>("SPC");         spc->next.push_back(spc_open);
                            state0.push_back(spc);
                            state1.push_back(spc);
                            state2.push_back(spc);
                            state5.push_back(spc);

                            auto tab_end   = Add<GenPrintTAB>();
                            auto tab_close = Add<Token>("CLOSEPARENS"); tab_close->next.push_back(tab_end);
                            auto tab_expr  = Add<NumberExpr>();         tab_expr->next.push_back(tab_close);
                            auto tab_open  = Add<Token>("OPENPARENS");  tab_open->next.push_back(tab_expr);
                            auto tab       = Add<Token>("TAB");         tab->next.push_back(tab_open);
                            state0.push_back(tab);
                            state1.push_back(tab);
                            state2.push_back(tab);
                            state5.push_back(tab);

                            auto strs_close = Add<Token>("CLOSEPARENS");
                            auto strs_expr  = Add<NumberExpr>();        strs_expr->next.push_back(strs_close);
                            auto strs_open  = Add<Token>("OPENPARENS"); strs_open->next.push_back(strs_expr);
                            auto strs_autogen = Add<GenString>(" ");    strs_autogen->next.push_back(strs_open);
                            auto strs       = Add<Token>("STR_S");      strs->next.push_back(strs_autogen);
                            state0.push_back(strs);
                            state1.push_back(strs);
                            state2.push_back(strs);
                            state5.push_back(strs);

                            auto semicolon = Add<Token>("SEMICOLON");
                            state0.push_back(semicolon);
                            state1.push_back(semicolon);
                            state2.push_back(semicolon);

                            auto comma_end = Add<GenPrintNextTAB>();
                            auto comma     = Add<Token>("COMMA");      comma->next.push_back(comma_end);
                            state0.push_back(comma);
                            state1.push_back(comma);
                            state2.push_back(comma);

                            auto num_expr_end   = Add<GenString>(" ");
                            auto num_expr       = Add<NumberExpr>();  num_expr->next.push_back(num_expr_end);
                            auto num_expr_begin = Add<GenString>(" "); num_expr_begin->next.push_back(num_expr);
                            state0.push_back(num_expr_begin);
                            state1.push_back(num_expr_begin);
                            state2.push_back(num_expr_begin);
                            state5.push_back(num_expr_begin);

                            auto str_expr  = Add<StringExpr>();
                            state0.push_back(str_expr);
                            state1.push_back(str_expr);
                            state2.push_back(str_expr);
                            state5.push_back(str_expr);

                            auto crlf      = Add<GenPrintCRLF>();     crlf->next = roots;
                            state0.push_back(crlf);
                            state2.push_back(crlf);
                            for(auto& p: roots) state1.push_back(p);

                            tab_end->jumps_backwards = true;
                            spc_end->jumps_backwards = true;
                            strs_close->jumps_backwards = true;
                            semicolon->jumps_backwards = true;
                            comma_end->jumps_backwards = true;
                            str_expr->jumps_backwards = true;
                            num_expr_end->jumps_backwards = true;

                            /* FIXME: In state1, generate warning "Run-in expression (expected ';' or ',' between expressions)"
                             *        if SPC,TAB,STR$,stringexpr or numexpr were matched
                             */
                            spc_end->next    = state2;
                            tab_end->next    = state2;
                            semicolon->next  = state1;
                            comma_end->next  = state1;
                            strs_close->next = state2;
                            str_expr->next   = state2;
                            num_expr_end->next = state2;

                            if(file.pattern[p].type == PatternElement::print_wp)
                                roots = std::move(state0); // PRINT
                            else
                                roots = std::move(state5); // PRINT #,

                            { auto dummy = Add<Dummy>(); dummy->next = roots; roots.clear(); roots.push_back(dummy); }

                            break;
                        }
                    }

                successful_end->next.push_back(Add<Dummy>());

                // Add a dummy step in the beginning to work as a placeholder for itemdescription,
                // to improve code-sharing.
                { auto n = Add<Dummy>(); n->next = std::move(roots); roots.clear(); roots.push_back(std::move(n)); }

                for(auto& r: roots)
                {
                    std::string namepattern = file.namepattern;
                    if(namepattern.empty())
                    {
                        std::string Pattern = file.type == File::statement ? "B_Stmt%s($*)" : "B_Func%s($*)";
                        namepattern = Printf(Pattern, MakeTokenName(file.tokens[0], "_"));
                    }
                    r->itemdescription = (file.type == File::function)
                        ? Printf("&%s, %s, %s, %s" , file.libraryitemname , MakeCString(namepattern)
                                                   , MakeTokenName(file.tokens[0])
                                                   , (file.string_function ? "true" : "false"))
                        : Printf("&%s, %s, %s"     , file.libraryitemname , MakeCString(namepattern),
                                                     MakeTokenName(file.tokens[0]));
                }

                /* Save this root as an alternative way of handling this particular token
                 * in one of the contexts: statements or functions
                 */
                auto& t = roots_per_token[file.type][file.tokens[0]];
                t.insert(t.end(), std::make_move_iterator(roots.begin()),
                                  std::make_move_iterator(roots.end()) );
                roots.clear();
            }

    for(auto& r: roots_per_token)
    {
        std::vector<std::shared_ptr<Base>> roots;
        for(auto& r2: r.second)
        {
            std::shared_ptr<Base> n = Add<Token>( r2.first );
            n->next = std::move(r2.second);
            roots.push_back( std::move(n) );
        }
        r.second.clear();
        roots_per_type[r.first] = std::move(roots);
    }
    roots_per_token.clear();

    for(auto& r: roots_per_type)
    {
        //std::printf("Before optimization:\n");
        //DebugPrintTree(r.second, 0, 0); // Dump

        while(MergeIdenticalSiblings(r.second)) {}
        while(MergeIdenticalTrees(r.second, r.second)) {}

        //std::printf("After optimization:\n");
        //DebugPrintTree(r.second, 0, 0); // Dump
    }

    //std::printf("After optimization:\n");
    //for(auto& r: roots_per_type) DebugPrintTree(r.second, 0, 0); // Dump

    for(auto& r: roots_per_type) // r.first = statement or function
    {
        std::map<unsigned, std::shared_ptr<Base>> trees;
        std::set<unsigned> done_cases;
        std::map<unsigned, unsigned> num_references;
        CollectUniqueTrees(r.second, trees, num_references);
        std::unordered_map<std::string, std::string> realizations;
        std::unordered_map<std::string, unsigned> realization_gosubs;
        std::unordered_map<std::string, unsigned> libmodels;
        std::set<PatternElements::category> handled_types;

        const char* out_filename = r.first == File::statement ? "data/stmt_parser.hh" : "data/func_parser.hh";

        std::stringstream phase0; // Global scope
        std::stringstream phase1; // Begin of function
        std::stringstream phase2; // Inside switch-case
        std::stringstream phase3; // After switch-case

        auto RealizationGoto = [&realizations,&realization_gosubs]
                               (const std::string& what, bool important) -> std::string
        {
            if(important)
            {
                auto r2 = realization_gosubs.insert({what, realization_gosubs.size()});
                //auto r = realizations.insert({what, "NextAlternativeWithRealization%u"_f % realizations.size()});
                //return "goto " + r.first->second;
                //return "if(p.RealizationGosub(%u)) goto %s"_f % r2.first->second % r.first->second;
                return "if(RealizationGosub(%u)) { realization = %s; return false; }"_f % r2.first->second % what;
            }
            else
            {
                auto r2 = realization_gosubs.insert({what, realization_gosubs.size()});
                return "if(RealizationGosub(%u)) return false"_f % r2.first->second;
            }
        };
        auto AddLibModel = [&libmodels](const std::string& model) -> std::string
        {
            auto i = libmodels.insert({model, libmodels.size()});
            return Printf("&libmodels[%u]; // %s", i.first->second, model);
        };

        std::function<void(std::ostream&, const std::shared_ptr<Base>&, bool)> PrintTree =
            [&num_references, &PrintTree, &RealizationGoto, &AddLibModel, &handled_types,&phase0]
            (std::ostream& out, const std::shared_ptr<Base>& p, bool force)
            {
                if(num_references[p->id] > 1 && !force)
                {
                    out << "    goto L%u;\n"_f % p->id;
                    return;
                }

                switch(p->type)
                {
                    case category::Int:
                        out << "    if(!p.HandleThisInteger(%s)) goto NextAlternative;\n"_f % p->extra;
                        if(handled_types.insert(p->type).second) phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    template<typename T>
    bool HandleThisInteger(T&& value)
    {
        if(!GetToken(NUMBER)) { return false; }
        if(scan.GetInfo().number != value) { )"<<RealizationGoto("scan.GetInfo().str", true)<<R"(; }
        return true;
    })""\n";
                        break;
                    case category::Str:
                        out << "    if(!p.HandleThisString(*this, %s)) goto NextAlternative;\n"_f % MakeCString(p->extra);
                        if(handled_types.insert(p->type).second) phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    template<typename T>
    bool HandleThisString(T& parser, const char* str)
    {
        if(!parser.ParseExpr(scan)) { if(RealizationGosub(-1)) return false; libitem.AddStrParam(""); }
        else { if(IsCurrentNum())    { )"<<RealizationGoto("\"numeric expression\"", true)<<R"(; }
        else   if(IsCurrentNotStr()) { )"<<RealizationGoto("\"non-string expression\"", true)<<R"(; }
        else   if(!ctx.exp_result->is_const())   { )"<<RealizationGoto("\"non-constant string expression\"", true)<<R"(; }
        else   if(UCase(scan.GetInfo().str) != str) { )"<<RealizationGoto("scan.GetInfo().str", true)<<R"(; } }
        return true;
    })""\n";
                        break;
                    case category::V:
                        out << "    if(!p.HandleVarTarget(*this)) goto NextAlternative;\n";
                        if(handled_types.insert(p->type).second) phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    template<typename T>
    bool HandleVarTarget(T& parser)
    {
        if(!parser.var_target.parse(scan)) { if(RealizationGosub(-1)) return false; libitem.AddParam<expr_number>('V', 0); }
        else libitem.AddCurrentVarParam();
        return true;
    })""\n";
                        break;
                    case category::A:
                        out << "    if(!p.HandleArrayIdentifier()) goto NextAlternative;\n";
                        if(handled_types.insert(p->type).second) phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    bool HandleArrayIdentifier()
    {
        if(!GetToken(IDENTIFIER))
            { if(RealizationGosub(-1)) return false; libitem.AddParam<expr_number>('V', 0); }
        else { const auto arrayname = scan.GetInfo().str;
               VarContext c = FindVariableFromScope(arrayname, true);
               if(!c.info) { )"<<RealizationGoto(R"("non-array identifier \"" + scan.GetInfo().str + "\"")", false)<<R"(;
                             libitem.AddParam<expr_number>('V', 0); }
               else libitem.AddArrayParam(scan.GetLoc(), arrayname, c.info->type); }
        return true;
    })""\n";
                        break;
                    case category::ThisID:
                        out << "    if(!p.HandleThisID(%s)) goto NextAlternative;\n"_f % MakeCString(p->extra);
                        if(handled_types.insert(p->type).second) phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    bool HandleThisID(const char* str)
    {
        if(!GetToken(IDENTIFIER)) { return false; }
        if(UCase(scan.GetInfo().str) != str) { )"<<RealizationGoto("scan.GetInfo().str", true)<<R"(; }
        return true;
    })""\n";
                        break;
                    case category::L:
                        out << "    if(!anylabeltarget.parse(scan)) { goto NextAlternative; }\n"
                               "    p.libitem.AddCurrentLblParam();\n";
                        break;
                    case category::RL:
                        out << "    if(!anylabeltarget.parse(scan)) { goto NextAlternative; }\n"
                               "    (dynamic_cast<expr_label*>(&*ctx.exp_result))->set_restore();\n"
                               "    p.libitem.AddCurrentLblParam();\n";
                        break;
                    case category::TK:
                        out << "    if(!p.HandleToken(%s)) goto NextAlternative;\n"_f % p->extra;
                        if(handled_types.insert(p->type).second) phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    bool HandleToken(QBtoken token)
    {
        if(!GetToken(token)) { if(RealizationGosub(-1)) return false; }
        alternatives.clear();
        return true;
    })""\n";
                        break;
                    case category::Lock:
                        out << "    p.alternatives.clear();\n";
                        break;
                    case category::XS:
                        out << "    if(!p.HandleStringExpression(*this)) goto NextAlternative;\n";
                        if(handled_types.insert(p->type).second) phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    template<typename T>
    bool HandleStringExpression(T& parser)
    {
        if(!parser.ParseExpr(scan)) { if(RealizationGosub(-1)) return false; libitem.AddStrParam(""); }
        else { if(IsCurrentNum())    { )"<<RealizationGoto("\"numeric expression\"", false)<<R"(; }
        else   if(IsCurrentNotStr()) { )"<<RealizationGoto("\"non-string expression\"", false)<<R"(; }
        libitem.AddCurrentStrParam(); }
        return true;
    })""\n";
                        break;
                    case category::XN:
                        out << "    if(!p.HandleNumericExpression(*this)) goto NextAlternative;\n";
                        if(handled_types.insert(p->type).second) phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    template<typename T>
    bool HandleNumericExpression(T& parser)
    {
        if(!parser.ParseExpr(scan)) { if(RealizationGosub(-1)) return false; libitem.AddIntParam(-1); }
        else { if(IsCurrentStr())    { )"<<RealizationGoto("\"string expression\"", false)<<R"(; }
        else   if(IsCurrentNotNum()) { )"<<RealizationGoto("\"non-numeric expression\"", false)<<R"(; }
        libitem.AddCurrentNumParam(); }
        return true;
    })""\n";
                        break;
                    case category::SC:
                        out << "    if(!p.HandleStringConstant(*this)) goto NextAlternative;\n";
                        if(handled_types.insert(p->type).second) phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    template<typename T>
    bool HandleStringConstant(T& parser)
    {
        if(!parser.ParseExpr(scan)) { if(RealizationGosub(-1)) return false;; libitem.AddStrParam(""); }
        else { if(IsCurrentNum())    { )"<<RealizationGoto("\"numeric expression\"", true)<<R"(; }
        else   if(IsCurrentNotStr()) { )"<<RealizationGoto("\"non-string expression\"", true)<<R"(; }
        else   if(!ctx.exp_result->is_const())   { )"<<RealizationGoto("\"non-constant string expression\"", true)<<R"(; }
        libitem.AddCurrentStrParam(); }
        return true;
    })""\n";
                        break;
                    case category::GS:
                        out << "    p.libitem.AddStrParam(%s);\n"_f % MakeCString(p->extra);
                        break;
                    case category::CPC:
                        out << "    p.CompactStringConstants();\n";
                        break;
                    case category::PRN:
                        out << "    p.libitem.AddSpecialPrintFunction(scan.GetLoc(), %s);\n"_f % p->extra;
                        break;
                    case category::GN:
                        out << "    p.libitem.AddIntParam(%s);\n"_f % p->extra;
                        break;
                    case category::Dummy:
                        break;
                }
                if(!p->itemdescription.empty())
                {
                    out << "    p.libitem.model = %s\n"_f % AddLibModel(p->itemdescription);
                }
                if(p->next.empty())
                    out << "    goto Accepted;\n";

                bool can_fail = false;
                for(const auto& r: p->next)
                    if(r->type != category::Dummy
                    && r->type != category::GS
                    && r->type != category::GN)
                        can_fail = true;
                if(can_fail)
                    out << "    p.SetExpectation(" << MakeCString(MakeExpectation(p->next)) << ");\n";

                for(std::size_t n = p->next.size(); n-- > 0; )
                {
                    if(n > 0)
                    {
                        out << "    PushAlternative(%u);\n"_f % p->next[n]->id;
                        num_references[p->next[n]->id] += 2;
                    }
                    else
                    {
                        PrintTree(out, p->next[n], false);
                    }
                }
            };

        phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
struct LibModel
{
    const LibraryItem* libitem;
    const char*        namepattern;
    QBtoken            token;
)" << (r.first == File::function ? "    bool strtype;" : "") << R"(
};
struct LibItemResult
{
    const LibModel*    model = nullptr;
    std::vector<exprp> params;
    std::string        paramtypes;
#if USE_COMPUTED_GOTO!=0
    void*              alternative_num;
#else
    int                alternative_num;
#endif

    void AddCurrentParam(char type)
    {
        params.push_back(std::move(ctx.exp_result));
        paramtypes += type;
    }
    void AddCurrentLblParam() { AddCurrentParam('L'); }
    void AddCurrentNumParam() { AddCurrentParam('N'); }
    void AddCurrentStrParam() { AddCurrentParam('S'); }
    void AddCurrentVarParam() { AddCurrentParam('V'); }

    template<typename E, typename ...T>
    void AddParam(char type, T&&... rest)
    {
        params.push_back(exprp( new E(std::forward<T>(rest)...) ));
        paramtypes += type;
    }
    void AddIntParam(int e)
    {
        AddParam<expr_number>('N', e);
    }
    void AddStrParam(const char* str)
    {
        AddParam<expr_string>('S', str);
    }

    void AddSpecialPrintFunction(const LexLocation& lexloc, QBtoken tok)
    {
        // Options: SPC numexpr   (spc function)
        //          TAB numexpr   (tab function)
        //          CRLF          (newline)
        //          COLONCHAR     (next tab)
        switch(tok)
        {
            default:;
            case CRLF:
            case COLONCHAR:
                AddParam<expr_builtin_string>('S', lexloc, tok);
                break;
            case SPC:
            case TAB:
                exprp e = std::move(params.back());
                params.pop_back();
                paramtypes.pop_back();
                AddParam<expr_builtin_string>('S', lexloc, tok, std::move(e));
        }
    }

    void AddArrayParam(const LexLocation& lexloc, const std::string& arrayname, TypeP type)
    {
        expr_var* v = new expr_var(lexloc, arrayname);
        v->set_type(type);
        v->set_basetype(type);
        v->setwholearray();
        params.push_back(exprp(v));
        paramtypes += 'A';
    }
};

struct Expectation
{
    LexLocation lexloc;
    const char* what = nullptr;
};

struct Alternative
{
    iterator_t  it;
    std::size_t params_length;
    Expectation exp;
    decltype(LibItemResult().alternative_num) num;

    template<typename T>
    Alternative(T&& n,std::size_t l, iterator_t i, const Expectation& e) : it(i),params_length(l),exp(e),num(n) {}

    Alternative(const Alternative& ) = delete;
    Alternative(Alternative&& ) = default;
};

static bool IsCurrentStr() { return ctx.exp_result->is_string().is_true(); }
static bool IsCurrentNum() { return ctx.exp_result->is_num().is_true(); }
static bool IsCurrentNotStr() { return ctx.exp_result->is_string().is_false(); }
static bool IsCurrentNotNum() { return ctx.exp_result->is_num().is_false(); }

struct p
{
    LibItemResult libitem;
    Expectation expectation;
    std::string realization;
    std::vector<Alternative> alternatives;
    scanner_t& scan;

    p(scanner_t& s): scan(s) {}

    /* Realize: Fill in "realization", which is information of what the scanner
     *          actually encountered, as opposed to the "expectation".
     */
    void Realize(bool force = false)
    {
        if(realization.empty() || force)
        {
            if(scan.eof())
                realization = "end of file";
            else
            {
                auto i = scan.pos();
                realization = GetTokenName(scan.get());
                scan.revert(i);
            }
        }
    };

    void CompactStringConstants()
    {
        auto& params     = libitem.params;
        auto& paramtypes = libitem.paramtypes;
        for(std::size_t a=0; a+1<params.size(); )
        {
            auto s1 = dynamic_cast<expr_string*> (&*params[a+0]);
            auto s2 = dynamic_cast<expr_string*> (&*params[a+1]);
            if(s1 && s2)
            {
                params[a].reset( new expr_string(s1->get() + s2->get()) );
                params.erase(params.begin()+a+1, params.begin()+a+2);
                paramtypes.erase(a+1, 1);
            } else ++a;
        }
    }

    bool GetToken(QBtoken t)
    {
        if(scan.eof()) return false;
        if(scan.get() == t) return true;
        scan.unget_one();
        return false;
    }

    void SetExpectation(const char* s)
    {
        expectation.lexloc = scan.GetLoc();
        expectation.what   = s;
    }

    template<typename T>
    void PushAlternativeDo(T&& value)
    {
        alternatives.emplace_back(std::forward<T>(value), libitem.params.size(), scan.pos(), expectation);
    }
)";

        phase1 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
p p(scan);

#if USE_COMPUTED_GOTO!=0
  #define PushAlternative(n) p.PushAlternativeDo(&& L##n)
#else
  #define PushAlternative(n) do { p.PushAlternativeDo(n); if(false) goto L##n; } while(0)
#endif
)";
        phase2 << "$LINE$\n";
        for(const auto& p: r.second) // switch(token)
        {
            phase2 << "case %s:\n"_f % MakeTokenName(p->extra);

            bool can_fail = false;
            for(const auto& r: p->next)
                if(r->type != category::Dummy
                && r->type != category::GS
                && r->type != category::GN)
                    can_fail = true;
            if(can_fail)
                phase2 << "    p.SetExpectation(" << MakeCString(MakeExpectation(p->next)) << ");\n";
            for(std::size_t n = p->next.size(); n-- > 0; )
            {
                if(n > 0)
                {
                    phase2 << "    PushAlternative(%u);\n"_f % p->next[n]->id;
                    num_references[p->next[n]->id] += 2;
                }
                else
                {
                    PrintTree(phase2, p->next[n], false);
                }
            }

            trees.erase(p->id);
        }

        phase3 <<
            "#line " << (__LINE__+1) << " \"" __FILE__ R"("
AltSwitch:
    #if USE_COMPUTED_GOTO!=0
    goto *p.libitem.alternative_num;
    #else
    switch(p.libitem.alternative_num)
    #endif
    {
)";

        phase3 << "$LINE$\n";
        for(;;)
        {
            bool done_something = false;
            for(const auto& p: trees) // switch(alternative_num)
                if(num_references[p.first] > 1 && done_cases.find(p.first) == done_cases.end())
                {
                    done_cases.insert(p.first);
                    phase3 << "#if USE_COMPUTED_GOTO==0\n"
                              "case %u:\n"
                              "#endif\n"
                              "L%u:\n"_f % p.first % p.first;
                    PrintTree(phase3, p.second, true);
                    phase3 << "// break; not necessary\n";
                    done_something = true;
                }
            if(!done_something) break;
        }
        phase3 <<
            "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    }
NextAlternative:
    if(p.alternatives.empty())
    {
        p.Realize();
        if(p.expectation.what)
        {
            yyerror("Expected: %s; got %s"_f % p.expectation.what % p.realization, p.expectation.lexloc);
        }
        else
        {
            yyerror("Parse error in %s; before or at %s"_f % GetTokenName(tok) % p.realization, lexloc);
        }
        p.realization.clear();
        return true;
    }
    p.realization.clear();
    { const auto& a = p.alternatives.back();
      p.libitem.alternative_num = a.num;
      p.libitem.params.resize( a.params_length );
      p.libitem.paramtypes.resize( a.params_length );
      p.expectation = a.exp;
      scan.revert( a.it ); }
    p.alternatives.pop_back();
    goto AltSwitch;
)";
        // Create the NextAlternativeWithRealization labels
        if(!realizations.empty())
        {
            phase3 << "$LINE$\n";
            for(const auto& real: realizations)
                phase3 << real.second << ":\n    p.realization = " << real.first << ";\n    goto NextAlternativeWithRealization;\n";
        }
        phase3 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
Accepted:
    assert(p.libitem.model != nullptr);
)";
        if(r.first == File::statement)
        {
            phase3 <<
            "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    { auto sls = new stmt_lib_stmt(lexloc, p.libitem.model->token, p.libitem.paramtypes);
      sls->set_model( p.libitem.model->libitem );
      sls->set_params( std::move(p.libitem.params) );
      sls->set_namepattern( std::move(p.libitem.model->namepattern) );
      SetStmt( stmtp(sls) ); }
)";
        }
        else
        {
            phase3 <<
            "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    ctx.exp_lvalue = false;
    if(p.libitem.model->strtype)
    { auto ebf = new expr_builtin_string(lexloc, p.libitem.model->token, p.libitem.paramtypes);
      ebf->set_model( p.libitem.model->libitem );
      ebf->set_params( std::move(p.libitem.params) );
      ebf->set_namepattern( std::move(p.libitem.model->namepattern) );
      SetExpr( exprp(ebf) ); }
    else
    { auto ebf = new expr_builtin_numeric(lexloc, p.libitem.model->token, p.libitem.paramtypes);
      ebf->set_model( p.libitem.model->libitem );
      ebf->set_params( std::move(p.libitem.params) );
      ebf->set_namepattern( std::move(p.libitem.model->namepattern) );
      SetExpr( exprp(ebf) ); }
)";
        }
        phase3 <<
            "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    return true;
#undef PushAlternative
)";

        phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
    // RealizationGosubs are used for reporting errors, but with error recovery (parsing will continue)
    bool RealizationGosub(int which)
    {
        if(!alternatives.empty() || !expectation.what) return true;
        switch(which)
        {
)";
        phase0 << "$LINE$\n";
        for(const auto& real: realization_gosubs)
            phase0 << "            case %u: realization = %s; break;\n"_f % real.second % real.first;
        phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
            default:
                Realize(true);
                // If the next token is e.g. NUMBER or IDENTIFIER or similar,
                // keep it waiting for the next element. If it's a symbol such
                // as ',' or ';', eat it as garbage.
                // However, don't eat a ')' because those are rather important.
                if(realization[0] == '\'' && realization != "')'") scan.get();
        }
        yyerror("Expected: %s; got %s"_f % expectation.what % realization, expectation.lexloc);
        return false;
    }
};
)";
        std::vector<std::string> libmodel_struct(libmodels.size());
        phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
const LibModel libmodels[)" << libmodels.size() << R"(] =
{
)";
        for(const auto& m: libmodels) libmodel_struct[m.second] = m.first;
        phase0 << "$LINE$\n";
        for(std::size_t n=0; n<libmodel_struct.size(); ++n)
            phase0 << "    { " << libmodel_struct[n] << " } /* " << n << " */,\n";

        phase0 << "#line " << (__LINE__+1) << " \"" __FILE__ R"("
};
)";
        AutoGeneratedFile f(out_filename);
        unsigned line = 2;
        auto CopyStream = [&f,&line,out_filename] (std::stringstream& source, int phase)
        {
            auto fp = f.GetFP();
            ++line; std::fprintf(fp, "#if PARSE_PHASE==%d\n", phase);
            while(source.good())
            {
                std::string tmp;
                std::getline(source, tmp);
                if(!source.good()) break;
                if(tmp == "$LINE$")
                    { ++line; std::fprintf(fp, "#line %u \"%s\"\n", line, out_filename); }
                else
                    { ++line; std::fprintf(fp, "%s\n", tmp.c_str()); }
            }
            ++line; std::fprintf(fp, "#endif /* phase %d */\n", phase);
        };
        CopyStream(phase0, 0);
        CopyStream(phase1, 1);
        CopyStream(phase2, 2);
        CopyStream(phase3, 3);
    }
}

} // end anonymous namespace

int main(int argc, char** argv)
{
    for(int a=1; a<argc; ++a)
    {
        std::string filename = argv[a];
        std::FILE* fp = fopen(filename.c_str(), "rb");
        if(!fp)
        {
            std::perror(filename.c_str());
            continue;
        }
        char Buf[4096];

        File current_file;
        bool file_blank = true;

        unsigned linenumber = 1;
        for(; (std::fgets(Buf, sizeof(Buf), fp)); ++linenumber)
        {
            if(std::strncmp(Buf, "//$TOKEN", 8) == 0)
            {
                if(!file_blank)
                {
                    files[filename].push_back( std::move(current_file) );
                    current_file = File{};
                }
                file_blank = false;
                char* p = Buf+8;
                while(*p == ' ' || *p == '\t') ++p;
                char* begin = p;
                while(*p != '\r' && *p != '\n' && *p)
                {
                    if(*p == ' ' || *p == '\t')
                    {
                        if(p > begin)
                        {
                            current_file.tokens.push_back( std::string(begin,p) );
                            all_tokens.insert( std::string(begin,p) );
                        }
                        begin = p+1;
                    }
                    ++p;
                }
                if(p > begin)
                {
                    current_file.tokens.push_back( std::string(begin,p) );
                    all_tokens.insert( std::string(begin,p) );
                }
                if(current_file.tokens.size() == 2)
                {
                    std::string a = current_file.tokens[0], b = current_file.tokens[1];
                    std::string pair_token = a + " " + b;
                    current_file.tokens.clear();
                    current_file.tokens.push_back(pair_token);
                    pair_tokens[pair_token] = {a, b};
                }
                continue;
            }
            if(!*Buf || ((*Buf == '\r' || *Buf == '\n') && current_file.content.empty()))
            {
                continue;
            }
            file_blank = false;
            if(std::strncmp(Buf, "//$FUNCTION", 11) == 0)
            {
                std::fprintf(stderr, "$FUNCTION is obsolete. Use $NUM_FUNCTION or $STR_FUNCTION please!\n");
                continue;
            }
            if(std::strncmp(Buf, "//$NUM_FUNCTION", 15) == 0
            || std::strncmp(Buf, "//$STR_FUNCTION", 15) == 0)
            {
                char* p = Buf+15;
                while(*p == ' ' || *p == '\t') ++p;
                char* begin = p;
                while(*p != '\r' && *p != '\n' && *p) ++p;
                current_file.type = File::function;
                current_file.pattern = TranslatePattern(std::string(begin,p));
                current_file.string_function = Buf[3] == 'S';
                continue;
            }
            if(std::strncmp(Buf, "//$STATEMENT", 12) == 0)
            {
                char* p = Buf+12;
                while(*p == ' ' || *p == '\t') ++p;
                char* begin = p;
                while(*p != '\r' && *p != '\n' && *p) ++p;
                current_file.type = File::statement;
                current_file.pattern = TranslatePattern(std::string(begin,p));
                continue;
            }
            if(std::strncmp(Buf, "//$NAME", 7) == 0)
            {
                char* p = Buf+7;
                while(*p == ' ' || *p == '\t') ++p;
                char* begin = p;
                while(*p != '\r' && *p != '\n' && *p) ++p;
                current_file.namepattern = std::string(begin,p);
                continue;
            }
            if(std::strncmp(Buf, "// ", 3) == 0)
            {
                // Ignore comment lines
                continue;
            }
            if(std::strncmp(Buf, "#include <", 10) == 0)
            {
                char* begin = Buf+10, *p = Buf+10;
                while(*p != '\r' && *p != '\n' && *p != '>' && *p) ++p;
                current_file.system_headers.push_back( std::string(begin,p) );
                continue;
            }
            if(std::strncmp(Buf, "#include \"", 10) == 0)
            {
                char* p = Buf+10;
                while(*p == ' ' || *p == '\t') ++p;
                char* begin = p;
                while(*p != '\r' && *p != '\n' && *p != '"' && *p) ++p;
                current_file.inclusions.push_back( std::string(begin,p) );
                continue;
            }
            if(current_file.content.empty())
                current_file.first_line = linenumber;
            current_file.content += Buf;
        }
        std::fclose(fp);

        if(!file_blank)
            files[filename].push_back( std::move(current_file) );
    }

    all_tokens.insert("SPC");
    all_tokens.insert("TAB");

    { AutoGeneratedFile f("data/lextokens.inc"); MakeTokenLexingList(f.GetFP()); }
    { AutoGeneratedFile f("data/lexpairs.inc"); MakePairTokenLexingList(f.GetFP()); }
    { AutoGeneratedFile f("data/lexlist.inc"); MakeTokenEnumList(f.GetFP()); }
    { AutoGeneratedFile f("data/lexnames.inc"); MakeTokenNamesList(f.GetFP()); }
    { AutoGeneratedFile cf("data/libpieces.cc"); MakeContentList(cf.GetFP()); // Also generates .contentname for each item
     // Leave cf open, we will add to it after this function call.
     BuildInclusions();
     SaveStringsList(cf.GetFP());
} // close cf
    { AutoGeneratedFile f("data/libpieces.hh"); MakeContentHeader(f.GetFP()); }

    { AutoGeneratedFile f("data/nonstatements.hh"); MakeNonStatements(f.GetFP()); }

    BuildStateMachines();
}
