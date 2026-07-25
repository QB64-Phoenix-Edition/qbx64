#ifdef __GNUC__
 #define USE_COMPUTED_GOTO 1
 //#define USE_COMPUTED_GOTO 0
 /* clang++: 48 seconds without computed goto, 42 seconds with it */
 /* g++:     45 seconds without computed goto, 48 seconds with it */
#else
 #define USE_COMPUTED_GOTO 0
#endif

#include "blocksetting"

#include "expr.hh"
#include "binding.hh"
#include "stmt.hh"

#include "lexer.hh"
#include "tokens.hh"
#include "compile.hh"

#include "dprintf.hh"

//#define PARSER_DEBUG

#include "parser.hh"
#include "parser_framework.hh"
#include "parser_lexiterator.hh"

#include "util.hh"
#include "data/libpieces.hh"

#include <assert.h>

typedef Lex<QBtoken>::iterator iterator_t;
typedef scanner<iterator_t> scanner_t;

class QB_parser;

unsigned option_base = 0;

namespace
{
    const SubRoutine* in_sub = 0;
    bool in_block   = false;
    bool in_shortif = false;
    bool in_block_inside_shortif = false;
    bool first_statement_on_line = true;

    bool in_doloop  = false; // For EXITDO
    bool in_fornext = false; // For EXITFOR
    std::string current_exitdo_label;
    std::string current_exitfor_label;
    std::string current_exitsub_label;
    std::size_t ExitLabelCounter = 0;

    std::string CreateExitLabel()
    {
        return "L_Exit" + std::to_string(ExitLabelCounter++);
    }

    struct CoordType
    {
        bool step;
        exprp x,y;
    };
    CoordType coord_res;

    struct Context
    {
        bool  exp_lvalue;
        exprp exp_result;
        stmtp stm_result;
        TypeP typ_result;
    };
    Context ctx;
    std::list<Context> saved_contexts;

    void SetExpr(exprp&& new_res)
    {
        ctx.exp_result = std::move(new_res);
        OptimizeExprp(ctx.exp_result);
    }
    void SetStmt(stmtp&& new_stm)
    {
        if(new_stm && ctx.stm_result)
        {
            // Find the first statement in the chain of new_stm,
            // and set ctx.stm_result as the "prev" of that first statement.
            stmt* first = new_stm.get();
            for(;;)
            {
                stmt* prev_of_that = first->get_prev().get();
                if(!prev_of_that) break;
                first = prev_of_that;
            }
            first->set_prev( std::move(ctx.stm_result) );
        }
        ctx.stm_result = std::move(new_stm);
    }
    void SetStmt(stmtp&& new_stm, stmtp&& prev)
    {
        ctx.stm_result = std::move(prev);
        SetStmt( std::move(new_stm) );
    }
    void SetType(TypeP&& new_type)
    {
        ctx.typ_result = std::move(new_type);
    }

    //////////////
    namespace stmt_parser
    {
        #define PARSE_PHASE 0
        #include "data/stmt_parser.hh"
        #undef PARSE_PHASE
    }
    namespace func_parser
    {
        #define PARSE_PHASE 0
        #include "data/func_parser.hh"
        #undef PARSE_PHASE
    }

    /////////////////////////////////

    void DoNumber(scanner_t& scan)
    {
        TypeInfo t = TypeSuffixIntoType(scan.GetInfo().numtype);
        if(t.Type == TypeType::UserType) t.Type = TypeType::Double;
        SetExpr( exprp(new expr_number(scan.GetInfo().number, std::make_shared<TypeInfo>(t))) );
    }
    void DoString(scanner_t& scan)
    {
        SetExpr( exprp(new expr_string(scan.GetInfo().str)) );
    }

    void DoNumericLabelRef(scanner_t& scan)
    {
        long number = (scan.GetInfo().number);
        SetExpr( exprp(new expr_label( std::to_string( number ) )) );
    }
    void DoIdLabelRef(scanner_t& scan)
    {
        std::string id = scan.GetInfo().str;
        if(HasTypeSuffix(id)) yyerror("Not a valid label: Identifier may not have a type suffix");
        SetExpr( exprp(new expr_label( DeclareAsLabelInCurrentScope(id, false) )) );
    }

    bool Do_Dim(const LexLocation& lexloc,
                const std::string& varname,
                std::vector<std::pair<exprp, exprp>>&& dim_exprs,
                TypeP type,
                bool is_redim,
                bool is_shared,
                bool is_static)
    {
        if(type && HasTypeSuffix(varname))
        {
            throw InvalidateAction("Type suffix not allowed in DIM..AS");
        }

#ifdef BINDING_DEBUG
        fprintf(stderr, "1: %s %s(%u)\n",
            is_redim ? "redim" : "dim",
            varname.c_str(),
            (unsigned)dim_exprs.size());
#endif
        // Scalar:
        if(dim_exprs.empty())
        {
            if(is_redim)
            {
                // REDIM is invalid with scalars
                throw InvalidateAction("Invalid function call");
            }
            VarContext previous_def = FindVariableFromScope(varname, false);
            if(previous_def)
            {
                throw InvalidateAction("Duplicate definition of " + varname);
            }
            if(!type) type = CreateTypeTemplate(varname);
            return ExplicitlyDefine(varname, type, is_static, is_shared, false, lexloc).get();
        }

        // Array:
        VarContext previous_def = FindVariableFromScope(varname, true);
#ifdef BINDING_DEBUG
        if(previous_def)
            fprintf(stderr, "1b: Array type is %s\n",
                previous_def.info->type->arraytype == TypeInfo::DynamicArray
                    ? "dyn" : "other than dyn");
#endif
        bool dims_are_const = true;
        for(const auto& p: dim_exprs)
            if(!p.first->is_const() || !p.second->is_const())
            {
                dims_are_const = false;
                break;
            }

        bool create_dynamic = IsMetaDynamic() || !dims_are_const;
        if(is_redim && !previous_def)
        {
            create_dynamic = true;
        }
        if(is_redim && previous_def && previous_def.info->type->arraytype == TypeInfo::DynamicArray)
        {
            create_dynamic = true;
        }

        if(previous_def
        && (!is_redim
         || (previous_def.info->type->arraytype != TypeInfo::DynamicArray
          && previous_def.info->type->arraytype != TypeInfo::ParamArray)
           ))
        {
            throw InvalidateAction("Array already dimensioned");
        }

        is_redim = previous_def;

        /*
           At this point, possibilities are:

                previous_def  is_redim  create_dynamic

                        NONE        NO              NO
                        NONE        NO             YES
                     DYNAMIC       YES             ---

         */

#ifdef BINDING_DEBUG
        fprintf(stderr, "2: %s %s array %s (%s)\n",
            is_redim ? "redim" : "dim",
            create_dynamic ? "dyn":"stc",
            varname.c_str(),
            previous_def ? "previously known" : "previously unknown");
#endif
        bool nonconstant_initial_dimensions = false;

        if(is_redim)
        {
            /* Check the number of dimensions, and if it matches,
             * generate a REDIM runtime call. */
            if(type)
            {
                if(type->Type != previous_def.info->type->Type
                || type->members != previous_def.info->type->members)
                {
                    yywarning("Type mismatch (expected %s, got %s)"_f
                              % previous_def.info->type->Dump()
                              % type->Dump(),
                              lexloc
                    );
                }
            }
            else
            {
                // FIXME: Don't give this error if the first REDIM did not have an explicit type
                yywarning("QuickBASIC 4.5 commandline compiler would require explicit type in REDIM if the first REDIM had one. Accepted here.",
                          lexloc);
            }

            type = previous_def.info->type;

            if(type->arraytype == TypeInfo::ParamArray)
            {
                // always run REDIM, viability is checked runtime
                create_dynamic = true;
            }
            else
            {
                if(type->dimensions.size() != dim_exprs.size())
                {
                    throw InvalidateAction("Array dimensions are different");
                }
            }
        }
        else
        {
            /* Create the variable first. */

            // Default array dimensions
            if(!type) type = CreateTypeTemplate(varname);
            type->dimensions.resize(dim_exprs.size(),
                                    std::make_pair((long)option_base,
                                                   (unsigned)(10+(1-option_base))));

            /* Create the specific dimensions. */
            for(std::size_t a=0; a<dim_exprs.size(); ++a)
            {
                OptimizeExprp(dim_exprs[a].first);
                OptimizeExprp(dim_exprs[a].second);
                expr_number* begin = dynamic_cast<expr_number*> (&*dim_exprs[a].first);
                expr_number* end   = dynamic_cast<expr_number*> (&*dim_exprs[a].second);

                if(!begin || !end)
                {
                    nonconstant_initial_dimensions = true;
                    if(!create_dynamic)
                    {
                        yywarning("$STATIC array %s turned into a $DYNAMIC one because dimensions are non-constant"_f % varname);
                        create_dynamic = true;
                    }
                    continue;
                }

                long long int min = begin->get_i(), count = end->get_i() - min + 1;
                if(count < 0) yyerror("DIM: Illegal array dimensions: %d TO %d"_f % min % end->get_i());

                type->dimensions[a].first  = min;
                type->dimensions[a].second = count;
            }

            type->arraytype = create_dynamic ? TypeInfo::DynamicArray : TypeInfo::StaticArray;

            if(!ExplicitlyDefine(varname, type, is_static, is_shared, false, lexloc))
            {
                throw InvalidateAction("Duplicate definition of "+varname);
            }
            /* Then, if dynamic, generate a REDIM function call. */
        }

        if(create_dynamic && (nonconstant_initial_dimensions || is_redim))
        {
            expr_var* e = new expr_var(lexloc, varname);
            e->set_type(type);
            e->set_basetype(type);
            e->setwholearray();
            SetStmt( stmtp(new stmt_redim(lexloc, exprp(e), std::move(dim_exprs))) );
            //fprintf(stderr, "redim stmt created\n");
        }
        return true;
    }
};

struct Ctx1 /* enter context */
{
    void operator() () const
    {
        bool l = ctx.exp_lvalue;
        saved_contexts.emplace_back( std::move(ctx) );
        ctx = Context();
        ctx.exp_lvalue = l;
    }
};
struct Ctx0 /* exit context */
{
    void operator() () const
    {
        exprp e = std::move(ctx.exp_result);
        stmtp s = std::move(ctx.stm_result);
        TypeP t = std::move(ctx.typ_result);
        bool l = ctx.exp_lvalue;

        ctx = std::move(saved_contexts.back());
        saved_contexts.pop_back();

        /* If the subcontext produced an expression or a statement,
         * import them to the calling context
         */
        if(e)SetExpr( std::move(e) );
        if(s)SetStmt( std::move(s) );
        if(t)SetType( std::move(t) );
        ctx.exp_lvalue = l;

#ifdef PARSER_DEBUG
        dprintf(dp_rulecomego, "> pop ctx, e=%s stmt=%s[prev=%s] type=%s\n",
            ctx.exp_result ? typenameof(*ctx.exp_result) : "NULL",
            ctx.stm_result ? typenameof(*ctx.stm_result) : "NULL",
            ctx.stm_result && ctx.stm_result->get_prev() ?
                    typenameof(*ctx.stm_result->get_prev()) : "NULL",
            ctx.typ_result ? typenameof(*ctx.typ_result) : "NULL");
#endif
    }

};

typedef rule<scanner_t, Ctx1, Ctx0> rule_t;

class QB_parser: public parser<QB_parser>
{
    #define tk(x) ch_p(QBtoken(x))
    #define tq(x) ch_p(QBtoken(x)).expected()

    #define LambdaExpectToken(tkn, ifnot)    do { if(!tq(tkn).parse(scan)) { ifnot; }; } while(0)
    #define LambdaExpectSubRule(rule, ifnot) do { if(!(rule).expected().parse(scan)) { ifnot; }; } while(0)


public:
    enum class delimiter_requirement { optional, any, CRLF };
    bool ParseStatements(scanner_t& scan,
                         delimiter_requirement begin_delimiter,
                         bool at_least_one,
                         delimiter_requirement end_delimiter) const
    {
        bool got_begin_delimiter = false;
        bool got_one_statement   = false;
        bool needs_delimiter     = false;
        bool got_end_delimiter   = false;

        if(begin_delimiter != delimiter_requirement::optional) needs_delimiter = true;

        LexLocation lexloc;
        QBtoken offending_token{};
        while(!scan.eof())
        {
            lexloc = scan.GetLoc();
            auto it = scan.pos();
            QBtoken tok = scan.get();
#ifdef PARSER_DEBUG
            dprintf(dp_rulematch, "ParseStatements: Token=%s, got_begin=%d,got_end=%d,got_statement=%d,needs_delim=%d\n",
                GetTokenName(tok),
                got_begin_delimiter, got_end_delimiter, got_one_statement, needs_delimiter);
#endif
            offending_token = tok;
            switch(tok)
            {
                case CRLF:
                    if(in_shortif)
                    {
                        // Don't eat a CRLF if we are in a short-if.
                        scan.revert(it);
                        got_end_delimiter = true;
                        goto exitloop;
                    }
                    got_begin_delimiter = true;
                    needs_delimiter     = false;
                    got_end_delimiter   = true;
                    first_statement_on_line = true;
                    // After a CRLF, a label can be parsed.
                    if(ParseLabels(scan))
                        got_end_delimiter = false;
                    break;

                case COLONCHAR:
                    if(!got_begin_delimiter && begin_delimiter == delimiter_requirement::CRLF)
                    {
                        // Don't accept COLONCHAR when CRLF is required
                        scan.revert(it);
                        goto exitloop;
                    }
                    if(!got_one_statement) got_begin_delimiter = true;
                    if(end_delimiter != delimiter_requirement::CRLF) got_end_delimiter = true;
                    needs_delimiter = false;
                    first_statement_on_line = false;
                    break;

                default:
                    scan.revert(it);

                    if(needs_delimiter)
                    {
                        if(tok == ELSE) goto exitloop;
                        yyerror("Expected: %s; got %s"_f % "end of line or ':'" % GetTokenName(tok), lexloc);
                    }
                    if(!onestatement.parse(scan)) goto exitloop;

                    needs_delimiter   = true;
                    got_end_delimiter = false;
                    got_one_statement = true;
                    first_statement_on_line = false;
            }
        }
    exitloop:;
        bool fail = false;
        if(begin_delimiter != delimiter_requirement::optional && !got_begin_delimiter)
        {
            yyerror("Expected: begin delimiter (%s); got %s"_f % (begin_delimiter==delimiter_requirement::CRLF ? "end of line" : "end of line or ':'")
                                             % GetTokenName(offending_token), lexloc);
            fail = true;
        }
        if(end_delimiter != delimiter_requirement::optional && !got_end_delimiter && !fail)
        {
            yyerror("Expected: end delimiter (%s); got %s"_f % (end_delimiter==delimiter_requirement::CRLF ? "end of line" : "end of line or ':'")
                                             % GetTokenName(offending_token), lexloc);
            fail = true;
        }
        if(at_least_one && !got_one_statement)
        {
            yyerror("Expected: statement", lexloc);
            fail = true;
        }
        return fail ? false : true;
    }

    bool ParseLabels(scanner_t& scan) const
    {
    scan_more:;
        if(scan.eof()) return false;
        const LexLocation loc = scan.GetLoc();
        auto it = scan.pos();
        switch(scan.get())
        {
            /* a label statement */
            case NUMBER:
            {
                auto num = scan.GetInfo().number;
                if(num < 0 || (int)num != num)
                {
                    yyerror("Not a valid label: A numeric label must be a positive integer", loc);
                    return true;
                }
                std::string name = std::to_string( (long) (scan.GetInfo().number) );
                if(!AnchorLabelHere(name))
                    yyerror("Duplicate label", loc);
                else
                    SetStmt( stmtp(new stmt_label(scan.GetLoc(), name)) );
                return true;
            }

            case IDENTIFIER:
            {
                // Labels are only be recognized in the beginning of line (long statements).
                // This still conflicts with parameterless SUB calls though.
                std::string id = scan.GetInfo().str;

                if(!tk(COLONCHAR).parse(scan)) break;

                if(HasTypeSuffix(id))
                {
                    yyerror("Not a valid label: Identifier may not have a type suffix", loc);
                    break;
                }

                auto s = FindSubFunc(id);
                if(s)
                {
                    if(s->returntype)
                    {
                        yywarning("This syntax defines %s as a label. You also have a FUNCTION by that name."_f % id, loc);
                    }
                    else
                    {
                        if(s->params.empty())
                            yywarning("This syntax defines %s as a label. If you want to call the SUB, use \"CALL %s\", or do not put ':' after the SUB name, or add another statement before the sub call on this line."_f % id % id, loc);
                        else
                            yywarning("This syntax defines %s as a label. You also have a SUB by that name."_f % id, loc);
                    }
                }

                std::string name = DeclareAsLabelInCurrentScope(id, true);
                if(name.empty()) { yyerror("Duplicate label", loc); break; }

                if(!AnchorLabelHere(name))
                    yyerror("Duplicate label", loc);
                else
                    SetStmt( stmtp(new stmt_label(scan.GetLoc(), name)) );
                return true;
            }

            case metaDYNAMIC: SetMetaDynamic(); goto scan_more;
            case metaSTATIC:  SetMetaStatic(); goto scan_more;
            default: break;
        }
        scan.revert(it);
        return false;
    }

    rule_t type = LambdaTokParser([] (QBtoken tok, scanner_t& scan) -> bool
        {
            TypeP t;
            auto it = scan.pos();
            LexLocation loc = scan.GetLoc();
            switch(tok)
            {
                case INTEGER: GotBit16: SetType(std::make_shared<TypeInfo>(*TypeInt)); return true;
                case SINGLE:  SetType(std::make_shared<TypeInfo>(*TypeSng)); return true;
                case DOUBLE:  SetType(std::make_shared<TypeInfo>(*TypeDbl)); return true;
                case LONG:    GotBit32: SetType(std::make_shared<TypeInfo>(*TypeLng)); return true;
                case extFLOAT: SetType(std::make_shared<TypeInfo>(*TypeFlt)); return true;
                case extBYTE:            GotBit8: SetType(std::make_shared<TypeInfo>(*TypeByte)); return true;
                case extOFFSET:          GotBit64: SetType(std::make_shared<TypeInfo>(*TypeOffs)); return true;
                case STRING:  t = std::make_shared<TypeInfo>(TypeType::String); goto deal_with_star;
                case extBIT:  t = std::make_shared<TypeInfo>(TypeType::Bit); goto deal_with_star;
                {
                deal_with_star:
                    if((tk(ASTERISK).parse(scan)))
                    {
                        // TODO: Accept constant-expression here
                        LambdaExpectToken(NUMBER, goto asterisk_expr_missing);
                      {
                        long len = (scan.GetInfo().number);
                        if(len < 1 || len > 65535)
                            yyerror("STRING/_BIT length must be 1..65535\n", scan.GetLoc());
                        t->fixlength = len;

                        if(t->Type == TypeType::Bit && len == 8) goto GotBit8;
                        if(t->Type == TypeType::Bit && len ==16) goto GotBit16;
                        if(t->Type == TypeType::Bit && len ==32) goto GotBit32;
                        if(t->Type == TypeType::Bit && len ==64) goto GotBit64;
                        if(t->Type == TypeType::UnsignedBit && len == 8) goto GotUbit8;
                        if(t->Type == TypeType::UnsignedBit && len ==16) goto GotUbit16;
                        if(t->Type == TypeType::UnsignedBit && len ==32) goto GotUbit32;
                        if(t->Type == TypeType::UnsignedBit && len ==64) goto GotUbit64;
                      }
                    asterisk_expr_missing:;
                    }
                    else if(tok != STRING)
                        t->fixlength = 1; // Default _BIT*1

                    SetType( std::move(t) );
                    return true;
                }
                case extUNSIGNED:
                {
                    switch(tok = scan.get())
                    {
                        case extBYTE:    GotUbit8: SetType(std::make_shared<TypeInfo>(*TypeUbyte)); return true;
                        case INTEGER:    GotUbit16: SetType(std::make_shared<TypeInfo>(*TypeUint));  return true;
                        case LONG:       GotUbit32: SetType(std::make_shared<TypeInfo>(*TypeUlong)); return true;
                        case extOFFSET:  GotUbit64: SetType(std::make_shared<TypeInfo>(*TypeUoffs)); return true;
                        case extBIT:     t = std::make_shared<TypeInfo>(TypeType::UnsignedBit); goto deal_with_star;
                        default:
                            yyerror("_UNSIGNED what? Expected _BYTE, INTEGER, LONG, _OFFSET or _BIT; got %s"_f
                                    % GetTokenName(tok), loc);
                            scan.revert(it);
                    }
                    return true;
                }
                case IDENTIFIER:
                {
                    TypeP t = std::make_shared<TypeInfo>(TypeType::UserType);
                    const std::string utypename = scan.GetInfo().str;
                    if(HasTypeSuffix(utypename))
                        throw InvalidateAction("A type name cannot have a type suffix");

                    t->members   = FindUserType(utypename);

                    if(!t->members)
                        throw InvalidateAction("Undefined type");

                    t->utypename = UCase(StripTypeSuffix(utypename));

                    SetType( std::move(t) );
                    return true;
                }
                default: break;
            }
            return false;
        }, "type").expected();

    rule_t anylabeltarget = LambdaTokParser([this] (QBtoken tok, scanner_t& scan) -> bool
        {
            if(tok == NUMBER)     { DoNumericLabelRef(scan); return true; }
            if(tok == IDENTIFIER) { DoIdLabelRef(scan); return true; }
            return false;
        }, "anylabeltarget");

    rule_t plain_coordinate = LambdaParser([this] (scanner_t& scan) -> bool
        {
            if(!tk(OPENPARENS).parse(scan)) return false;
            if(!ParseExpr(scan)) return false;
            coord_res.x = std::move(ctx.exp_result);
            if(!tk(COMMA).parse(scan)) return false;
            if(!ParseExpr(scan)) return false;
            coord_res.y = std::move(ctx.exp_result);
            if(!tk(CLOSEPARENS).parse(scan)) return false;
            return true;
        }, "coordinate");

    rule_t step_coordinate = LambdaParser([this] (scanner_t& scan) -> bool
        {
            coord_res.step = tk(STEP).parse(scan);
            return plain_coordinate.parse(scan);
        }, "step coordinate");

    rule_t casematch = LambdaParser([this] (scanner_t& scan) -> bool
        {
            exprp prev;
            for(;;)
            {
                auto it = scan.pos();
                bool invert = false;
                QBtoken comptok = QBtoken();
                switch(QBtoken tok = scan.get())
                {
                    case ELSE:
                        SetExpr( exprp(new expr_caseelse) );
                        break;
                    case LESSTHAN:
                    case EQUALS:
                    case GREATERTHAN:
                    case NOTEQUAL:
                    case LESSOREQUAL:
                    case GREATEROREQUAL:
                        comptok = tok;
                        [[fallthrough]];
                        // passthru to IS. IS is implied.
                    case IS:
                    {
                        LexLocation lexloc = scan.GetLoc();
                        for(auto it = scan.pos(); !scan.eof(); it = scan.pos(), lexloc = scan.GetLoc())
                        {
                            switch(tok = scan.get())
                            {
                                // NOT is an extension, not supported by QB45
                                case NOT:
                                    yywarning("QuickBASIC 4.5 would not allow NOT here.", lexloc);
                                    invert = !invert;
                                    break;
                                case LESSTHAN:
                                case EQUALS:
                                case GREATERTHAN:
                                case NOTEQUAL:
                                case LESSOREQUAL:
                                case GREATEROREQUAL:
                                    if(comptok) { tok=QBtoken(); break; } // Allow only one
                                    comptok = tok;
                                    break;
                                default:
                                    tok=QBtoken();
                            }
                            if(tok==QBtoken()) { scan.revert(it); break; }
                        }
                        if(comptok==QBtoken()) comptok = EQUALS; // '=' is optional
                        if(invert)
                            switch(comptok)
                            {
                                case LESSTHAN:     comptok = GREATEROREQUAL; break;
                                default:
                                case EQUALS:       comptok = NOTEQUAL; break;
                                case GREATERTHAN:  comptok = LESSOREQUAL; break;
                                case NOTEQUAL:      comptok = EQUALS; break;
                                case LESSOREQUAL:   comptok = GREATERTHAN; break;
                                case GREATEROREQUAL:comptok = LESSTHAN; break;
                            }
                        if(!ParseExpr(scan)) { yyerror("Expected: expression"); goto expr_missing; }
                        SetExpr( exprp(new expr_caseis(comptok, std::move(ctx.exp_result))) );
                        break;
                    }
                    default:
                        scan.revert(it);
                        if(!ParseExpr(scan)) { yyerror("Expected: expression"); goto expr_missing; }
                        exprp e = std::move(ctx.exp_result);
                        if(tk(TO).parse(scan))
                        {
                            if(!ParseExpr(scan)) { yyerror("Expected: expression"); goto expr_missing; }
                            SetExpr( exprp(new expr_caserange( std::move(e), std::move(ctx.exp_result))) );
                        }
                        else
                            SetExpr( exprp(new expr_caseis(EQUALS, std::move(e))) );
                }
                if(prev)
                    SetExpr( exprp( new expr_caseor( std::move(prev), std::move(ctx.exp_result) ) ) );

            expr_missing:;
                if(!tk(COMMA).parse(scan)) break;

                prev = std::move(ctx.exp_result);
            }
            return true;
        }, "case option list");

    rule_t onestatement = LambdaTokParser([this] (QBtoken tok, scanner_t& scan) -> bool
        {
            LexLocation lexloc = scan.GetLoc();

            using namespace stmt_parser;
#define PARSE_PHASE 1
#include "data/stmt_parser.hh"
#undef PARSE_PHASE

            switch(tok)
            {
#define PARSE_PHASE 2
#include "data/stmt_parser.hh"
#undef PARSE_PHASE

                case IF:
                    parse_if(scan);
                    return true;
                case SELECT:
                    parse_select(scan);
                    return true;
                case FOR:
                    parse_for(scan);
                    return true;
                 /* do while ... loop
                    do until ... loop
                    do ... loop
                    do ... loop while
                    do ... loop until */
                case DO:
                case WHILE:
                    parse_doloop(scan, tok);
                    return true;

                case SUB:
                case FUNCTION:
                case DEF:
                case DECLARE:
                    parse_subfunctiondefdeclare(scan, tok);
                    return true;

                /* Note: TYPE cannot exist in SUBs.
                 * However, Quickbasic allows them inside control structures.
                 * But they are unconditional.
                 */
                case TYPE:
                {
                    if(in_sub)
                        throw InvalidateAction("TYPE not allowed in SUB/FUNCTION/DEF");
                    if(in_shortif)
                        yyerror("TYPE is not allowed inside a single-line IF");

                    LambdaExpectToken(IDENTIFIER, return true);
                    const std::string utypename = scan.GetInfo().str;

                    if(HasTypeSuffix(utypename))
                        throw InvalidateAction("TYPE name cannot have a type suffix");

                    UtypeP utype = std::make_shared<UserType>();

                    rule_t delim = tk(CRLF) | tk(COLONCHAR); if(in_shortif) delim = tk(COLONCHAR);
                    delim.expected().parse(scan);

                    while(!scan.eof())
                    {
                        // empty line is ok in typedef
                        if(delim.parse(scan)) continue;

                        if(!tk(IDENTIFIER).parse(scan)) break;

                        while(!scan.eof())
                        {
                            const std::string membername = scan.GetInfo().str;
                            if(HasTypeSuffix(membername))
                                throw InvalidateAction("TYPE member cannot have a type suffix");

                            LambdaExpectToken(AS, break);
                            LambdaExpectSubRule((type), break);

                            if(!utype->DeclareMember(membername, ctx.typ_result))
                                throw InvalidateAction("Duplicate definition of "+membername);

                            if(!tk(COMMA).parse(scan)) break;

                            LambdaExpectToken(IDENTIFIER, break);
                        }

                        if(!delim.expected().parse(scan)) break;
                    }
                    LambdaExpectToken(ENDTYPE, return true);

                    if(!DefineUserType(utypename, utype))
                    {
                        throw InvalidateAction("Duplicate definition of "+utypename);
                    }

                    return true;
                }

                /* CONTROL COMMANDS */
                case EXIT:
                {
                    LexLocation loc = scan.GetLoc();
                    auto it = scan.pos();
                    switch(tok = scan.get())
                    {
                        case DO:
                            if(!in_doloop) yyerror("EXIT DO without DO", lexloc);
                            if(current_exitdo_label.empty()) current_exitdo_label = CreateExitLabel();
                            SetStmt( stmtp(new stmt_goto(lexloc, exprp(new expr_label(current_exitdo_label)))) );
                            return true;
                        case FOR:
                            if(!in_fornext) yyerror("EXIT FOR without FOR", lexloc);
                            if(current_exitfor_label.empty()) current_exitfor_label = CreateExitLabel();
                            SetStmt( stmtp(new stmt_goto(lexloc, exprp(new expr_label(current_exitfor_label)))) );
                            return true;
                        case DEF:
                        case SUB:
                        case FUNCTION:
                            /* TODO: If token is EXITFUNCTION and current context is SUB,
                             * warn about incompatibility with QuickBASIC's BC */
                            if(!in_sub)
                                yyerror("EXIT %s is illegal outside of %s"_f % GetTokenName(tok).substr(5), lexloc);
                            if(current_exitsub_label.empty()) current_exitsub_label = CreateExitLabel();
                            SetStmt( stmtp(new stmt_goto(lexloc, exprp(new expr_label(current_exitsub_label)))) );
                            return true;
                        default:
                            yyerror("EXIT what? Expected DO, FOR, DEF, SUB or FUNCTION; got %s"_f
                                    % GetTokenName(tok), loc);
                            scan.revert(it);
                    }
                    return true;
                }

                case GOTO:
                    if(!anylabeltarget.expected().parse(scan)) return true;
                    SetStmt( stmtp(new stmt_goto(lexloc, std::move(ctx.exp_result))) );
                    return true;

                /* More complex statements */
                case LET:
                {
                    if(!var_target.expected().parse(scan)) return true;
                    exprp target = std::move(ctx.exp_result);
                    LambdaExpectToken(EQUALS,   return true);
                    if(!ParseExpr(scan)) { yyerror("Expected: expression"); return true; }
                    SetStmt( stmtp(new stmt_let(lexloc, std::move(target), std::move(ctx.exp_result) )) );
                    return true;
                }

                /* explicit sub call */
                case CALL:
                {
                    LambdaExpectToken(IDENTIFIER, return true);
                    const std::string subname = scan.GetInfo().str;
                    parse_subcall(lexloc, scan, subname, true);
                    return true;
                }

                /* Note: QuickBasic allows CONSTs in control structures.
                 * But they are unconditional.
                 */
                case CONST:
                {
                    do {
                        LambdaExpectToken(IDENTIFIER, );
                        std::string id = scan.GetInfo().str;
                        LambdaExpectToken(EQUALS, );
                        if(!ParseExpr(scan)) { yyerror("Expected: expression"); goto const_missing; }

                        if(!id.empty() && ctx.exp_result)
                        {
                            OptimizeExprp(ctx.exp_result);
                            if(!ctx.exp_result->is_const())
                            {
                                throw InvalidateAction("Expression is not constant");
                            }
                            int r = DefineConstant(id, std::move(ctx.exp_result));
                            if(r == -1) throw InvalidateAction("Type mismatch");
                            if(r == 0) throw InvalidateAction("Duplicate definition of "+id);

                            if(in_sub)
                                yywarning("CONSTs declared inside a SUB are only visible inside the SUB.", lexloc);
                            if(in_block)
                                yywarning("CONSTs declared inside a control statement are in effect throughout the current scope regardless of runtime conditions.", lexloc);
                        }
                    const_missing:;
                    } while( tk(COMMA).parse(scan) );
                    return true;
                }

                /* Note: QuickBasic allows OPTION BASE in control structures.
                 * But they are unconditional. Also, only 1 is allowed.
                 * Attempt to use more will produce compile-time error
                 * "Array already dimensioned".
                 */
                case OPTION:
                {
                    LambdaExpectToken(BASE, return true);

                    if(in_sub)
                        yyerror("OPTION BASE not allowed in SUB/FUNCTION/DEF", lexloc);

                    LambdaExpectToken(NUMBER, return true);
                    if(scan.GetInfo().number != 0.0
                    && scan.GetInfo().number != 1.0)
                    {
                        throw InvalidateAction("Expected: 0 or 1\n");
                    }
                    option_base = (unsigned)scan.GetInfo().number;
                    return true;
                }

                /* Note: DATA cannot exist in SUBs.
                 * However, Quickbasic allows them inside control structures.
                 * But they are unconditional.
                 */
                case DATA:
                    if(in_sub)
                        throw InvalidateAction("DATA not allowed in SUB/FUNCTION/DEF");

                    do {
                        if(tk(STRINGCONST).parse(scan))
                        {
                            //fprintf(stderr, "Data(%s)\n", scan.GetInfo().str.c_str());
                            global_data.push_back(scan.GetInfo().str);
                        }
                        else
                        {
                            //fprintf(stderr, "Data(%s)\n", "");
                            global_data.push_back(std::string());
                        }
                    } while( tk(COMMA).parse(scan) );
                    return true;

                /* data commands */
                case DIM:
                case REDIM:
                case STATIC:
                case SHARED:
                case COMMON:
                    parse_dimstmt(lexloc, scan, tok);
                    return true;

                case ERASE:
                {
                    /* For static arrays, ERASE clears their contents to zero.
                     * For dynamic arrays, ERASE shrinks them to zero.
                     * For magic arrays, it delegates the work.
                     */
                    do {
                        LambdaExpectToken(IDENTIFIER, goto erase_ident_missing);
                      {
                        const std::string arrayname = scan.GetInfo().str;
                        VarContext c = FindVariableFromScope(arrayname, true);
                        if(!c.info)
                            throw InvalidateAction("Array not defined");

                        expr_var* v = new expr_var(lexloc, arrayname);
                        v->set_type(c.info->type);
                        v->set_basetype(c.info->type);
                        v->setwholearray();
                        SetStmt( stmtp(new stmt_erase(lexloc, exprp(v))) );
                      }
                    erase_ident_missing:;
                    } while(tk(COMMA).parse(scan));
                    return true;
                }

                case ON:
                {
                    if(!ParseExpr(scan)) { yyerror("Expected: numeric expression"); return true; }
                    if(ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); }

                    std::unique_ptr<stmt_select> select_stmt(new stmt_select(lexloc, std::move(ctx.exp_result)));

                    bool is_goto = false;
                    if(tk(GOSUB).parse(scan)) is_goto=false;
                    else if(tk(GOTO).parse(scan)) is_goto=true;
                    else { yyerror("Expected: GOTO or GOSUB"); return true; }

                    for(int value=1; ; ++value)
                    {
                        lexloc = scan.GetLoc();

                        ctx.exp_result.reset( nullptr );
                        LambdaExpectSubRule((anylabeltarget), );
                        if(ctx.exp_result)
                        {
                            exprp tg = std::move(ctx.exp_result);
                            exprp ex ( new expr_caseis( EQUALS, exprp(new expr_number(value))) );

                            stmtp stm;
                            if(is_goto)
                                stm.reset( new stmt_goto(lexloc, std::move(tg)) );
                            else
                                stm.reset( new stmt_lib_stmt(lexloc, GOSUB, std::move(tg), "L") );

                            select_stmt->cases.emplace_back(std::move(ex), std::move(stm));
                        }
                        if(!tk(COMMA).parse(scan)) break;
                    }

                    /* TODO: according to QuickBasic, if expression is <0 or >255,
                     * illegal function call should be produced. */
                    SetStmt( std::move(select_stmt) );
                    return true;
                }

                case REM:
                {
                    // REM is allowed as a simple statement.
                    // This makes "IF 0 THEN REM xx" work.
                    return true;
                }

                case extDEFINE:
                {
                    std::string as_def   = scan.GetInfo().numtype;
                    std::string charlist = scan.GetInfo().str;

                    if(as_def.empty())
                    {
                        ctx.typ_result = ( nullptr );
                        LambdaExpectToken(AS,       );
                        LambdaExpectSubRule((type), );
                        if(ctx.typ_result)
                        {
                            as_def = TypeIntoTypeSuffix(*ctx.typ_result);
                            if(as_def.empty())
                                throw InvalidateAction("Type " + ctx.typ_result->Dump() + " cannot be used in _DEFINE");
                        }
                    }
                    SetDefVarType(charlist, as_def);
                    return true;
                }

                case IDENTIFIER:
                case FNIDENTIFIER:
                {
                    // This may be an assign statement without "LET".
                    // It may also be a SUB call without "CALL".
                    scan.unget_one();

                    auto it = scan.pos();

                    /* Note: Implicit "LET" statements must be evaluated first.
                     *       Otherwise we will interpret  "test(a)=4" as a subcall with a=4 as parameter.
                     */
                    if((var_target).parse(scan))
                    {
                        LexLocation lexloc = scan.GetLoc();
                        exprp target = std::move(ctx.exp_result);

                        if(!tk(EQUALS).parse(scan))
                        {
                            // FIXME: This warning is not shown if the subfunction is DECLAREd,
                            //        even though it would invoke the same bug in QuickBASIC.
                            if((tk(ASTERISK) | tk(MINUS) | tk(PLUS) | tk(SLASH) | tk(BKSLASH)
                              | tk(MOD) | tk(IMP) | tk(EQV) | tk(XOR) | tk(OR) | tk(XOR) | tk(AND)
                              | tk(NOTEQUAL) | tk(LESSOREQUAL) | tk(GREATEROREQUAL) | tk(GREATERTHAN)
                              | tk(LESSTHAN) | tk(CIRCUMFLEX)).parse(scan))
                            {
                                yywarning("QuickBASIC would fail to parse this line correctly (thinks it's an array reference).", lexloc);
                                //scan.revert(it);
                            }
                            goto not_assign;
                        }

                        if(!ParseExpr(scan)) { yyerror("Expected: expression", lexloc); return true; }
                        exprp source = std::move(ctx.exp_result);

                        /* TODO: Check type more carefully */
                        TypeP tt = target->GetType(), st = source->GetType();
                        if(tt && st
                        && ((tt->is_array()
                          != st->is_array())
                         || (tt->is_string()
                          && st->is_num())
                         || (tt->is_num()
                          && st->is_string())))
                        {
                            yyerror("Type mismatch", lexloc);
                        }
                        SetStmt(stmtp(new stmt_let(lexloc, std::move(target), std::move(source))));
                        return true;
                    }
                not_assign:;
                    scan.revert(it);
                    // Sub call, then. FNidentifiers are not accepted here,
                    // because they are technically FUNCTIONs, not SUBs.
                    if(tk(IDENTIFIER).expected().parse(scan))
                    {
                        const std::string subname = scan.GetInfo().str;
                        parse_subcall(lexloc, scan, subname, false);
                    }
                    // Even if the parsing fails here, we've got no alternatives,
                    // so return "true" anyway.
                    return true;
                }

                default: break;
            }
            return false;

#define PARSE_PHASE 3
#include "data/stmt_parser.hh"
#undef PARSE_PHASE
        }, "statement");

    /**** LVAL */
    rule_t var_target = LambdaParser([this] (scanner_t& scan) -> bool
        {
            LexLocation lexloc = scan.GetLoc();
            auto it = scan.pos();

            ctx.exp_lvalue = true;

            if(in_sub && (tk(IDENTIFIER) | tk(FNIDENTIFIER)).parse(scan))
            {
                // Check if it's the name of current sub
                const std::string name     = scan.GetInfo().str;
                const std::string basename = UCase(StripTypeSuffix(name));

                if(basename == GetCurrentSubBaseName())
                {
                    auto e = new expr_returnvalueholder(lexloc, name);

                    const SubRoutine* s = FindSubFunc(basename);
                    if(s) e->set_type(s->returntype); // Needed by stmt_let::Compile()

                    SetExpr( exprp(e) );
                    return true;
                }

                // Nope. Let's have "exp" deal with it (unsuccessfully).
                scan.revert(it);
            }

            // expr.parse() either keeps exp_lvalue or sets it false.
            bool result = ParseExpr(scan, true); // stop parsing before '='
            if(!result) return false; // Didn't find an expression

            if(!ctx.exp_lvalue)
            {
                yyerror("Invalid expression. Expected a variable.", lexloc);
            }

            // Return "true" anyway, because we parsed something.
            // This allows checking the syntax of the rest of the program.
            return true;
        }, "lvalue");

    rule_t autofilenum = LambdaParser([this] (scanner_t& scan) -> bool
        {
            if(tk(HASHSYM).parse(scan)) { /* good, though omission is not an error */ }
            if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); return false; }
            return true;
        }, "file number");

    bool ParseExpr(scanner_t& scan, bool stop_at_equals_sign = false) const
    {
        struct ExprPrioItem
        {
            exprp    exp;
            QBtoken  tok;
            unsigned prio;
            LexLocation loc;
        };

        auto it = scan.pos();

        /* PRIORITY LEVELS:
         *
         *  1 IMP
         *  2 EQV
         *  3 XOR
         *  4 OR
         *  5 AND
         *  6 unary NOT
         *  7 comparisons
         *  8 + -
         *  9 MOD  _SHL _SHR
         * 10 \
         * 11 * /
         * 12 unary -  (using token "IF" here)
         * 13 ^
         */
        unsigned prio = 0;
        std::vector<ExprPrioItem> priostack;

        #define BINARY_OP(level, op, loc) \
            while(prio >= level) PRIO_RETURN(); \
            PRIO_ENTER_OP(level, op, loc)

        auto PRIO_ENTER_OP = [&prio,&priostack] (int level, QBtoken op, const LexLocation& loc)
        {
            /*
            fprintf(stderr, "prio=%u, enter %u(%s)\n",
                (prio), level,
                GetTokenName(op).c_str());
            */
            ExprPrioItem tmp;
            tmp.prio = (prio);
            tmp.tok = op;
            tmp.exp = std::move(ctx.exp_result);
            tmp.loc = loc;
            prio = level;
            priostack.emplace_back( std::move(tmp) );
        };

        auto PRIO_RETURN = [&prio,&priostack] ()
        {
            if(priostack.empty())
            {
                dprintf(dp_errors, "Internal Error: PRIO_RETURN called when empty (prio=%u)\n", (prio) );
            }
            ExprPrioItem& top = priostack.back();
            switch(top.tok)
            {
                case NOT:
                    if(!ctx.exp_result->is_num()) yyerror("Type mismatch", top.loc);
                    ctx.exp_lvalue = false;
                    SetExpr(exprp(new expr_unary(NOT, std::move(ctx.exp_result))));
                    break;
                case IF: // unary minus
                    if(!ctx.exp_result->is_num()) yyerror("Type mismatch", top.loc);
                    ctx.exp_lvalue = false;
                    SetExpr(exprp(new expr_unary(MINUS, std::move(ctx.exp_result))));
                    break;
                default:
#ifdef PARSER_DEBUG
                    fprintf(stderr, "Creating %s <%s>, <%s>\n",
                        GetTokenName(top.tok).c_str(),
                        typenameof(*top.exp).c_str(),
                        typenameof(*ctx.exp_result).c_str()
                    );
#endif
                    bool string_ok = false;
                    switch(top.tok)
                    {
                        case PLUS: case LESSTHAN: case GREATERTHAN: case EQUALS:
                        case NOTEQUAL: case LESSOREQUAL: case GREATEROREQUAL:
                            string_ok = true;
                        default: break;
                    }
                    if(string_ok
                    ? (ctx.exp_result->is_num() != top.exp->is_num()).is_true()
                    : (ctx.exp_result->is_num().is_false() || top.exp->is_num().is_false())
                      )
                    {
                        yyerror("Type mismatch", top.loc);
                    }
                    switch(top.tok)
                    {
                        case IMP: // a IMP b = (NOT a) OR b
                            ctx.exp_lvalue = false;
                          { exprp p = std::move(ctx.exp_result);
                            SetExpr(exprp(new expr_unary(NOT, std::move(top.exp))));
                            SetExpr(exprp(new expr_binary(OR, std::move(ctx.exp_result), std::move(p))));
                            break; }
                        case EQV: // a EQV b = NOT(a XOR b)
                            ctx.exp_lvalue = false;
                          { SetExpr(exprp(new expr_binary(XOR, std::move(top.exp), std::move(ctx.exp_result))));
                            SetExpr(exprp(new expr_unary(NOT, std::move(ctx.exp_result))));
                            break; }
                        default:
                            ctx.exp_lvalue = false;
                            SetExpr(exprp(new expr_binary(top.tok, std::move(top.exp), std::move(ctx.exp_result))));
                    }
                    break;
            }
            prio = top.prio;
            priostack.pop_back();
            return;
        };

        bool first = true;
    Continues:
        if(!scan.eof()) /* check unary */
        {
            LexLocation loc = scan.GetLoc();
            iterator_t unary_it = scan.pos();
            switch(scan.get())
            {
                case NOT:   PRIO_ENTER_OP(6, NOT, loc); goto Continues;
                case MINUS: PRIO_ENTER_OP(6, IF, loc); goto Continues;
                default: scan.revert(unary_it);
            }
        }
        if(first)
            { first=false; if(!(expr_meat).parse(scan)) goto Fail; }
        else
            { LambdaExpectSubRule((expr_meat), goto Fail); }
    Continued:
        if(!scan.eof()) /* check binary */
        {
            LexLocation loc = scan.GetLoc();
            iterator_t opr_it = scan.pos();
            auto opr = scan.get();
            switch(opr)
            {
                case IMP: BINARY_OP(1, opr, loc); goto Continues;
                case EQV: BINARY_OP(2, opr, loc); goto Continues;
                case XOR: BINARY_OP(3, opr, loc); goto Continues;
                case OR:  BINARY_OP(4, opr, loc); goto Continues;
                case AND: BINARY_OP(5, opr, loc); goto Continues;
                // unary NOT
                case EQUALS:
                    if(stop_at_equals_sign) break;
                    [[fallthrough]];
                case NOTEQUAL: case LESSOREQUAL: case GREATEROREQUAL:
                case GREATERTHAN: case LESSTHAN:
                          BINARY_OP(7, opr, loc); goto Continues;
                case PLUS: case MINUS:
                          BINARY_OP(8, opr, loc); goto Continues;
                case MOD: case extSHL: case extSHR:
                          BINARY_OP(9, opr, loc); goto Continues;
                case BKSLASH: BINARY_OP(10, opr, loc); goto Continues;
                case ASTERISK: case SLASH:
                          BINARY_OP(11, opr, loc); goto Continues;
                // unary -
                case CIRCUMFLEX: BINARY_OP(13, opr, loc); goto Continues;

                case NUMBER:
                    // Handle x = x-3 where -3 is a NUMBER token
                    if(scan.GetInfo().had_sign)
                    {
                        ctx.exp_lvalue = false;
                        exprp tmp = std::move(ctx.exp_result);
                        DoNumber(scan);
                        exprp e = std::move(ctx.exp_result);
                        SetExpr( std::move(tmp) );
                        BINARY_OP(8, PLUS, loc);
                        SetExpr( std::move(e) );
                        goto Continued;
                    }
                    break;

                default: break;
            }
            scan.revert(opr_it);
        }
        while(!priostack.empty()) { PRIO_RETURN(); }
        return true;
    Fail:
        scan.revert(it);
        return false;
    }

    /* Parse a function parameter in a function call.
     * It may be an array reference, which is of form "a()",
     * or an expression.
     */
    rule_t func_param = LambdaParser([this] (scanner_t& scan) -> bool
        {
            auto it = scan.pos();
            LexLocation lexloc = scan.GetLoc();
            if(tk(IDENTIFIER).parse(scan))
            {
                const std::string arrayname = scan.GetInfo().str;
                if(tk(OPENPARENS).parse(scan)
                && tk(CLOSEPARENS).parse(scan))
                {
                    // Magic array!
                    VarContext c = FindVariableFromScope(arrayname, true);
                    if(!c.info)
                        throw InvalidateAction("Array not defined");
                    expr_var* v = new expr_var(lexloc, arrayname);
                    v->set_type(c.info->type);
                    v->set_basetype(c.info->type);
                    v->setwholearray();
                    SetExpr( exprp(v) );
                    return true;
                }
            }
            scan.revert(it);
            return ParseExpr(scan);
        }, "SUB/FUNCTION parameter");

    rule_t expr_meat = LambdaTokParser([this] (QBtoken tok, scanner_t& scan) -> bool
        {
            LexLocation lexloc = scan.GetLoc();

            using namespace func_parser;
#define PARSE_PHASE 1
#include "data/func_parser.hh"
#undef PARSE_PHASE

            switch(tok)
            {
#define PARSE_PHASE 2
#include "data/func_parser.hh"
#undef PARSE_PHASE

                case OPENPARENS:
                {
                    ctx.exp_lvalue = false;
                    if(!ParseExpr(scan)) { yyerror("Expected: expression"); return true; }
                    LambdaExpectToken(CLOSEPARENS, return true);
                    return true;
                }

                case LBOUND:
                case UBOUND:
                {
                    ctx.exp_lvalue = false;
                    LexLocation lexloc = scan.GetLoc();
                    LambdaExpectToken(OPENPARENS, return true);
                    if(!tq(IDENTIFIER).parse(scan))
                    {
                        //yyerror("LBOUND/UBOUND expects a variable", lexloc);
                        ParseExpr(scan);
                        if(tk(COMMA).parse(scan)) ParseExpr(scan);
                        tk(CLOSEPARENS).parse(scan);
                        return true;
                    }
                    const std::string arrayname = scan.GetInfo().str;
                    VarContext c = FindVariableFromScope(arrayname, true);
                    if(!c.info)
                        throw InvalidateAction("Array not defined");

                    expr_var* v = new expr_var(lexloc, arrayname);
                    v->set_type(c.info->type);
                    v->setwholearray();
                    exprp p1 ( v );

                    ctx.exp_result.reset( nullptr );
                    if(tk(COMMA).parse(scan))
                    {
                        if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); }
                    }
                    LambdaExpectToken(CLOSEPARENS, );
                    SetExpr(exprp(new expr_lubound(lexloc, tok, std::move(p1), std::move(ctx.exp_result))));
                    return true;
                }

                case NUMBER:      { ctx.exp_lvalue = false; DoNumber(scan); return true; }
                case STRINGCONST: { ctx.exp_lvalue = false; DoString(scan); return true; }

                case IDENTIFIER:
                case FNIDENTIFIER:
                {
                    scan.unget_one();
                    /**** RVAL */
                    /* Var or const or function call.
                     * Collect it into an expr_var first. Then decide if to convert
                     * it to expr_userfun.
                     *
                     * Function calls look just like array variables.
                     * Only context will tell whether it should be converted into a FUNCTION.
                     */
                    lexloc = scan.GetLoc();

                    // Keep the value of "exp_lvalue".
                    // It may be cleared if the variable is an array reference
                    // and the array indexes include non-lvalue expressions.
                    bool lvalue_status = ctx.exp_lvalue;

                    if(true) // scope for ambiguous id parsing
                    {
                        /* Parse a potential variable reference */
                        auto it = scan.pos();

                        if(false)
                        {
                        Fail:
                            // Fail quietly, because this rule is an alternative
                            scan.revert(it);
                            return false;
                        }

                        /* This merely parses stuff, without context or type info */
                        std::unique_ptr<expr_var> root(nullptr);
                        expr_var* pivot = nullptr;

                        bool is_fn = false;

                        do {
                            LexLocation lexloc2 = scan.GetLoc();

                            if(tk(FNIDENTIFIER).parse(scan))
                            {
                                if(root)
                                    throw InvalidateAction("TYPEs cannot contain FN members");
                                is_fn = true;
                            }
                            else
                            {
                                if(!tk(IDENTIFIER).parse(scan)) goto Fail;
                                if(is_fn)
                                    throw InvalidateAction("FNs cannot contain TYPE elements");
                            }

                            std::string identifier = scan.GetInfo().str;

                            if(root)
                            {
                                if(HasTypeSuffix(identifier))
                                    throw InvalidateAction("TYPE member cannot have a type suffix");
                            }

                            std::unique_ptr<expr_var> v(new expr_var(lexloc2, identifier));

                            if(tk(OPENPARENS).parse(scan))
                            {
                                /* indexes */
                                do {
                                    ctx.exp_lvalue = true;
                                    LambdaExpectSubRule(func_param, goto Fail);
                                    v->addindex( ctx.exp_lvalue, std::move(ctx.exp_result) );
                                } while(tk(COMMA).parse(scan));

                                LambdaExpectToken(CLOSEPARENS, goto Fail);
                            }

                            if(!pivot)
                            {
                                root.reset(pivot = v.release());
                            }
                            else
                            {
                                /* It's a member. Therefore this whole construct
                                 * is a user type. User types cannot contain type suffixes.
                                 */
                                auto p = v.release();
                                pivot->addmember(p);
                                pivot = p;
                            }
                        } while(tk(PERIOD).parse(scan));

                        SetExpr( std::move(root) );
                    }

                    // ctx.exp_result now contains the expr_var.

                    /* If it has indexes, it can be ARRAY/FUNCTION/DEF name.
                     * If it has no indexes, it can be CONST/SCALAR/FUNCTIONNAME.
                     * If it has members, it was a user type.
                     */
                    expr_var* var = dynamic_cast<expr_var*> (&*ctx.exp_result);
                    if(!var)
                    {
                        throw InvalidateAction("Internal error: Invalid result from ambiguous_id");
                    }

                    const std::string name = var->getname();

                    bool is_static = in_sub && in_sub->is_static;

                    bool can_be_scalar = true;
                    bool can_be_array  = true;
                    bool can_be_funct  = true;
                    bool can_be_const  = true;

                    if(var->hasmember())
                    {
                        // If it has '.', it cannot be a CONST, a FUNCTION or a DEF.
                        // It can still be an array or a scalar.
                        can_be_const  = false;
                        can_be_funct  = false;
                    }

                    if(var->isarray())
                    {
                        // If it has '(', it cannot be a CONST or a scalar.
                        // It can still be an array, a FUNCTION call, or a DEF call.
                        can_be_const  = false;
                        can_be_scalar = false;
                        for(std::size_t b = var->numindexes(), a=0; a<b; ++a)
                            if(auto v = dynamic_cast<expr_var*> (&* var->getindex(a)))
                                if(v->iswholearray())
                                {
                                    // "a()" is only valid in a function call.
                                    // It cannot be an array index.
                                    can_be_array = false;
                                }
                    }
                    else
                    {
                        //can_be_array = false; -- it can still be an array!
                        // TODO: Explain how. Maybe the GET statement?
                    }

                    /* Create the relevant type of expression */

            #ifdef BINDING_DEBUG
                    dprintf(dp_declare, "%s may be: %s %s %s %s\n",
                        name,
                        can_be_scalar ? "scalar" : "",
                        can_be_array  ? "array" : "",
                        can_be_funct  ? "funct" : "",
                        can_be_const  ? "const" : "");
            #endif
                    if(can_be_const)
                    {
                        // true = allocates a new expr.
                        expr* c = FindConstant(name, true);
                        if(c)
                        {
                            // CONSTs are not lvalues.
                            SetExpr( std::move(exprp(c)) );
                            ctx.exp_lvalue = false;
                            return true;
                        }
                    }
                    if(can_be_funct)
                    {
                        const SubRoutine* s = FindSubFunc(name);
                        if(s)
                        {
                            // Function calls are not lvalues.
                            ctx.exp_lvalue = false;
                            if(!s->returntype)
                            {
                                //throw InvalidateAction("SUB calls cannot be included in expressions");

                                // Be quiet; this is an alternative in a parsing chain.
                                return false;
                            }
                            VerifySubParams(lexloc, var->getname(), *s, var->getindexes());
                            SetExpr( exprp( std::move(*var).convert_to_functioncall(s->returntype) ) );
                            ctx.exp_lvalue = false;
                            return true;
                        }
                    }
                    TypeP got_var;
                    if(can_be_scalar)
                    {
                        VarContext c = FindVariableFromScope(name, false);
                        if(c.info && c.info->type)
                        {
                            got_var = c.info->type;
                        }
                        else
                        {
                            // Implicitly define. Can however only implicitly define standard types.
                            if(var->hasmember())
                                throw InvalidateAction("Not defined as a user type (missing DIM?): " + name);
                            if(!var->isarray())
                            {
                                got_var = ImplicitlyDefineScalar(name, is_static, false, nullptr, lexloc);
            #ifdef BINDING_DEBUG
                                dprintf(dp_declare, "Tried to implicitly define scalar %s - %s\n",
                                    name, got_var?"success":"fail");
            #endif
                            }
                        }
                    }
                    if(can_be_array && !got_var)
                    {
                        VarContext c = FindVariableFromScope(name, true);
                        if(c.info && c.info->type)
                        {
                            got_var = c.info->type;
                        }
                        else
                        {
                            // Implicitly define. Can however only implicitly define standard types.
                            if(var->hasmember())
                                throw InvalidateAction("Not defined as a user type (missing DIM?): " + name);
                            if(var->isarray())
                            {
                                got_var = ImplicitlyDefineArray(name,
                                                                var->numindexes(),
                                                                option_base, 10,
                                                                is_static,false,nullptr,lexloc);
            #ifdef BINDING_DEBUG
                                dprintf(dp_declare, "Tried to implicitly define array %s - %s\n",
                                    name, got_var?"success":"fail");
            #endif
                            }
                        }
                    }
                    if(!got_var)
                    {
                        throw InvalidateAction("Duplicate definition?");
                    }

                    var->set_basetype(got_var);

                    TypeP pivot_found   = std::make_shared<TypeInfo>(*got_var);
                    expr_var* pivot_var = var;

                    for(;;)
                    {
                #ifdef BINDING_DEBUG
                        dprintf(dp_declare, "DeeperCheck: pivot(%s)=%s\n",
                            name, pivot_found->Dump());
                #endif
                        /* Check the members and number of array dimensions for match */
                        if(pivot_found->arraytype != TypeInfo::ParamArray)
                        {
                            if(pivot_var->numindexes() != pivot_found->dimensions.size())
                                throw InvalidateAction("Array dimensions do not match");

                            // addressing an element, not the array
                            pivot_found->dimensions.clear();
                            pivot_found->arraytype = TypeInfo::NotArray;
                        }
                        else
                        {
                            // Parameter arrays are more complicated, because their
                            // dimensions are unknown
                            // Assume the dimensions were matching. Check runtime!
                            pivot_found->dimensions.clear();
                            pivot_found->arraytype = TypeInfo::NotArray;
                        }

                        if(!pivot_var->hasmember())
                            break;

                        if(!pivot_found->members)
                            throw InvalidateAction("Cannot pass a struct as rvalue");

                        expr_var& mem = pivot_var->getmember();
                        const std::string mem_name = mem.getname();

                        TypeP memtype = pivot_found->members->GetMember(mem_name);
                        if(!memtype) throw InvalidateAction("No such member variable");
                        mem.set_type(memtype);
                        mem.set_basetype(memtype);

                        pivot_found = memtype;
                        pivot_var   = &mem;
                    }

                    var->set_type(pivot_found);
                    // var is typecast pointer from ctx.exp_result.
                    // The actual pointer in ctx.exp_result is not modified.

                    ctx.exp_lvalue = lvalue_status; // restore the lvalue-ness
                    return true;
                }

                default: break;
            }
            return false;

#define PARSE_PHASE 3
#include "data/func_parser.hh"
#undef PARSE_PHASE
        }, "a constant, a built-in function, or some other rvalue");

    void VerifySubParams(const LexLocation& lexloc, const std::string& subname, const SubRoutine& s,
                         const std::vector<std::pair<bool/*potential lvalue*/,exprp>>& params) const
    {
        // Verify each sub param.
        std::size_t num_params = std::min(params.size(), s.params.size());
        if(params.size() != s.params.size())
            yyerror("Incorrect number of parameters passed to sub '%s' - got %u, should be %u"_f
                    % subname
                    % params.size()
                    % s.params.size(),
                    lexloc);
        for(std::size_t a=0; a<num_params; ++a)
        {
            if(!s.params[a].type)
            {
                yywarning("Parameter %s type is not yet known, not verifying type"_f % s.params[a].name, lexloc);
                continue;
            }

            if(s.params[a].type->is_num()   != params[a].second->GetType()->is_num()
            || s.params[a].type->is_array() != params[a].second->GetType()->is_array())
            {
                yyerror("Type mismatch in parameter %u (%s, should be %s %s) to sub %s"_f
                        % (a+1)
                        % params[a].second->GetType()->Dump()
                        % s.params[a].type->Dump()  % s.params[a].name
                        % subname,
                        lexloc);
                continue;
            }

            if(s.params[a].passconvention == SubRoutine::ParamSpec::ByRef)
                if(params[a].first /* is potential lvalue */
                && *s.params[a].type != *params[a].second->GetType())
                {
                    yywarning("Type mismatch in non-BYVAL parameter %u (%s, should be %s %s) to sub %s. QuickBASIC would reject this code, but it may work in QBC if the parameter is automatically turned into BYVAL."_f
                              % (a+1)
                              % params[a].second->GetType()->Dump()
                              % s.params[a].type->Dump() % s.params[a].name
                              % subname,
                              lexloc);
                }
        }
    }

    void parse_subcall(const LexLocation& lexloc, scanner_t& scan, const std::string& subname, bool is_explicit) const
    {
        if(HasTypeSuffix(subname))
            yyerror("SUB names may not have a type suffix. If you meant to call a FUNCTION, you must use the function call as part of an expression.", lexloc);

        // TODO: check namespace of "subname"
        std::vector<std::pair<bool,exprp>> params;

        bool expected = is_explicit;

        if(is_explicit)
        {
            if(!tk(OPENPARENS).parse(scan)) goto no_params;
        }

        do {
            ctx.exp_result.reset( nullptr );

            ctx.exp_lvalue = true;
            if(expected)
                func_param.expected().parse(scan);
            else
                if(!func_param.parse(scan)) break;

            if(ctx.exp_result)
                params.emplace_back( ctx.exp_lvalue, std::move(ctx.exp_result) );

            expected = true;
        } while(tk(COMMA).parse(scan));

        if(is_explicit)
        {
            if(!tq(CLOSEPARENS).parse(scan)) goto no_params;
        }
        if(!expected && tk(EQUALS).parse(scan))
        {
            yyerror("Unexpected '='");
            return;
        }

no_params:;
        auto s = FindSubFunc(subname);
        if(!s)
        {
            yywarning("Implicitly declaring sub '%s'"_f % subname, lexloc);
            ImplicitlyDefineSub(subname, params);
        }
        else
        {
            VerifySubParams(lexloc, subname, *s, params);
        }

        SetStmt(stmtp(new stmt_subcall(lexloc, subname, std::move(params))));
    }

    void parse_if(scanner_t& scan) const
    {
        /* IF statements:
         *     - Long IF is accepted when !in_shortif
         *     - Short IF is accepted always, except...
         *     - Neither is accepted when in_block_inside_shortif
         */
        const block_setting<bool> block_marker(in_block, true);
        if(in_block_inside_shortif)
        {
            yyerror("IF statement cannot be used inside a control statement that is nested inside a single-line IF statement.");
        }

        if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); }

        std::unique_ptr<stmt_if> if_stmt(new stmt_if(scan.GetLoc(), std::move(ctx.exp_result)));

        auto lexloc = scan.GetLoc();

        bool is_shortif = false;
        // Now test what kind of IF statement we have.
        // If we get a GOTO, it's a shortif.
        auto it = scan.pos();
        if(tk(GOTO).parse(scan))
        {
            is_shortif = true;
            scan.revert(it);
        }
        else
        {
            // A "THEN" is required.
            LambdaExpectToken(THEN, );
            // Now, if we get a CRLF, we know it's not a shortif.
            it = scan.pos();
            if(tk(CRLF).parse(scan))
            {
                // Are shortifs accepted?
                if(in_shortif)
                {
                    yywarning("The multiline IF statement cannot be nested inside a single-line IF statement. Interpreting as a single-line IF statement.", lexloc);
                    is_shortif = true;
                }
                else
                {
                    is_shortif = false;
                }

                scan.revert(it); // Revert the CRLF, because ParseStatements() will require its presence.

                /* QuickBASIC requires that the long-form IF statement is the first statement
                 * on the line. We should produce at least a warning even if we don't replicate
                 * that restriction.
                 */
                if(!first_statement_on_line && !is_shortif)
                    yywarning("In QuickBASIC, the multi-line IF statement must be the first statement on the line", lexloc);
            }
            else
            {
                // Got something other than CRLF. It's a short-if.
                is_shortif = true;
            }
        }

        stmtp prev = std::move(ctx.stm_result); // Save the end of statements chain

        if(is_shortif)
        {
            bool got_else = false;
            bool got_stmt = false;

            std::list<std::pair<exprp, stmtp>> elseifp;
            stmtp thenp, elsep;

            const block_setting<bool> shortif_marker(in_shortif, true);

            for(;;)
            {
                first_statement_on_line = false;

                // Previous token is a "THEN" or a "ELSE".
                if(tk(NUMBER).parse(scan))
                {
                    /* Translate into GOTO */
                    DoNumericLabelRef(scan);

                    SetStmt(nullptr); // begin a new chain of statements (only GOTO will be inserted though)
                    SetStmt( stmtp(new stmt_goto(scan.GetLoc(), std::move(ctx.exp_result))) );

                    while(tk(COLONCHAR).parse(scan));
                }
                else
                {
                    SetStmt(nullptr); // begin a new chain of statements
                recover_shortif:
                    ParseStatements(scan, delimiter_requirement::optional, false, delimiter_requirement::optional);
                    if(DontExpectTokens(scan,{ENDIF},{CRLF})) goto end_shortif;
                    if(DontExpectTokens(scan,{UNTIL,LOOP,WEND,ENDSELECT,NEXT},{CRLF})) { goto recover_shortif; }
                end_shortif:;
                }

                if(ctx.stm_result) got_stmt = true;

                if(got_else)
                    elsep = std::move(ctx.stm_result);
                else
                    thenp = std::move(ctx.stm_result);

                if(got_else) break;
                if(!tk(ELSE).parse(scan)) break;
                got_else = true;
            }
            // There must be something after THEN and before CRLF, for it to be a valid shortif.
            if(!got_stmt && !got_else)
            {
                yyerror("A single-line IF statement must contain at least one statement", lexloc);
            }

            if_stmt->AddBody( std::move(thenp), std::move(elseifp), std::move(elsep) );
            SetStmt( std::move(if_stmt), std::move(prev) );
        }
        else
        {
            SetStmt(nullptr); // begin a new chain of statements

            auto firstdelim = delimiter_requirement::CRLF;
        recover_then:
            if(!ParseStatements(scan, firstdelim, false, delimiter_requirement::CRLF))
                {}
            if(DontExpectTokens(scan,{UNTIL,LOOP,WEND,ENDSELECT,NEXT},{ELSEIF,ELSE,ENDIF}))
                { firstdelim = delimiter_requirement::optional; goto recover_then; }

            std::list<std::pair<exprp, stmtp>> elseifp;
            stmtp thenp( std::move(ctx.stm_result) ), elsep;

            while(tk(ELSEIF).parse(scan))
            {
                if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); }
                exprp ex = std::move(ctx.exp_result); // ELSEIF condition

                LambdaExpectToken(THEN, );

                SetStmt(nullptr); // begin a new chain of statements
                auto firstdelim = delimiter_requirement::CRLF;
            recover_elseif:
                if(!ParseStatements(scan, firstdelim, false, delimiter_requirement::CRLF))
                    {}
                if(DontExpectTokens(scan,{UNTIL,CASE,THEN,LOOP,WEND,ENDSELECT,NEXT},{ELSEIF,ELSE,ENDIF}))
                    { firstdelim = delimiter_requirement::optional; goto recover_elseif; }

                if(ex)
                    elseifp.emplace_back( std::move(ex), std::move(ctx.stm_result) );
            }
            if(tk(ELSE).parse(scan))
            {
                SetStmt(nullptr); // begin a new chain of statements
                auto firstdelim = delimiter_requirement::CRLF;
            recover_else:
                if(!ParseStatements(scan, firstdelim, false, delimiter_requirement::CRLF))
                    {}
                if(DontExpectTokens(scan,{UNTIL,ELSEIF,CASE,THEN,LOOP,WEND,ENDSELECT,NEXT},{ENDIF}))
                    { firstdelim = delimiter_requirement::optional; goto recover_else; }

                elsep = std::move(ctx.stm_result);
            }

            if_stmt->AddBody( std::move(thenp), std::move(elseifp), std::move(elsep) );

            SetStmt( std::move(if_stmt), std::move(prev) );

            LambdaExpectToken(ENDIF, );
        }
    }

    void parse_for(scanner_t& scan) const
    {
        const block_setting<bool> block_marker(in_block, true);
        const block_setting<bool> fornext_marker(in_fornext, true);
        const block_setting<std::string> exitfor_marker(current_exitfor_label, "");

        LambdaExpectSubRule((var_target), return);

        LambdaExpectToken(EQUALS, return);

        exprp var  = std::move(ctx.exp_result);

        const expr_var& vardef = *dynamic_cast<const expr_var*>(var.get());

        const std::string& loopvar = vardef.getname();
        TypeP vartype = vardef.GetType();
        if(!vartype) throw InvalidateAction("Duplicate definition");
        if(!vartype->is_num()) throw InvalidateAction("Type mismatch");
        if(vardef.isarray()) throw InvalidateAction("FOR loop variable cannot be an array member");

        if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); }
        exprp begin = std::move(ctx.exp_result);

        LambdaExpectToken(TO, return);
        if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); }
        std::unique_ptr<stmt_for> for_stmt(new stmt_for(scan.GetLoc(), std::move(var),
                                                        std::move(begin), std::move(ctx.exp_result)) );

        if(tk(STEP).parse(scan))
        {
            if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); }
            for_stmt->step = std::move(ctx.exp_result);
        }
        else
            for_stmt->step.reset( new expr_number(1, TypeByte) );

        stmtp prev = std::move(ctx.stm_result); // Save the end of statements chain

        const block_setting<bool> shortifblock_marker(in_block_inside_shortif, in_shortif ? true : in_block_inside_shortif);

        auto firstdelim = delimiter_requirement::any;
    recover_for:
        if(!ParseStatements(scan, firstdelim, false, delimiter_requirement::any))
            { }
        if(DontExpectTokens(scan,{UNTIL,THEN,ELSE,ELSEIF,CASE,LOOP,WEND,ENDSELECT,ENDIF},{NEXT}))
            { firstdelim = delimiter_requirement::optional; goto recover_for; }

        for_stmt->bodyp = std::move(ctx.stm_result);

        if(tq(NEXT).parse(scan) && tk(IDENTIFIER).parse(scan))
        {
            std::string gotvar = scan.GetInfo().str;
            if(gotvar != loopvar)
                yyerror("NEXT without FOR (expected %s, got %s)"_f % loopvar % gotvar);
        }

        for_stmt->Optimize();
        SetStmt( std::move(for_stmt), std::move(prev) );

        if(!current_exitfor_label.empty())
        {
            AnchorLabelHere(current_exitfor_label);
            SetStmt( stmtp(new stmt_label(scan.GetLoc(), current_exitfor_label)));
        }
    }

    void parse_select(scanner_t& scan) const
    {
        const block_setting<bool> block_marker(in_block, true);

        LambdaExpectToken(CASE, return);

        if(!ParseExpr(scan)) { yyerror("Expected: expression"); return; }

        std::unique_ptr<stmt_select> select_stmt(new stmt_select(scan.GetLoc(), std::move(ctx.exp_result)));

        stmtp prev = std::move(ctx.stm_result); // Save the end of statements chain

        rule_t delim = tk(CRLF) | tk(COLONCHAR); if(in_shortif) delim = tk(COLONCHAR);

        delim.expected().parse(scan);
        while(delim.parse(scan)) {}

        const block_setting<bool> shortifblock_marker(in_block_inside_shortif, in_shortif ? true : in_block_inside_shortif);

        for(;;)
        {
            if(!tk(CASE).parse(scan)) break;

            LambdaExpectSubRule((casematch), break);
            exprp cond = std::move(ctx.exp_result);

            auto firstdelim = delimiter_requirement::any;
        recover_select:
            if(!ParseStatements(scan, firstdelim, false, delimiter_requirement::any))
                { }
            if(DontExpectTokens(scan,{UNTIL,LOOP,THEN,ELSE,ELSEIF,ENDIF,NEXT,WEND},{CASE,ENDSELECT}))
                { firstdelim = delimiter_requirement::optional; goto recover_select; }

            select_stmt->cases.emplace_back( std::move(cond), std::move(ctx.stm_result) );
        }

        SetStmt( std::move(select_stmt), std::move(prev) );
        if(tk(ENDSELECT).parse(scan)) return;
        (tk(CASE) | tk(ENDSELECT)).expected().parse(scan);
    }

    void parse_doloop(scanner_t& scan, QBtoken tok) const
    {
        const block_setting<bool> block_marker(in_block, true);
        const block_setting<bool> doloop_marker(in_doloop, true);
        const block_setting<std::string> exitdo_marker(current_exitdo_label, "");

        bool has_starting_condition = false;
        bool negated_condition      = false;

        std::unique_ptr<stmt_doloop> doloop_stmt(new stmt_doloop(scan.GetLoc()));
        if(tok == WHILE)
        {
            has_starting_condition = true;
            doloop_stmt->DisableEXITDO();
        }
        else
        {
            if(tk(WHILE).parse(scan))
                { has_starting_condition = true; }
            else if(tk(UNTIL).parse(scan))
                { has_starting_condition = negated_condition = true; }
        }

        if(has_starting_condition)
        {
            if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); goto condition_missing1; }
            if(negated_condition)
                ctx.exp_result.reset( new expr_unary(NOT, std::move(ctx.exp_result)) );
            doloop_stmt->precondition = std::move(ctx.exp_result);
          condition_missing1:;
        }

        stmtp prev = std::move(ctx.stm_result); // Save the end of statements chain

        const block_setting<bool> shortifblock_marker(in_block_inside_shortif, in_shortif ? true : in_block_inside_shortif);

        auto firstdelim = delimiter_requirement::any;
    recover_doloop:
        if(!ParseStatements(scan, firstdelim, false, delimiter_requirement::any))
            { }
        if(DontExpectTokens(scan,{THEN,ELSE,ELSEIF,ENDIF,CASE,NEXT,ENDSELECT,tok==WHILE?LOOP:WEND},{tok==WHILE?WEND:LOOP}))
            { firstdelim = delimiter_requirement::optional; goto recover_doloop; }

        doloop_stmt->bodyp = std::move(ctx.stm_result);

        doloop_stmt->SetPostLoc(scan.GetLoc());

        if(tok==WHILE)
        {
            LexLocation lexloc = scan.GetLoc();
            if(scan.eof())
            {
                if(!tq(WEND).parse(scan))
                    yyerror("WHILE without WEND; got end of file", lexloc);
            }
            else
            {
                auto it = scan.pos();
                if(!tk(WEND).parse(scan))
                {
                    yyerror("WHILE without WEND; got %s"_f % GetTokenName(scan.get()), lexloc);
                    scan.revert(it);
                }
            }
        }
        else
        {
            LambdaExpectToken(LOOP, );
        }

        if(tok != WHILE)
        {
            LexLocation lexloc = scan.GetLoc();
            bool has_ending_condition = false;
            if(tk(WHILE).parse(scan))
                { has_ending_condition = true; }
            else if(tk(UNTIL).parse(scan))
                { has_ending_condition = negated_condition = true; }

            if(has_ending_condition)
            {
                if(has_starting_condition)
                    yywarning("DO ... LOOP can contain a WHILE/UNTIL condition in the beginning or in the end, not both", lexloc);
                if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression", lexloc); }
                if(negated_condition)
                    ctx.exp_result.reset( new expr_unary(NOT, std::move(ctx.exp_result)) );
                doloop_stmt->postcondition = std::move(ctx.exp_result);
            }
        }

        SetStmt( std::move(doloop_stmt) , std::move(prev) );

        if(!current_exitdo_label.empty())
        {
            AnchorLabelHere(current_exitdo_label);
            SetStmt( stmtp(new stmt_label(scan.GetLoc(), current_exitdo_label)));
        }
        return;
    }

    void parse_subfunctiondefdeclare_attributes(scanner_t& scan,QBtoken tok,bool is_declare,
                                                bool& is_cdecl, bool& is_static, std::string& alias)
    {
        for(;;)
        {
            LexLocation loc = scan.GetLoc();
            auto it = scan.pos();
            switch(scan.get())
            {
                case STATIC:
                    if(is_declare) yyerror("'STATIC' is invalid in a 'DECLARE'", loc);
                    if(tok == DEF) yyerror("DEFs cannot be 'STATIC'", loc);
                    if(is_static)  yyerror("Duplicate 'STATIC' clause", loc);
                    is_static = true;
                    continue;
                case CDECL:
                    if(!is_declare) yyerror("'CDECL' is invalid outside 'DECLARE'", loc);
                    if(is_cdecl)    yyerror("Duplicate 'CDECL' clause", loc);
                    is_cdecl = true;
                    continue;
                case ALIAS:
                    if(!is_declare) yyerror("'ALIAS' is invalid outside 'DECLARE'", loc);
                    if(!alias.empty()) yyerror("Duplicate 'ALIAS' clause", loc);
                    if(tq(STRINGCONST).parse(scan)) alias = scan.GetInfo().str;
                    continue;
                default: ;
            }
            scan.revert(it);
            break;
        }
    }

    void parse_subfunctiondefdeclare(scanner_t& scan, QBtoken tok)
    {
        /* Note: SUBs cannot exist in SUBs. */

        bool is_declare = false;
        if(tok == DECLARE)
        {
            is_declare = true;
            auto it = scan.pos();
            tok = tk(SUB).parse(scan) ? SUB : FUNCTION;
            scan.revert(it);
            if(!(tk(SUB) | tk(FUNCTION)).expected().parse(scan)) return;
        }

#ifdef BINDING_DEBUG
        dprintf(dp_declare, "Declare sub/func/def...\n");
#endif
        if(in_sub || in_block)
        {
            yyerror("SUB/FUNCTION/DEF/DECLARE not allowed in control statements", scan.GetLoc());
        }

        QBtoken endtoken = tok==SUB ? ENDSUB : ENDFUNCTION;

        LexLocation identifier_lexlocation = scan.GetLoc();

        if(tok == DEF)
        {
            LambdaExpectToken(FNIDENTIFIER, return);
            endtoken = ENDDEF;
        }
        else
        {
            LambdaExpectToken(IDENTIFIER, return);
        }
        std::string subname = scan.GetInfo().str;
        std::vector<SubRoutine::ParamSpec> params;
        bool is_cdecl = false;
        bool is_static = false;
        std::string alias;

        if((tok == SUB) && HasTypeSuffix(subname))
            throw InvalidateAction("Invalid SUB name");

        // CDECL and ALIAS must be accepted before the parameter list.
        parse_subfunctiondefdeclare_attributes(scan,tok, is_declare, is_cdecl,is_static,alias);

        LexLocation lexloc = scan.GetLoc();
        if(is_declare ? tq(OPENPARENS).parse(scan)
                      : tk(OPENPARENS).parse(scan)) /* optional, but mandatory for DECLAREs */
        {
            if(tk(CLOSEPARENS).parse(scan))
            {
                if(!is_declare)
                    yywarning("() in non-DECLARE SUB/FUNCTION would be rejected by QuickBASIC 4.5 commandline compiler. Accepted here.",
                              lexloc);
            }
            else
            {
                do {
                    SubRoutine::ParamSpec param;

                    if(tk(BYVAL).parse(scan)) { param.SetByval(); }
                    else if(tk(SEG).parse(scan)) { param.SetSeg(); }

                    if(param.passconvention != SubRoutine::ParamSpec::ByRef && !is_declare)
                    {
                        yywarning("QuickBASIC or QB64 would not allow BYVAL/SEG here.", lexloc);
                    }

                    LambdaExpectToken(IDENTIFIER, goto sub_param_identifier_missing);

                    param.name     = scan.GetInfo().str;
                sub_param_identifier_missing:;
                    param.is_array = false;
                    param.was_modified = true; // assume worst
                    if(tk(OPENPARENS).parse(scan) && tq(CLOSEPARENS).parse(scan))
                        param.is_array = true;

                    lexloc = scan.GetLoc();
                    param.type = CreateTypeTemplate(param.name);
                    if(tk(AS).parse(scan))
                    {
                        if(HasTypeSuffix(param.name))
                            yyerror("Invalid AS together with type suffix", lexloc);
                        if(tk(ANY).parse(scan))
                        {
                            if(!is_declare || !param.is_array)
                                yywarning("AS ANY is only valid with arrays in DECLARE", lexloc);
                            if(is_declare)
                                param.type = nullptr;
                        }
                        else
                        {
                            ctx.typ_result = ( nullptr );
                            LambdaExpectSubRule((type), );
                            param.type = ctx.typ_result;
                        }
                    }
                    if(param.type && param.is_array)
                    {
                        param.type->arraytype = TypeInfo::ParamArray;
                    }
                    if(!param.name.empty())
                        params.emplace_back( std::move(param) );
                } while(tk(COMMA).parse(scan));
                LambdaExpectToken(CLOSEPARENS, );
            }
        }

        // STATIC must be accepted after the parameter list.
        parse_subfunctiondefdeclare_attributes(scan,tok, is_declare, is_cdecl,is_static,alias);

        TypeP returntype;
        if(tok != SUB)
            returntype = CreateTypeTemplate(subname);

        if(tok == FUNCTION || tok == SUB)
        {
            auto scalar = FindVariableFromScope(subname, false);
            auto array  = FindVariableFromScope(subname, true);
            if(scalar || array)
            {
                // Suggest a "DECLARE" statement in a warning message. Construct the DECLARE.
                std::string token = GetTokenName(tok);
                std::string declaration = "DECLARE %s %s"_f % token % subname;
                if(!params.empty())
                {
                    declaration += "(";
                    for(std::size_t a=0; a<params.size(); ++a)
                    {
                        const auto& param = params[a];
                        if(a) declaration += ", ";
                        declaration += param.name;
                        if(param.is_array) declaration += "()";
                        if(!HasTypeSuffix(param.name))
                        {
                            if(param.type) declaration += " AS " + param.type->Dump();
                            else if(param.is_array) declaration += " AS ANY";
                        }
                    }
                    declaration += ")";
                }
                yywarning("Defining %s '%s', but '%s' was already used as a variable. From this point onwards, the variable becomes unaccessible. If you did not want the variable in the first place, add this line to the program before the first use of %s: %s"_f
                          % token % subname % subname % subname % declaration,
                          lexloc);
            }
        }

        auto sub = DefineSubFunc(is_declare, subname, returntype, params, is_static, is_cdecl, alias);
        if(!sub)
            yyerror("Duplicate definition of %s"_f % subname, lexloc);

        if(is_declare)
            (const_cast<SubRoutine*>(sub))->declared_at = identifier_lexlocation;
        else
            (const_cast<SubRoutine*>(sub))->defined_at = identifier_lexlocation;

        lexloc = scan.GetLoc();
        auto it = scan.pos();
        bool short_form = false;
        switch(QBtoken tok2 = scan.get())
        {
            case CRLF:
                // CRLF is always ok!
                break;
            case EQUALS:
                short_form = true;
                // Short-form DEF
                if(tok != DEF)
                {
                    yyerror("Only DEFs can be defined in short form", lexloc);
                    // Parse it anyway, to avoid a cascade of syntax errors.
                }
                break;
            default:
                yyerror("Expected: %s; got %s"_f
                        % (tok == DEF ? "end of line or '='" : "end of line")
                        % GetTokenName(tok2), lexloc);
        }

        // Revert the CRLF (or any invalid token) so that the subrule for statements will parse it instead.
        if(!short_form)
            scan.revert(it);

        if(!is_declare || short_form)
        {
            /* For DEFs, ALL variables are SHARED even if not declared SHARED */
            EnterSubFuncScope(subname, tok == DEF);

            const block_setting<const SubRoutine*> block_marker(in_sub, sub);

            if(short_form)
            {
                if(!ParseExpr(scan)) { yyerror("Expected: expression"); return; }

                // The sub contains just one statement.
                if(returntype)
                {
                    auto e = new expr_returnvalueholder(lexloc, subname);
                    e->set_type(returntype);
                    ExitSubFuncScope(subname, stmtp(new stmt_let(lexloc, exprp(e), std::move(ctx.exp_result)) ) );
                }
                else
                {
                    // Even the nonsensical "SUB x = 5" can be compiled.
                    ExitSubFuncScope(subname, stmtp(new stmt_if(lexloc, std::move(ctx.exp_result)) ) );
                }
            }
            else
            {
                const block_setting<std::string> exitsub_marker(current_exitsub_label, "");

                stmtp prev = std::move(ctx.stm_result); // Save the end of statements chain
                SetStmt(nullptr); // begin a new chain of statements

                auto firstdelim = delimiter_requirement::CRLF;
            recover_sub:
                if(!ParseStatements(scan, firstdelim, false, delimiter_requirement::CRLF))
                    {}
                if(DontExpectTokens(scan,{UNTIL,THEN,ELSE,ELSEIF,ENDIF,CASE,ENDSELECT,LOOP,WEND,NEXT,ENDTYPE},{endtoken}))
                    { firstdelim = delimiter_requirement::optional; goto recover_sub; }

                if(!current_exitsub_label.empty())
                {
                    AnchorLabelHere(current_exitsub_label);
                    SetStmt( stmtp(new stmt_label(scan.GetLoc(), current_exitsub_label)));
                }

                ExitSubFuncScope(subname, std::move(ctx.stm_result));

                LexLocation lexloc = scan.GetLoc();
                if(!tk(endtoken).parse(scan))
                {
                    // Check if there is another type of end-token instead.
                    if((tk(ENDSUB) | tk(ENDFUNCTION) | tk(ENDDEF)).expected().parse(scan))
                        yywarning("Expected: " + GetTokenName(endtoken), lexloc);
                }

                // Reset the statement context from earlier.
                // Note that we did not add any new statements to the chain.
                SetStmt( std::move(prev), nullptr );
            }
        }
    }

    void parse_dimstmt(const LexLocation& lexloc, scanner_t& scan, QBtoken tok) const
    {
        // Note: If the DIM parameters are not constants, we
        //       should probably make the array automatically $DYNAMIC.
        enum { regular_dim, dim_shared, dim_static, shared_import } mode = regular_dim;
        switch(tok)
        {
            case DIM:
            case REDIM:
            default:
                mode = regular_dim;
                if(tk(SHARED).parse(scan))
                {
                    if(in_sub)
                        yyerror("DIM SHARED invalid in SUB/FUNCTION", lexloc);
                    // all vars in this definition will be shared
                    mode = dim_shared;
                }
                else
                {
                    /* If the SUB is declared STATIC, set is_static */
                    if(in_sub && in_sub->is_static)
                        mode = dim_static;
                }
                break;
            case STATIC:
                if(!in_sub)
                    yyerror("STATIC invalid outside SUB/FUNCTION", lexloc);
                mode = dim_static;
                break;
            case SHARED:
                if(!in_sub)
                    yyerror("SHARED invalid outside SUB/FUNCTION", lexloc);
                mode = shared_import;
                break;
            case COMMON:
                if(in_sub || in_block)
                    yyerror("COMMON not allowed in control statements", lexloc);
                yywarning("COMMON not supported yet; treated as regular DIM", lexloc);
                mode = regular_dim;
                if(tk(SHARED).parse(scan)) mode = dim_shared;
                if(tk(SLASH).parse(scan))
                {
                    LambdaExpectToken(IDENTIFIER, );
                    std::string common_blockname = scan.GetInfo().str;
                    LambdaExpectToken(SLASH, );
                }
                break;
        }
#ifdef BINDING_DEBUG
        fprintf(stderr, "DIM: %s, %s, %s\n",
            mode==dim_shared ? "Shared" : "Not shared",
            mode==dim_static ? "Static" : "Not static",
            in_sub ? (in_sub->is_static ? "Static sub" : "Non-static sub")
                   : "Not sub");
#endif
        /* DIM and REDIM.
         * Note: REDIM can only be applied to $DYNAMIC arrays,
         *             not scalars, utypes or $STATIC arrays.
         *
         * Note: If the array has not previously been declared,
         *       declare it as $DYNAMIC if REDIM was used even if $STATIC was active.
         */

        do {
            std::string varname;
            LexLocation lexloc = scan.GetLoc();
            LambdaExpectToken(IDENTIFIER, goto dim_fail_ident);

            varname = scan.GetInfo().str;
        dim_fail_ident:;
            std::vector<std::pair<exprp,exprp> > dim_exprs;
            bool is_array = false;

            if(tk(OPENPARENS).parse(scan))
            {
                is_array = true;
                /* Should also support mere () for STATIC and SHARED statements */
                if(tok == DIM || tok == REDIM || !tk(CLOSEPARENS).parse(scan))
                {
                    do {
                        exprp first, second;

                        if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); goto dim_fail_second; }

                        second = std::move(ctx.exp_result);
                    dim_fail_second:;
                        if(tk(TO).parse(scan))
                        {
                            first = std::move(second);
                            if(!ParseExpr(scan) || ctx.exp_result->is_num().is_false()) { yyerror("Expected: numeric expression"); goto dim_fail_second_again; }
                            second = std::move(ctx.exp_result);
                    dim_fail_second_again:;
                        }
                        if(!first)
                            first.reset( new expr_number((long)option_base, TypeInt) );

                        dim_exprs.emplace_back(std::move(first), std::move(second));
                    } while(tk(COMMA).parse(scan));
                    LambdaExpectToken(CLOSEPARENS, );
                }
            }

            TypeP type;

            if(tk(AS).parse(scan))
            {
                LambdaExpectSubRule((this->type), goto dim_fail_expr);
                type = ctx.typ_result;
#ifdef BINDING_DEBUG
                dprintf(dp_declare, "DIM AS type: %s\n", type ? type->Dump() : "NULL");
#endif
            }

            if(varname.empty()) goto dim_fail_expr;

            if(mode == shared_import)
            {
                if(!dim_exprs.empty())
                    yyerror("Explicit array dimensions are ignored in the SHARED statement", lexloc);
                SubScopeImportSharedVariable(UCase(varname), type, is_array);
            }
            else
            {
                if(!Do_Dim(lexloc, varname,
                           std::move(dim_exprs),
                           std::move(type),
                           tok == REDIM,
                           mode==dim_shared,
                           mode==dim_static))
                {
                    yyerror("Failed to dimension "+varname, lexloc);
                }
            }
        dim_fail_expr:;
        } while(tk(COMMA).parse(scan));
    }

    bool DontExpectTokens(scanner_t& scan, const std::initializer_list<QBtoken>& what_dont_expect,
                                           const std::initializer_list<QBtoken>& what_do_expect) const
    {
        bool something_unaccepted = false;

        auto it = scan.pos();
        for(; !scan.eof(); it = scan.pos())
        {
            LexLocation lexloc = scan.GetLoc();
            QBtoken tok = scan.get();

            bool unacceptable = false;
            bool dont_expect_list_empty = true;
            for(auto acceptable_tok : what_dont_expect)
            {
                dont_expect_list_empty = false;
                unacceptable = true;
                if(tok == acceptable_tok)
                    { unacceptable = false; break; }
            }
            /* Anything that we know for sure it can't ever begin a statement */
            switch(tok)
            {
                case USING: case BASE: case ACCESS: case RANDOM:
                case OUTPUT: case APPEND: case BINARY: case LOCK:
                case AS: case ALIAS: case CDECL: case TO:
                case AND: case OR: case XOR: case IMP: case EQV:
                case NOTEQUAL: case LESSOREQUAL: case GREATEROREQUAL: case GREATERTHAN: case LESSTHAN:
                case MOD: case PLUS: case BKSLASH: case ASTERISK: case CIRCUMFLEX:
                case OPENPARENS: case CLOSEPARENS:
                case extSHL: case extSHR:
                    unacceptable = false;
                    break;

                // Also handle function names here.
                #include "data/nonstatements.hh"
                yyerror("Unexpected %s (functions can only be called in evaluated context)"_f % GetTokenName(tok), lexloc);
                if(tk(OPENPARENS).parse(scan))
                {
                    do ParseExpr(scan); while(tk(COMMA).parse(scan));
                    if(tk(CLOSEPARENS).parse(scan)) {}
                }

                default: break;
            }

            if(unacceptable) break;

            std::string expected;
            for(auto expected_tok : what_do_expect)
            {
                if(expected.empty())
                    expected += "; expected ";
                else
                    expected += " or ";
                expected += GetTokenName(expected_tok);
            }

            switch(tok)
            {
                case SPC:
                case TAB:
                case USING:        yyerror("%s without PRINT%s"_f % GetTokenName(tok) % expected, lexloc); break;
                case BASE:         yyerror("BASE without OPTION" + expected, lexloc); break;
                case ACCESS:
                case RANDOM:
                case OUTPUT:
                case INPUT:
                case APPEND:
                case BINARY:
                case LOCK:         yyerror("%s without OPEN%s"_f % GetTokenName(tok) % expected, lexloc); break;
                case AS:           yyerror("AS without TYPE/DECLARE/OPEN/DIM/REDIM" + expected, lexloc); break;
                case THEN:
                case ELSE:
                case ELSEIF:
                case ENDIF:        yyerror("%s without IF%s"_f % GetTokenName(tok) % expected, lexloc); break;
                case CASE:
                case ENDSELECT:    yyerror("%s without SELECT%s"_f % GetTokenName(tok) % expected, lexloc); break;
                case UNTIL:        yyerror("UNTIL without DO/LOOP" + expected, lexloc); break;
                case LOOP:         yyerror("LOOP without DO" + expected, lexloc); break;
                case ENDDEF:       yyerror("END DEF without DEF" + expected, lexloc); break;
                case ENDSUB:       yyerror("END SUB without SUB" + expected, lexloc); break;
                case ENDFUNCTION:  yyerror("END FUNCTION without FUNCTION" + expected, lexloc); break;
                case ENDTYPE:      yyerror("END TYPE without TYPE" + expected, lexloc); break;
                case WEND:         yyerror("WEND without WHILE" + expected, lexloc); break;
                case NEXT:         yyerror("NEXT without FOR" + expected, lexloc); break;
                default: yyerror("Unexpected " + GetTokenName(tok) + expected, lexloc);
            }
            something_unaccepted = true;
            if(dont_expect_list_empty) return something_unaccepted;
        }
        scan.revert(it);
        return something_unaccepted;
    }

public:
    QB_parser()
    {
    #ifdef PARSER_DEBUG
        type.setname("type");
        anylabeltarget.setname("anylabeltarget");
        step_coordinate.setname("step_coordinate");
        plain_coordinate.setname("plain_coordinate");
        casematch.setname("casematch");
        onestatement.setname("statement");
        var_target.setname("var_target");
        autofilenum.setname("autofilenum");
        func_param.setname("func_param");
        expr_meat.setname("expr_meat");
    #endif
    }

    bool parse(scanner_t& scan) const
    {
        /* THE MAIN PARSING RULE */

        /* Parse long statements */
        ParseLabels(scan); // We're at the beginning of a line, so parse possible labels first
        while(!scan.eof())
        {
            ParseStatements(scan, delimiter_requirement::optional, false, delimiter_requirement::optional);
            if(!DontExpectTokens(scan, {}, {})) break;
        }
        return true;
    }

    #undef expr
};

/************************************/

#include <iostream> // For std::cout
#include <fstream>

bool ParseAndCompile(const std::string& filename, const std::string& outfilename)
{
    /*setbuf(stdin,NULL);*/
    FILE* fp = stdin;
    bool want_stdin = filename.empty() || filename == "-";

    if(!want_stdin)
    {
        fp = std::fopen(filename.c_str(), "rt");
        if(!fp)
        {
            std::perror(filename.c_str());
            return false;
        }
    }

    yyStartFile(fp, want_stdin ? "<stdin>" : filename.c_str());

    Lex<QBtoken> lexer;
    scanner_t scan(lexer.begin(), lexer.end());
    QB_parser pa;

    pa.parse(scan);

    if(!scan.eof())
        yyerror("Incomplete parse\n", scan.pos().GetLoc());

    if(outfilename.empty() || outfilename == "-")
        Compile(std::cout, &*ctx.stm_result, global_data);
    else
    {
        std::ofstream out;
        out.open(outfilename, std::ios_base::out | std::ios_base::trunc);
        Compile(out, &*ctx.stm_result, global_data);
    }
    return true;
}
