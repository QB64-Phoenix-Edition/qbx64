#define PARSER_CLIKE_MAX_CASES 7

#include "expr.hh"
//#include "dimdef.hh"
//#include "casevalue.hh"
#include "binding.hh"
#include "stmt.hh"

#include "lexer.hh"
#include "tokens.hh"

//#define LEXER_DEBUG
//#define PARSER_DEBUG

#include "parser.hh"
#include "parser_lexiterator.hh"

typedef Lex<QBtoken>::iterator iterator_t;
typedef scanner<iterator_t> scanner_t;

#define tk(x) ch_p((QBtoken)x)
#define tq(x) ch_p((QBtoken)x).expected()

#define AP const iterator_t=iterator_t(),const iterator_t=iterator_t()
namespace
{
    unsigned option_base = 0;
    std::vector<std::string> global_data;

    struct Context
    {
    public:
        exprp exp_lhs;
        exprp exp_result;
        
        stmtp stm_lhs;
        stmtp stm_result;
        
        QBtoken token;
        exprp param1, param2, param3, param4, param5;
        stmtp stmt1, stmt2, stmt3;
    public:
        Context() : token((QBtoken)0)
        {
        }
    };
    Context ctx;
    std::list<Context> saved_contexts;
    
    void SetExpr(exprp new_res)
    {
        ctx.exp_lhs    = ctx.exp_result;
        ctx.exp_result = new_res ? new_res->optimized() : new_res;
    }
    
    /////////////////////////////////

    template<typename E>
    struct DoBinaryExpr
    {
        void act(int op) const
        {
            SetExpr(new E( (QBtoken)op, ctx.exp_lhs, ctx.exp_result));
        }
    };
    
    template<typename E>
    struct DoUnaryExpr
    {
        void act(int op) const
        {
            SetExpr(new E( (QBtoken)op, ctx.exp_result));
        }
    };
    
    template<typename E>
    struct DoZnaryExpr
    {
        void act(int op) const
        {
            SetExpr(new E( (QBtoken)op ));
        }
    };
    
    template<typename E>
    struct Do_2_ParamFunc { void act(int op) const
        { SetExpr(new E( (QBtoken)op, ctx.param1,ctx.param2)); } };
    template<typename E>
    struct Do_3_ParamFunc { void act(int op) const
        { SetExpr(new E( (QBtoken)op, ctx.param1,ctx.param2,ctx.param3)); } };

    /////////////////////////////////

    template<typename ActionT, typename T>
    const lambda void(ActionT,T) (const iterator_t& ,const iterator_t& )
    int_act_a(T p)
    {
        return const lambda void(const iterator_t& ,const iterator_t& )
        {
            __ctx(ActionT()).act(__ctx(p));
        };
    }
    
    /////////////////////////////////

    template<typename ActionT, typename T>
    const lambda void(ActionT,T&) (const iterator_t& ,const iterator_t& )
    int_act_ref_a(T& p)
    {
        return const lambda void(const iterator_t& ,const iterator_t& )
        {
            __ctx(ActionT()).act(__ref(p));
        };
    }
    
    /////////////////////////////////

    template<typename T>
    const lambda void(T&) (const iterator_t&,const iterator_t&)
    assign_a(T& v)
    {
        return const lambda void(const iterator_t& begin,const iterator_t& end)
        {
            if(begin != end) __ref(v) = *begin;
        };
    }

    template<typename T, typename S>
    const lambda void(T&,S&) (const iterator_t&,const iterator_t&)
    assign_a(T& t, const S& s)
    {
        return const lambda void(const iterator_t& begin,const iterator_t& end)
        {
            if(begin != end) __ref(t) = __ref(s);
        };
    }

    /////////////////////////////////

    const lambda void(stmtp&) (const iterator_t&, const iterator_t&)
    stmtsave_a(stmtp& ext)
    {
        return const lambda void(const iterator_t&, const iterator_t&)
        {
            __ref(ext) = ctx.stm_result;
        };
    }
    
    /////////////////////////////////

    const lambda void(exprp&) (const iterator_t&, const iterator_t&)
    exprsave_a(exprp& ext)
    {
        return const lambda void(const iterator_t&, const iterator_t&)
        {
            __ref(ext) = ctx.exp_result;
        };
    }
    
    /////////////////////////////////

    template<typename T>
    void DoUnaryStmt(AP)
    {
        ctx.stm_result = new T(ctx.exp_result);
    }
    
    /////////////////////////////////
    
    void DoNumber(scanner_t& scan)
    {
        SetExpr(new expr_number(scan.GetInfo().number));
    }
    void DoString(scanner_t& scan)
    {
        SetExpr(new expr_string(scan.GetInfo().str));
    }
    
    void DoNumericLabelRef(scanner_t& scan)
    {
        SetExpr(new expr_label(scan.GetInfo().number));
    }

    void DoIdLabelRef(scanner_t& scan)
    {
        std::string id = scan.GetInfo().str;
        if(HasTypeSuffix(id)) throw InvalidateAction("Not a label");
        SetExpr(new expr_label(DeclareAsLabelInCurrentScope(id)));
    }

    struct ExprPrioItem
    {
        exprp    exp;
        QBtoken  tok;
        unsigned prio;
    };
};
#undef AP

struct Ctx1 /* enter context */
{
    void operator() () const
    {
        saved_contexts.push_back(ctx);
        ctx = Context();
    }
};
struct Ctx0 /* exit context */
{
    void operator() () const
    {
        exprp e = ctx.exp_result;
        stmtp s = ctx.stm_result;
        ctx = saved_contexts.back();
        saved_contexts.pop_back();
        
        /* If the subcontext produced an expression or a statement,
         * import them to the calling context
         */
        if(e)ctx.exp_result = e;
        if(s)ctx.stm_result = s;
    }
};

typedef rule<scanner_t, Ctx1, Ctx0> rule_t;

class QB_parser: public parser<QB_parser>
{
    rule_t program;
    rule_t sub_params_decl;
    rule_t separator, type;
    rule_t anylabeltarget, printspec;
    rule_t print_cursor_ctrl;
    rule_t plain_coordinate;
    rule_t step_coordinate;

    rule_t comparison_operator;
    
    rule_t longstatement;
    rule_t shortstatement;
    rule_t colonchars_shortstatements_and_colonchar;
    rule_t shortif;
    rule_t casematch2, casematch, simplestatement;

    rule_t expr_meat,
           var_target,
           autofilenum,
           ambiguous_id;

    rule_t expr;
    
    #define num_expr           expr
    #define bool_expr          expr
    #define string_expr        expr
    #define string_or_num_expr expr
    #define dummy_expr         expr
    
    #define LambdaParseBody(x)  ((x).parse(scan))
    
    #define Do_0_Param(ret_type) \
      { DoZnaryExpr<ret_type>().act(tok); return true; }

    #define Do_1_Param(ret_type, p1type) \
      if(( tk('(') >> p1type >> tk(')')).parse(scan)) \
      { DoUnaryExpr<ret_type>().act(tok); return true; }
    
    #define Do_2_Param(ret_type, p1type,p2type) \
      if(('(' >> p1type [exprsave_a(ctx.param1)] \
              >> ',' \
              >> p2type [exprsave_a(ctx.param2)] \
              >> ')' \
         ).parse(scan)) \
      { Do_2_ParamFunc<ret_type>().act(tok); return true; }
     
    #define Do_1or2_Param(ret_type, p1type,p2type) \
      ctx.token = tok; \
        return \
       ('(' >> p1type [exprsave_a(ctx.param1)] >> \
        (        tk(')') \
          [ int_act_ref_a<DoUnaryExpr<ret_type> >(ctx.token) ] \
               | p2type [exprsave_a(ctx.param2)] >> \
                 tk(')') \
          [ int_act_ref_a<Do_2_ParamFunc<ret_type> >(ctx.token) ] \
        ) \
       ).parse(scan);
  
public:
    QB_parser()
    {
        program = *longstatement
       
        >> LambdaParser
       (const lambda bool(scanner_t& scan)
        {
            while(!scan.eof())
            {
                QBtoken tok = scan.get();
                switch(tok)
                {
                    case COLONCHAR:
                    case CRLF: break;
                    
                    case ENDIF:        throw InvalidateAction("END IF without IF");
                    case ENDDEF:       throw InvalidateAction("END DEF without DEF");
                    case ENDSUB:       throw InvalidateAction("END SUB without SUB");
                    case ENDFUNCTION:  throw InvalidateAction("END FUNCTION without FUNCTION");
                    case ENDSELECT:    throw InvalidateAction("END SELECT without SELECT");
                    case LOOP:         throw InvalidateAction("LOOP without DO or WEND without WHILE");
                    case LOOPWHILE:    throw InvalidateAction("LOOP without DO");
                    case LOOPUNTIL:    throw InvalidateAction("LOOP without DO");
                    case ENDTYPE:      throw InvalidateAction("END TYPE without TYPE");
                    case NEXT:         throw InvalidateAction("NEXT without FOR");
                    default: throw InvalidateAction("Unexpected " + GetTokenName(tok));
                }
            }
            return true;
        });

        sub_params_decl =
            '('
              >> (
                   (!(tk(BYVAL) | tk(SEG))
                 >> tq(IDENTIFIER).expected()
                 >> if_p(tk(AS)) [ type ]
                    /* if(IsDefinedAsSubFuncVarConst(*$1)) { YYABORT; } */
                   ) % ','
                 )
         >> ')';
        
        separator = switch_p [ case_p<COLONCHAR> (eps_p),
                               case_p<CRLF> (eps_p)
                             ];

        type = LambdaTokParser(
            const lambda bool(QBtoken tok, scanner_t& scan)
            {
                switch(tok)
                {
                    case INTEGER:
                    case SINGLE:
                    case DOUBLE:
                    case LONG:
                        return true;
                    case STRING:
                        if((tk('*').parse(scan)))
                        {
                            tk(NUMBER).expected().parse(scan);
                        }
                        return true;
                    case IDENTIFIER:
                        /*
                            if(!IsType(*$1)) { YYABORT; }
                        */
                        return true;
                    default: break;
                }
                return false;
            }).expected();

        /**** LVAL */
        var_target =
            ambiguous_id
        |   FNIDENTIFIER;
        
        autofilenum = LambdaParser(
            const lambda bool(scanner_t& scan)
            {
                if(tk(FILENUM).parse(scan))
                    { DoNumber(scan); return true; }
                else
                    return __ref(num_expr).parse(scan);
            });
        
        anylabeltarget = LambdaTokParser(
            const lambda bool(QBtoken tok, scanner_t& scan)
            {
                if(tok == NUMBER)
                    { DoNumericLabelRef(scan); return true; }
                if(tok == IDENTIFIER)
                    { DoIdLabelRef(scan); return true; }
                return false;
            });
            
        printspec =
        (
            tk(USING) >> string_expr.expected() >> tq(';')
            >> (expr % (tk(',') | tk(';')))
               /* params for format, delimiter identity=insignifncant */
            >> !print_cursor_ctrl /* a print_cursor_ctrl may be given last */
        )
        | do_p[ expr | eps_p ].while_p(print_cursor_ctrl);
                /* two exprs in row is invalid, must be delimited by cursor_ctrl */
                /* many cursor_ctrls in row is valid */
                /* whether the call ends with cursor_ctrl, is important */
        
        print_cursor_ctrl = tk(',') | tk(';');

        plain_coordinate = '(' >> num_expr >> tk(',') >> num_expr >> ')';
        step_coordinate = !tk(STEP) >> plain_coordinate;

        longstatement =
        (   /* a label statement */
            /* must be checked before simplestatement */
            switch_p
            [
                case_p<NUMBER> (eps_p),
                case_p<IDENTIFIER> ( tk(COLONCHAR) )
            ]
        | (
            LambdaTokParser(
            const lambda bool(QBtoken tok, scanner_t& scan)
            {
                switch(tok)
                {
                    case IF:
                    {
                        if(!__ref(bool_expr).expected().parse(scan)) break;
                        
                        autoptr<stmt_if> if_stmt = new stmt_if;
                        if_stmt->condition = ctx.exp_result;
                        
                        /* Use tk instead of tq, to enable shortif without problems */
                        if(!tk(THEN).parse(scan)) break;
                        if(!tk(CRLF).parse(scan)) break;

                        while(__ref(longstatement).parse(scan));
                        
                        if_stmt->thenp = ctx.stm_result;
                        
                        while(tk(ELSEIF).parse(scan))
                        {
                            __ref(bool_expr).expected().parse(scan);
                            exprp ex = ctx.exp_result;
                            
                            tq(THEN).parse(scan);
                            while(__ref(longstatement).parse(scan));
                            stmtp st = ctx.stm_result;
                            
                            if_stmt->elseifp.push_back(std::make_pair(ex, st));
                        }
                        if(tk(ELSE).parse(scan))
                        {
                            while(__ref(longstatement).parse(scan));
                            if_stmt->elsep = ctx.stm_result;
                        }
                        ctx.stm_result = &*if_stmt;
                        return tq(ENDIF).parse(scan);
                    }
                    
                    case SELECT:
                    {
                        if(!tq(CASE).parse(scan)) break;
                        
                        if(!__ref(expr).expected().parse(scan)) break;

                        autoptr<stmt_select> select_stmt = new stmt_select;
                        select_stmt->ref = ctx.exp_result;
                        
                        if(!__ref(separator).expected().parse(scan)) break;
                        while(tk(CASE).parse(scan))
                        {
                            if(!__ref(casematch2).expected().parse(scan)) return false;
                            exprp cond = ctx.exp_result;
                            if(!__ref(separator).expected().parse(scan)) break;
                            while(__ref(longstatement).parse(scan));
                            stmtp st = ctx.stm_result;
                            select_stmt->cases.push_back(std::make_pair(cond, st));
                        }
                        ctx.stm_result = &*select_stmt;
                        return tq(ENDSELECT).parse(scan);
                    };


                    case FOR:
                    {
                        if(!tq(IDENTIFIER).parse(scan)) break;
                        std::string loopvar = scan.GetInfo().str;
                        
                        if(!tq('=').parse(scan)) break;

                        autoptr<stmt_for> for_stmt = new stmt_for;
                        for_stmt->var = new expr_var(loopvar);

                        if(!__ref(num_expr).expected().parse(scan)) break;
                        for_stmt->begin = ctx.exp_result;
                        
                        if(!tq(TO).parse(scan)) break;
                        if(!__ref(num_expr).expected().parse(scan)) break;
                        for_stmt->end = ctx.exp_result;
                        if(tk(STEP).parse(scan))
                        {
                            if(!__ref(num_expr).expected().parse(scan)) break;
                            for_stmt->step = ctx.exp_result;
                        }
                        if(!__ref(separator).expected().parse(scan)) break;
                        while(__ref(longstatement).parse(scan));
                        for_stmt->bodyp = ctx.stm_result;
                        
                        if(!tq(NEXT).parse(scan)) break;
                        
                        if(tk(IDENTIFIER).parse(scan))
                        {
                            std::string gotvar = scan.GetInfo().str;
                            if(gotvar != loopvar)
                                throw InvalidateAction
                                    ("NEXT without FOR (expected "+loopvar+", got "+gotvar+")");
                        }
                        return true;
                    }

                     /* do while ... loop
                        do until ... loop
                        do ... loop
                        do ... loop while
                        do ... loop until */
                    case DO:
                    case DOWHILE:
                    case DOUNTIL:
                        if(tok != DO) __ref(bool_expr).expected().parse(scan);
                        __ref(separator).expected().parse(scan);
                        while(__ref(longstatement).parse(scan));
                        switch(scan.get())
                        {
                            case LOOP: return true;
                            case LOOPWHILE:
                            case LOOPUNTIL:
                                if(tok == DO)
                                    return __ref(bool_expr).expected().parse(scan);
                            default: break;
                        }
                        break; // no end token matched. error.
                        
                    /* TODO: SUBs cannot exist in SUBs. */
                    case SUB:
                    case FUNCTION:
                    case DEF:
                    {
                        QBtoken endtoken = tok==SUB ? ENDSUB : ENDFUNCTION;
                        
                        if(tok == DEF)
                        {
                            if(!tq(FNIDENTIFIER).parse(scan)) break;
                            endtoken = ENDDEF;
                        }
                        else
                        {
                            if(!tq(IDENTIFIER).parse(scan)) break;
                        }
                        
                        __ref(sub_params_decl).parse(scan); // optional
                        
                        if(tok != DEF)
                        {
                            tk(STATIC).parse(scan); // optional
                        }
                        
                        if(!tk(CRLF).parse(scan))
                        {
                            if(tok == DEF) break; // no harm, try an onliner format later!
                            // otherwise (SUB/FUNCTION):
                            return false;
                        }
                        
                        /* TODO: Verify parameters and other syntax */
                        
                        while(__ref(longstatement).parse(scan));
                        
                        
                        if(!tq(endtoken).parse(scan))
                        {
                            // It gave a warning. Check if there's another type
                            // of end-token instead.
                            if(!(tk(ENDSUB) | tk(ENDFUNCTION) | tk(ENDDEF)).parse(scan))
                            {
                                break;
                            }
                        }
                        
                        /* TODO: create the sub/function/def */
                        return true;
                    }
                    
                    /* TODO: TYPE cannot exist in SUBs.
                     * However, Quickbasic allows them inside control structures.
                     * But they are unconditional.
                     */
                    case TYPE: return LambdaParseBody(
                        tq(IDENTIFIER) >> tq(CRLF)
                     >>(+(
                          *tk(CRLF)/* empty line is ok in typedef */
                        >>
                         (
                          (
                           (tk(IDENTIFIER) >> tq(AS) >> __ref(type)
                                /* { define it
                                   }
                               */
                           ) % ','
                          )
                          >> tq(CRLF)
                         )
                       ) ).expected()
                     >> tq(ENDTYPE)
                    );
                   default: break;
                }
                return false;
            })
          | simplestatement
          ) >> separator.expected()
        |   shortif >> tq(CRLF)
        |   separator
        );
        
        colonchars_shortstatements_and_colonchar =
            LambdaParser(
            const lambda bool(scanner_t& scan)
            {
                if(!tq(COLONCHAR).parse(scan))return false;
                bool got_colonchar = true;
                iterator_t it = scan.pos();
                while(!scan.eof())
                {
                    if(tk(COLONCHAR).parse(scan))
                    {
                        it = scan.pos();
                        got_colonchar = true;
                        continue;
                    }
                    if(!got_colonchar) break;
                    if(!__ref(shortstatement).parse(scan)) break;
                    got_colonchar=false;
                }
                if(got_colonchar) return true;
                scan.revert(it);
                return false;
            });
        
        /* shortstatement does not include trailing COLONCHARs. */
        shortstatement =
            /* statements that can be included between online THEN and ELSE */
            /* Does not include shortif. */
            simplestatement
        |   LambdaTokParser(
            const lambda bool(QBtoken tok, scanner_t& scan)
            {
                switch(tok)
                {
                    case FOR:
                    {
                        if(!tq(IDENTIFIER).parse(scan)) break;
                        std::string loopvar = scan.GetInfo().str;

                        if(!tq('=').parse(scan)) break;

                        autoptr<stmt_for> for_stmt = new stmt_for;
                        for_stmt->var = new expr_var(loopvar);

                        if(!__ref(num_expr).expected().parse(scan)) break;
                        for_stmt->begin = ctx.exp_result;
                        
                        if(!tq(TO).parse(scan)) break;
                        if(!__ref(num_expr).expected().parse(scan)) break;
                        for_stmt->end = ctx.exp_result;
                        if(tk(STEP).parse(scan))
                        {
                            if(!__ref(num_expr).expected().parse(scan)) break;
                            for_stmt->step = ctx.exp_result;
                        }

                        if(!__ref(colonchars_shortstatements_and_colonchar).parse(scan))
                            break;
                        for_stmt->bodyp = ctx.stm_result;
                        
                        if(!tq(NEXT).parse(scan)) break;
                        
                        if(tk(IDENTIFIER).parse(scan))
                        {
                            std::string gotvar = scan.GetInfo().str;
                            if(gotvar != loopvar)
                                throw InvalidateAction
                                    ("NEXT without FOR (expected "+loopvar+", got "+gotvar+")");
                        }
                        return true;
                    }
                    case SELECT:
                    {
                        if(!tq(CASE).parse(scan)) break;
                        
                        if(!__ref(expr).expected().parse(scan)) break;

                        autoptr<stmt_select> select_stmt = new stmt_select;
                        select_stmt->ref = ctx.exp_result;
                        
                        if(!__ref(separator).parse(scan)) break;
                        while(tk(CASE).parse(scan))
                        {
                            if(!__ref(casematch2).expected().parse(scan)) return false;
                            exprp cond = ctx.exp_result;
                            
                            if(!__ref(colonchars_shortstatements_and_colonchar).parse(scan))
                                return false;
                            stmtp st = ctx.stm_result;
                            select_stmt->cases.push_back(std::make_pair(cond, st));
                        }
                        ctx.stm_result = &*select_stmt;
                        return tq(ENDSELECT).parse(scan);
                    };
                    
                     /* do while ... loop
                        do until ... loop
                        do ... loop
                        do ... loop while
                        do ... loop until */
                    case DO:
                    case DOWHILE:
                    case DOUNTIL:
                        if(tok != DO) __ref(bool_expr).expected().parse(scan);
                        __ref(colonchars_shortstatements_and_colonchar).expected().parse(scan);
                        switch(scan.get())
                        {
                            case LOOP: return true;
                            case LOOPWHILE:
                            case LOOPUNTIL:
                                if(tok == DO)
                                    return __ref(bool_expr).expected().parse(scan);
                            default: break;
                        }
                        break;
                   default: break;
                }
                return false;
            });
        
        shortif = LambdaTokParser(
            const lambda bool(QBtoken tok, scanner_t& scan)
            {
                if(tok != IF) return false;
                if(!__ref(bool_expr).expected().parse(scan)) return false;
                
                autoptr<stmt_if> if_stmt = new stmt_if;
                if_stmt->condition = ctx.exp_result;
                
                if(!tq(THEN).parse(scan)) return false;
                
                bool got_else = false;
                bool got_stmt = false;
                for(;;)
                {
                    if(tk(NUMBER).parse(scan))
                    {
                        /* Translate into GOTO */
                        ctx.stm_result = new stmt_goto(new expr_label(scan.GetInfo().number));
                        got_stmt = true;
                        
                        while(tk(COLONCHAR).parse(scan));
                    }
                    else
                    {
                        bool stmt_ok = true;
                        while(!scan.eof())
                        {
                            if(tk(COLONCHAR).parse(scan))
                            {
                                got_stmt = true;
                                stmt_ok = true;
                                continue;
                            }
                            if(!stmt_ok) break;
                            if(__ref(shortstatement).parse(scan))
                            {
                                got_stmt = true;
                                stmt_ok = false;
                                continue;
                            }
                            if(__ref(shortif).parse(scan))
                            {
                                got_stmt = true;
                                break;
                            }
                            break;
                        }
                    }
                    
                    if(got_else)
                        if_stmt->elsep = ctx.stm_result;
                    else
                        if_stmt->thenp = ctx.stm_result;
                    
                    if(got_else) break;
                    if(!tk(ELSE).parse(scan)) break;
                    got_else = true;
                }
                ctx.stm_result = &*if_stmt;
                return got_stmt || got_else;
            });
        
        comparison_operator =
          switch_p
          [
            case_p<NOTEQUAL> (eps_p),
            case_p<LESSOREQUAL> (eps_p),
            case_p<GREATEROREQUAL> (eps_p),
            case_p<'>'> (eps_p),
            case_p<'<'> (eps_p),
            case_p<'='> (eps_p)
          ];
        
        casematch2 = casematch
         >> while_p( tk(',') )
                [ casematch [ int_act_a<DoBinaryExpr<expr_caseor> >(0) ] ];
        
        casematch =
                tk(ELSE)                    /* $$ = new casevalues(ELSE);   */
                    [ int_act_a<DoZnaryExpr<expr_caseelse> >(0) ]
            |   tk(IS) >> comparison_operator.expected() [ assign_a(ctx.token) ]
                       >> expr
                    [ int_act_ref_a<DoUnaryExpr<expr_caseis> >(ctx.token) ]
            |   expr [ exprsave_a(ctx.param1) ]
                     >> ( tk(TO) >> expr.expected() [ exprsave_a(ctx.param2) ]
                    [ int_act_a<Do_2_ParamFunc<expr_caserange> > (0) ]
                        | eps_p
                    [ int_act_a<DoUnaryExpr<expr_caseis> > ('=') ]
                        );

        simplestatement =
            LambdaTokParser
            (
                const lambda bool(QBtoken tok, scanner_t& scan)
                {
                    switch(tok)
                    {
                        /* */
                        case LET:
                        {
                            return
                                __ref(var_target).expected().parse(scan) &&
                                tq('=').parse(scan) &&
                                __ref(expr).parse(scan);
                        }
                        
                        /* explicit sub call */
                        case CALL: return LambdaParseBody(
                            tk(IDENTIFIER) >> !('(' >> (__ref(expr) % ',') >> ')')
                        );
                
                        /* single-line DEF. multiline DEF is already caught in longstatement. */
                        /* TODO: Don't allow inside a control structure such as IF,FOR,SUB. */
                        case DEF: return LambdaParseBody(
                            tq(FNIDENTIFIER) >> !__ref(sub_params_decl)
                            >> tq('=') >> __ref(expr)
                        );
               
                        /* Note: QuickBasic allows CONSTs in control structures.
                         * But they are unconditional.
                         */
                        case CONST: return LambdaParseBody(
                            tq(IDENTIFIER) >> tq('=') >> __ref(expr).expected()
                        );
                        
                        /* TODO: OPTION BASE cannot exist in SUBs.
                         * Note: QuickBasic allows OPTION BASE in control structures.
                         * But they are unconditional. Also, only 1 is allowed.
                         * Attempt to use more will produce compile-time error
                         * "Array already dimensioned".
                         */
                        case OPTION_BASE:
                            if(!tq(NUMBER).parse(scan)) return false;
                            if(scan.GetInfo().number != 0.0
                            && scan.GetInfo().number != 1.0)
                            {
                                throw InvalidateAction("Expected: 0 or 1\n");
                            }
                            option_base = (unsigned)scan.GetInfo().number;
                            return true;

                        /* TODO: DATA cannot exist in SUBs.
                         * However, Quickbasic allows them inside control structures.
                         * But they are unconditional.
                         */
                        case DATA:
                          do {
                            if(tk(STRINGCONST).parse(scan))
                            {
                                fprintf(stderr, "Data(%s)\n", scan.GetInfo().str.c_str());
                                global_data.push_back(scan.GetInfo().str);
                            }
                            else
                            {
                                fprintf(stderr, "Data(%s)\n", "");
                                global_data.push_back(std::string());
                            }
                          } while( tk(',').parse(scan) );
                          return true;
                        
                        /* TODO: STATIC keyword is invalid outside SUB/FUNCTION. */
                        case STATIC: return LambdaParseBody(
                            (
                               tk(IDENTIFIER)
                            >> if_p(tk('(')) [ tk(')') ]
                            >> if_p(tk(AS)) [ __ref(type) ]
                            ) % ','
                        );

                        /* TODO: STATIC keyword is invalid outside SUB/FUNCTION. */
                        case SHARED: return LambdaParseBody(
                            (
                               tk(IDENTIFIER)
                            >> if_p(tk('(')) [ tk(')') ]
                            >> if_p(tk(AS)) [ __ref(type) ]
                            ) % ','
                        );

                        /* TODO: DECLARESUB is invalid after the first statement and in SUB/FUNC */
                        case DECLARESUB: return LambdaParseBody(
                            tq(IDENTIFIER) >> ((tk('(') >> ')') | __ref(sub_params_decl) )
                         >> !tk(CDECL)
                         >> if_p(tk(ALIAS)) [tk(STRINGCONST)]
                        );
                        
                        /* TODO: DECLAREFUNCTION is invalid after the first statement and in SUB/FUNC */
                        case DECLAREFUNCTION: return LambdaParseBody(
                            tq(IDENTIFIER) >> ((tk('(') >> ')') | __ref(sub_params_decl) )
                         >> !tk(CDECL)
                         >> if_p(tk(ALIAS)) [tk(STRINGCONST)]
                        );
                         
                        /* TODO: COMMON is invalid after the first statement and in SUB/FUNC */
                        case COMMON: return LambdaParseBody(
                           !tk(SHARED)
                         >> if_p(tk('/')) [ tk(IDENTIFIER) >> '/' ]
                         >> (tq(IDENTIFIER) % ',')
                         >> tq(CRLF)
                        );
                        
                        /* data commands */
                        
                        case RESTORE:
                            if(__ref(anylabeltarget).parse(scan))
                            {
                                  unsigned dataptr = 0; 
                                  expr_label* i = dynamic_cast<expr_label*> (&*ctx.exp_result);
                                  dataptr = TranslateLabelToDataPtr(i->get_label());
                                  ctx.stm_result = new stmt_restore(dataptr);
                            }
                            else
                            {
                                  ctx.stm_result = new stmt_restore(0);
                            }
                            return true;
                            
                        case READ:
                         return LambdaParseBody(
                            __ref(var_target) [ &DoUnaryStmt<stmt_read> ]
                            % ','
                        );
                       
                        case DIM:
                        case REDIM:
                            return LambdaParseBody(
                            /* DIM and REDIM.
                             * Note: REDIM can only be applied to $DYNAMIC arrays,
                             *             not scalars, utypes or $STATIC arrays.
                             */
                            !tk(SHARED) /* optional word */
                            >>  ((
                                    tk(IDENTIFIER)
                                    /* if(IsDefinedAsSubFuncVarConst(*$1)) { YYABORT; } */
                                 >> if_p(tk('(')) /* array dimension */
                                    [ (( __ref(num_expr) >> if_p(tk(TO)) [ __ref(num_expr) ]
                                       ) % ',') >> ')' ]
                                 >> if_p(tk(AS)) [ __ref(type) ]
                                 ) % ',')
                        );
                        
                        case ERASE: return LambdaParseBody(
                                /* For static arrays, ERASE clears their contents to zero.
                                 * For dynamic arrays, ERASE shrinks them to zero. */
                                __ref(var_target) % ','
                            );
                        
                        /* system commands */
                        case SYSTEM: return LambdaParseBody(
                            !__ref(string_expr));
                        case POKE: return LambdaParseBody(
                            __ref(num_expr) >> tk(',') >> __ref(num_expr));
                        case OUT: return LambdaParseBody(
                            __ref(num_expr) >> tk(',') >> __ref(num_expr));
                        case WAIT: return LambdaParseBody(
                            __ref(num_expr)
                         >> tk(',')
                         >> __ref(num_expr)
                         >> if_p(tk(',')) [ __ref(num_expr) ] );
                        case DEFSEG: return LambdaParseBody(
                            if_p(tk('=')) [ __ref(num_expr) ] );
                        
                        /* control commands */
                        
                        case EXITDEF: return true;
                        case EXITDO: return true;
                        case EXITFOR: return true;
                        case EXITSUB: return true;
                        case EXITFUNCTION: return true;
                        case STOP: return true;
                        case END: return true;
                        case RESUME: return LambdaParseBody(
                            tk(NEXT)
                        |   __ref(anylabeltarget)
                        |   eps_p);
                        case RETURN: return LambdaParseBody(
                            !__ref(anylabeltarget));
                        case GOTO: return LambdaParseBody(
                            __ref(anylabeltarget));
                        case GOSUB: return LambdaParseBody(
                            __ref(anylabeltarget));

                        /* graphics commands */
                        
                        case LOCATE: return LambdaParseBody(
                            !__ref(num_expr) >> repeat_p(0,4) [tk(',') >> !__ref(num_expr) ]
                            /* row, col, cursor_vis, cursor_start, cursor_stop */
                            ); /* cursor_end */
                        case SCREEN: return LambdaParseBody(
                            !__ref(num_expr) >> repeat_p(0,3) [tk(',') >> !__ref(num_expr) ]
                            /* mode, colorswitch, apage, vpage */
                            );
                        case PAINT: return LambdaParseBody(
                               __ref(step_coordinate)
                            >> !(tk(',')
                            >> !__ref(string_or_num_expr) /* pattern/paint */
                            >> !(tk(',')
                            >> !__ref(num_expr) /* bordercolor */
                            >> !(tk(',')
                            >> !__ref(string_expr))))); /* background */
                        case COLOR: return LambdaParseBody(
                            !__ref(num_expr) >> repeat_p(0,2) [tk(',') >> !__ref(num_expr) ]
                            /* fgcolor, bgcolor, border */
                        );
                        case CIRCLE: return LambdaParseBody(
                                 __ref(step_coordinate)
                              >> tk(',') >> __ref(num_expr) /* radius */
                              >> repeat_p(0,4) [tk(',') >> !__ref(num_expr)]
                                /* color, start, end, aspect */
                        );
                        case GET: return LambdaParseBody(
                               __ref(step_coordinate) >> tk('-') >> __ref(step_coordinate)
                            >> tk(',') >> __ref(var_target));
                        case PUT: return LambdaParseBody(
                               __ref(step_coordinate)
                            >> tk(',') >> __ref(var_target)
                            >> if_p(tk(','))
                                [ tk(XOR) | tk(PSET) | tk(PRESET) | tk(AND) | tk(OR) ]);
                                /* tk(XOR) is default */
                        case VIEWPRINT: return LambdaParseBody(
                                !(__ref(num_expr) >> tk(TO) >> __ref(num_expr)));
                        case VIEW: return LambdaParseBody(
                                !tk(SCREEN)
                             >> __ref(plain_coordinate) >> tk('-') >> __ref(plain_coordinate)
                             >> !(tk(',')
                             >> !__ref(num_expr) /* color */
                             >> !(tk(',')
                             >> !__ref(num_expr)))); /* border */
                        case PALETTE: return LambdaParseBody(
                                tk(USING) >> __ref(var_target)
                            |   !(__ref(num_expr) >> tk(',') >> __ref(num_expr)));
                        case PSET: return LambdaParseBody(
                                __ref(step_coordinate)
                             >> !(tk(',')
                             >> !__ref(num_expr))); /* color */
                        case PRESET: return LambdaParseBody(
                                __ref(step_coordinate)
                               >> !(tk(',')
                               >> !__ref(num_expr))); /* color */
                        case LINE: return LambdaParseBody(
                                !__ref(step_coordinate) >> tk('-') >> __ref(step_coordinate)
                             >> !(tk(',')
                             >> !__ref(num_expr) /* color */
                             >> !(tk(',')
                             >> !tk(IDENTIFIER) /* tk(B) | tk(BF) */
                             >> !(tk(',')
                             >> !__ref(num_expr))))); /* style (16-bit int mask) */
                        case DRAW: return LambdaParseBody(
                                __ref(string_expr));
                        case CLS: return LambdaParseBody(
                                !__ref(num_expr));

                        /* I/O commands */
                        
                        case OPEN:
                        {
                            if(!__ref(string_expr).expected().parse(scan)) return false;
                            exprp param1 = ctx.exp_result; /* 1:filename, 2:mode */
                            
                            QBtoken mode = RANDOM;
                            int access=0;  // 1=read, 2=write
                            int locking=0; // 0=shared, 1=read, 2=write
                            bool access_defined=false;
                            bool locking_defined=false;
                        OpenLoop:
                            switch(scan.get())
                            {
                                case FOR:
                                    switch(mode=scan.get())
                                    {
                                        case RANDOM: access=3; goto OpenLoop;
                                        case OUTPUT: access=2; goto OpenLoop;
                                        case INPUT:  access=1; goto OpenLoop;
                                        case APPEND: access=2; goto OpenLoop;
                                        case BINARY: access=3; goto OpenLoop;
                                        default:
                                            throw InvalidateAction("Expected RANDOM, OUTPUT, INPUT, APPEND or BINARY");
                                    }
                                case ACCESS:
                                {
                                    iterator_t it = scan.pos();
                                    if(access_defined) throw InvalidateAction("Duplicate ACCESS clause");
                                    if(scan.get() == READ) access|=1; else scan.revert(it);
                                    it = scan.pos();
                                    if(scan.get() == WRITE) access|=2; else scan.revert(it);
                                    if(!access) throw InvalidateAction("Expected READ or WRITE");
                                    access_defined = true;
                                    goto OpenLoop;
                                }
                                case SHARED:
                                    if(locking_defined) throw InvalidateAction("Duplicate LOCK or SHARED clause");
                                    locking_defined=true;
                                    locking=0; goto OpenLoop;
                                case LOCK:
                                {
                                    iterator_t it = scan.pos();
                                    if(locking_defined) throw InvalidateAction("Duplicate LOCK or SHARED clause");
                                    if(scan.get() == READ) locking|=1; else scan.revert(it);
                                    it = scan.pos();
                                    if(scan.get() == WRITE) locking|=2; else scan.revert(it);
                                    if(!locking) throw InvalidateAction("Expected READ or WRITE");
                                    locking_defined=true;
                                    goto OpenLoop;
                                }
                                case AS:  break;  // it's syntax 1
                                case ',': break; // it's syntax 2
                                default: return false;
                            }
                            bool oldsyntax = access == 0;
                            
                            if(!__ref(autofilenum).expected().parse(scan)) return false;
                            exprp filenum = ctx.exp_result;
                            
                            exprp reclen;
                            exprp filename = param1;
                            if(oldsyntax)
                            {
                                if(!tq(',').parse(scan)) return false;
                                if(!__ref(string_expr).expected().parse(scan)) return false;
                                filename = ctx.exp_result;
                                
                                /* TODO: parse param1, get access mode (O/I/R/B/A) */
                                
                                if(tk(',').parse(scan))
                                {
                                    if(!__ref(num_expr).expected().parse(scan))return false;
                                    reclen = ctx.exp_result;
                                }
                            }
                            else if(tk(LEN).parse(scan))
                            {
                                if(!tq('=').parse(scan)) return false;
                                if(!__ref(num_expr).expected().parse(scan))return false;
                                reclen = ctx.exp_result;
                            }
                            
                            // We now have:
                            //  mode (token)
                            //    or param1 (string expr), which should be parsed
                            //  access (bitmask)
                            //  locking (bitmask)
                            //  filename (string expr)
                            //  reclen (null, or int expr)
                            
                            if(oldsyntax)
                                ctx.stm_result = new stmt_fileopen(
                                    filename, param1, access, locking, reclen);
                            else
                                ctx.stm_result = new stmt_fileopen(
                                    filename, mode,  access, locking, reclen);
                            return true;
                        }
                        
                        case CLOSE: return LambdaParseBody(
                            !(__ref(autofilenum) % ',')); /* empty list = close all files */
                        
                        case LPRINT:
                        case PRINT: return LambdaParseBody(
                            __ref(printspec));
                        
                        case PRINT_F: return LambdaParseBody(
                            __ref(autofilenum) >> tk(',') >> __ref(printspec));
                        
                        /* event commands */
                        case PLAY: return LambdaParseBody((
                            (switch_p
                             [
                                case_p<STOP> ( eps_p ),
                                case_p<OFF>  ( eps_p ),
                                case_p<ON>   ( eps_p )
                             ]
                           | (__ref(string_expr) % ',')
                            ).expected()
                             ));
                        case TIMER:
                         return LambdaParseBody((
                             switch_p
                             [
                                case_p<STOP> ( eps_p ),
                                case_p<OFF>  ( eps_p ),
                                case_p<ON>   ( eps_p )
                             ].expected()));
                        case KEY: return LambdaParseBody(
                            (switch_p
                             [
                                case_p<LIST> ( eps_p ),
                                case_p<OFF>  ( eps_p ),
                                case_p<ON>   ( eps_p )
                             ]
                           |  __ref(num_expr) >> tk(',') >> __ref(string_expr)
                            ).expected()
                             );
                        case ON_PLAY: 
                        case ON_KEY:
                        case ON_TIMER:
                                      return LambdaParseBody(
                            '(' >> __ref(num_expr) >> ')'
                                >> tk(GOSUB) >> __ref(anylabeltarget)
                             );
                        case ON_ERROR: return LambdaParseBody(
                            tk(GOTO) >> __ref(anylabeltarget)
                             );
                        case ON:
                        {
                            if(!__ref(expr).expected().parse(scan)) break;
                            autoptr<stmt_select> select_stmt = new stmt_select;
                            select_stmt->ref = ctx.exp_result;
                            
                            bool is_goto = false;
                            if(tk(GOSUB).parse(scan)) is_goto=false;
                            else if(tk(GOTO).parse(scan)) is_goto=true;
                            else throw InvalidateAction("Expected: GOTO or GOSUB");
                            
                            for(int value=0; ; ++value)
                            {
                                if(!__ref(anylabeltarget).expected().parse(scan)) break;
                                exprp tg = ctx.exp_result;
                                exprp ex = new expr_caseis(
                                    (QBtoken)'=', new expr_number(value));
                                
                                if(is_goto)
                                    select_stmt->cases.push_back(
                                        std::make_pair(ex, new stmt_goto(tg)));
                                else
                                    select_stmt->cases.push_back(
                                        std::make_pair(ex, new stmt_gosub(tg)));
                                
                                if(!tk(',').parse(scan)) break;
                                ++value;
                            }
                            ctx.stm_result = &*select_stmt;
                            return true;
                        }
                        default: break;
                    }
                    return false;
                }
            )
        
        |   /* assign */
            var_target >> '=' >> expr
            
        |   /* implicit sub call */
            /* Must be tested after assignstatement */
            tk(IDENTIFIER) >> !(expr % ',')  /* Calling a SUB */
            /*
                if(IsDefinedAsNonSub(*$1)) { YYABORT; }
            */
            ;
        
        expr = LambdaParser(const lambda bool(scanner_t& scan)
        {
            iterator_t it = scan.pos();
            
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
             *  9 MOD
             * 10 \
             * 11 * /
             * 12 unary -  (using token "IF" here)
             * 13 ^
             */
            unsigned prio = 0;
            std::vector<ExprPrioItem> priostack;
            
            #define BINARY_OP(level, op) \
                while(prio >= level) PRIO_RETURN(); \
                PRIO_ENTER_OP(level, op)
    
            const lambda (unsigned&,std::vector<ExprPrioItem>&) (int,QBtoken)
            PRIO_ENTER_OP = const lambda void(int level, QBtoken op)
            {
                /*
                fprintf(stderr, "prio=%u, enter %u(%s)\n",
                    __ref(prio), level,
                    GetTokenName(op).c_str());
                */
                ExprPrioItem tmp;
                tmp.prio = __ref(prio);
                tmp.tok = op;
                tmp.exp = ctx.exp_result;
                __ref(prio) = level;
                __ref(priostack).push_back(tmp);
            };
            const lambda (std::vector<ExprPrioItem>&,unsigned&) ()
            PRIO_RETURN = const lambda void()
            {
                if(__ref(priostack).empty())
                {
                    fprintf(stderr, "error: PRIO_RETURN called when empty (prio=%u)\n",
                        __ref(prio));
                }
                const ExprPrioItem& top = __ref(priostack).back();
                switch(top.tok)
                {
                    case NOT:
                        //fprintf(stderr, "Creating NOT <...>\n");
                        if(!ctx.exp_result->is_num()) goto TypeMismatch;
                        SetExpr(new expr_unary(NOT, ctx.exp_result));
                        break;
                    case IF: // unary minus
                        //fprintf(stderr, "Creating MINUS <...>\n");
                        if(!ctx.exp_result->is_num()) goto TypeMismatch;
                        SetExpr(new expr_unary((QBtoken)'-', ctx.exp_result));
                        break;
                    default:
                        fprintf(stderr, "Creating %s <%s>, <%s>\n",
                            GetTokenName(top.tok).c_str(),
                            typenameof(*top.exp).c_str(),
                            typenameof(*ctx.exp_result).c_str()
                        );
                        bool string_ok = false;
                        switch(top.tok)
                        {
                            case '+': case '<': case '>': case '=':
                            case NOTEQUAL: case LESSOREQUAL: case GREATEROREQUAL:
                                string_ok = true;
                            default: break;
                        }
                        if(string_ok)
                        {
                            if(ctx.exp_result->is_num()
                            != top.exp->is_num()) goto TypeMismatch;
                        }
                        else
                        {
                            if(top.exp->is_num().is_false()) goto TypeMismatch;
                            if(ctx.exp_result->is_num().is_false()) goto TypeMismatch;
                        }
                        switch(top.tok)
                        {
                            case IMP: // a IMP b = b OR NOT a
                              { exprp p = ctx.exp_result;
                                SetExpr(new expr_unary(NOT, top.exp));
                                SetExpr(new expr_binary(OR, ctx.exp_result, p));
                                break; }
                            case EQV: // a EQV b = NOT(a XOR b)
                                SetExpr(new expr_binary(XOR, top.exp, ctx.exp_result));
                                SetExpr(new expr_unary(NOT, ctx.exp_result));
                                break;
                            default:
                                SetExpr(new expr_binary(top.tok, top.exp, ctx.exp_result));
                        }
                        break;
                }
                __ref(prio) = top.prio;
                __ref(priostack).pop_back();
                return;
            TypeMismatch:
                throw InvalidateAction("Type mismatch\n");
            };
            
            bool first = true;
        Continues:
            if(!scan.eof()) /* check unary */
            {
                iterator_t unary_it = scan.pos();
                switch( (int) scan.get())
                {
                    case NOT: PRIO_ENTER_OP(6, NOT); goto Continues;
                    case '-': PRIO_ENTER_OP(6, IF); goto Continues;
                    default: scan.revert(unary_it);
                }
            }
            if(first)
                { first=false; if(!__ref(expr_meat).parse(scan)) goto Fail; }
            else
                { if(!__ref(expr_meat).expected().parse(scan)) goto Fail; }
            
            if(!scan.eof()) /* check binary */
            {
                iterator_t opr_it = scan.pos();
                QBtoken opr = scan.get();
                switch( (int) opr)
                {
                    case IMP: BINARY_OP(1, opr); goto Continues;
                    case EQV: BINARY_OP(2, opr); goto Continues;
                    case XOR: BINARY_OP(3, opr); goto Continues;
                    case OR:  BINARY_OP(4, opr); goto Continues;
                    case AND: BINARY_OP(5, opr); goto Continues;
                    // unary NOT
                    case NOTEQUAL: case LESSOREQUAL: case GREATEROREQUAL:
                    case '>': case '<': case '=':
                              BINARY_OP(7, opr); goto Continues;
                    case '+': case '-':
                              BINARY_OP(8, opr); goto Continues;
                    case MOD: BINARY_OP(9, opr); goto Continues;
                    case '\\': BINARY_OP(10, opr); goto Continues;
                    case '*': case '/':
                              BINARY_OP(11, opr); goto Continues;
                    // unary -
                    case '^': BINARY_OP(13, opr); goto Continues;
                    default: break;
                }
                scan.revert(opr_it);
            }
            while(!priostack.empty()) { PRIO_RETURN(); }
            return true;
        Fail:
            scan.revert(it);
            return false;
        });
        
        expr_meat =
            '(' >> expr >> ')'
           
        |   LambdaTokParser
            (
                const lambda bool(QBtoken tok, scanner_t& scan)
                {
                    switch(tok)
                    {
                        // numeric -> numeric functions
                        case ABS: case ATN: case CDBL: case CINT: case CLNG:
                        case COS: case CSNG: case EXP: case FIX: case INP:
                        case INT: case LOG: case LPOS: case PEEK: case SPC:
                        case SQR: case TAB: case TAN:
                        case LOC: case LOF:
                            Do_1_Param(expr_builtin_numeric, __ref(num_expr))
                            break;
            
                        // string -> numeric functions
                        case ASC: case CVD: case CVI: case CVL: case CVS:
                        case VAL:
                            Do_1_Param(expr_builtin_numeric, __ref(string_expr))
                            break;
                        
                        // numeric -> string functions
                        case CHR_S: case HEX_S: case MKD_S: case MKI_S:
                        case MKL_S: case MKS_S: case OCT_S: case SPACE_S:
                        case STR_S:
                            Do_1_Param(expr_builtin_string, __ref(num_expr))
                            break;
                       
                        // string -> string functions
                        case LCASE_S: case LTRIM_S: case RTRIM_S: case UCASE_S:
                            Do_1_Param(expr_builtin_string, __ref(string_expr))
                            break;
                        
                        // implied -> numeric functions
                        case CSRLIN: case ERL: case ERR: case FREEFILE: case TIMER:
                             Do_0_Param(expr_builtin_numeric)

                        // implied -> string functions
                        case DATE_S: case INKEY_S: case TIME_S:
                             Do_0_Param(expr_builtin_string)
          
                        case ENVIRON_S:
                             Do_1_Param(expr_builtin_string, __ref(string_or_num_expr))
          
                        case LEN:
                             Do_1_Param(expr_builtin_numeric, __ref(expr)) /* any type */
                             
                        case FRE:
                             Do_1_Param(expr_builtin_numeric, __ref(string_or_num_expr))
          
                        case PLAY: case POS:
                             Do_1_Param(expr_builtin_numeric, __ref(dummy_expr))
          
                        case FILEATTR:
                             Do_2_Param(expr_builtin_numeric, __ref(num_expr), __ref(num_expr))
          
                        case LEFT_S: case RIGHT_S:
                             Do_2_Param(expr_builtin_string, __ref(string_expr), __ref(num_expr))
          
                        case STRING_S:
                             Do_2_Param(expr_builtin_string, __ref(num_expr), __ref(string_or_num_expr))
          
                        case VARPTR: case VARSEG:
                             Do_1_Param(expr_builtin_numeric, __ref(var_target))
                        
                        case VARPTR_S:
                             Do_1_Param(expr_builtin_string, __ref(var_target))
                         
                        case INPUT_S:
                             Do_1or2_Param(expr_builtin_string, __ref(num_expr), __ref(autofilenum))
                        
                        case POINT:
                             Do_1or2_Param(expr_builtin_numeric, __ref(num_expr), __ref(num_expr))
                        
                        case LBOUND:
                             Do_1or2_Param(expr_lbound, __ref(var_target), __ref(num_expr))
                        
                        case UBOUND:
                             Do_1or2_Param(expr_ubound, __ref(var_target), __ref(num_expr))
                             
                        // non-general type functions
                        
                        case INSTR:
                        {
                            return LambdaParseBody(
                          '(' >> __ref(string_expr) [exprsave_a(ctx.param1)]
                              >> tk(',')
                              >> __ref(string_expr) [exprsave_a(ctx.param2)]
                              >> tk(')')
                          [ int_act_a<Do_2_ParamFunc<expr_builtin_string> >(INSTR) ]
                         |'(' >> __ref(num_expr) [exprsave_a(ctx.param1)]
                              >> ','
                              >> __ref(string_expr) [exprsave_a(ctx.param2)]
                              >> ','
                              >> __ref(string_expr) [exprsave_a(ctx.param3)]
                              >> tk(')')
                          [ int_act_a<Do_3_ParamFunc<expr_builtin_string> >(INSTR) ]
                                  );
                        }
                        case MID_S:
                        {
                            return LambdaParseBody(
                          '(' >> __ref(string_expr) [exprsave_a(ctx.param1)]
                              >> ','
                              >> __ref(num_expr) [exprsave_a(ctx.param2)]
                              >> (
                                  tk(')')
                          [ int_act_a<Do_2_ParamFunc<expr_builtin_string> >(MID_S) ]
                                | (',' >> __ref(num_expr) [exprsave_a(ctx.param3)] >> ')')
                          [ int_act_a<Do_3_ParamFunc<expr_builtin_string> >(MID_S) ]
                                 )
                                 );
                        }
                        case RND:
                        {
                            return LambdaParseBody(
                               ('(' >> __ref(num_expr) >> ')')
                          [ int_act_a<DoUnaryExpr<expr_builtin_numeric> >(RND) ]
                              | eps_p
                          [ int_act_a<DoZnaryExpr<expr_builtin_numeric> >(RND) ]
                                  );
                        }
                        case NUMBER:
                            { DoNumber(scan); return true; }
                        case STRINGCONST:
                            { DoString(scan); return true; }
                        case FNIDENTIFIER:
                        {
                            return LambdaParseBody(
                            '(' >> (__ref(expr) % ',') >> ')'
                           | eps_p
                                   );
                        }
                        
                        default: break;
                    }
                    return false;
                }
            )
        
        |   /**** RVAL */
            /* Var or const or function call.
             * Collect it into an expr_var first. Then decide if to convert
             * it to expr_userfun.
             */
            ambiguous_id [
                const lambda void(const iterator_t&,const iterator_t&)
                {
                    /* If it has indexes, it can be ARRAY/FUNCTION name.
                     * If it has no indexes, it can be CONST/SCALAR/FUNCTIONNAME.
                     * If it has members, it was an user type.
                     */
                    expr_var* var = dynamic_cast<expr_var*> (&*ctx.exp_result);
                    if(!var) return;
                    
                    bool can_be_scalar = true;
                    bool can_be_array  = true;
                    bool can_be_funct  = true;
                    bool can_be_const  = true;
                    bool can_be_utype  = true;
                    
                    if(var->hasmembers())
                    {
                        can_be_const  = can_be_funct = false;
                        can_be_scalar = can_be_array = false;
                        can_be_utype  = true;
                    }
                    else if(var->hasindexes())
                    {
                        can_be_const = false;
                        can_be_scalar = false;
                    }
                    else
                    {
                        can_be_array = false;
                    }
                    /* TODO: create the relevant type of expression */
                }
            ];

    ambiguous_id = LambdaParser(const lambda bool(scanner_t& scan)
    {
        iterator_t it = scan.pos();
        
        autoptr<expr_var> root  = 0;
        autoptr<expr_var> pivot = 0;
        
        do {
            if(!tk(IDENTIFIER).parse(scan)) goto Fail;
            std::string identifier = scan.GetInfo().str;
            
            autoptr<expr_var> v = new expr_var(identifier);
            
            if(tk('(').parse(scan))
            {
                /* indexes */
                
                do {
                    if(!__ref(num_expr).parse(scan)) goto Fail;
                    
                    v->addindex(ctx.exp_result);
                    
                } while(tk(',').parse(scan));
                
                if(!tq(')').parse(scan)) goto Fail;
            }
            
            if(pivot)
            {
                /* It's a member. Therefore this whole construct
                 * is an user type. User types cannot contain type suffixes.
                 */
                pivot->addmember(v);
                pivot = v;
            }
            else
            {
                root  = v;
                pivot = v;
            }

        } while(tk('.').parse(scan));

        SetExpr(&*root);
        return true;
    Fail:
        scan.revert(it);
        return false;
    });

program.setname("program");
sub_params_decl.setname("sub_params_decl");
separator.setname("separator");
type.setname("type");
anylabeltarget.setname("anylabeltarget");
printspec.setname("printspec");
print_cursor_ctrl.setname("print_cursor_ctrl");
plain_coordinate.setname("plain_coordinate");
step_coordinate.setname("step_coordinate");
comparison_operator.setname("comparison_operator");
longstatement.setname("longstatement");
shortstatement.setname("shortstatement");
shortif.setname("shortif");
casematch2.setname("casematch2");
casematch.setname("casematch");
simplestatement.setname("simplestatement");
expr_meat.setname("expr_meat");
var_target.setname("var_target");
autofilenum.setname("autofilenum");
ambiguous_id.setname("ambiguous_id");
expr.setname("expr");
    }

    bool parse(scanner_t& scanner) const
    {
        return program.parse(scanner);
    }
    
    #undef expr
};

/************************************/

int main(void)
{
    /*setbuf(stdin,NULL);*/
    
    yyStartFile(stdin, "<stdin>");
    
    Lex<QBtoken> lexer;
    scanner_t scan(lexer.begin(), lexer.end());
    QB_parser pa;
    
    pa.parse(scan);
    
    if(!scan.eof())
        yyerror("Incomplete parse\n", scan.pos().GetLoc());

    return 0;
}
