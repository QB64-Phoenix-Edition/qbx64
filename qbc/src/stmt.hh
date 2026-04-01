#ifndef bqtStmtHH
#define bqtStmtHH

#include <list>
#include <memory>
#include <functional>

#include "tokens.hh"
#include "expr.hh"
#include "lexer.hh"

typedef std::unique_ptr<class stmt> stmtp;

class stmt
{
    stmtp prev;
    LexLocation lexloc;
public:
    stmt(const LexLocation& ll);
    virtual ~stmt();

    void set_prev(stmtp&& p);

    const stmtp& get_prev() const { return prev; }

    virtual bool MayErr() const { return true; }

    virtual std::string Compile() const;

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const { func(prev.get()); }
    virtual void ForEachSubExpr(const expr_visitor& ) const {  }

    const LexLocation& GetLoc() const { return lexloc; }
};

class stmt_if: public stmt
{
public:
    exprp condition;
    stmtp thenp, elsep;
public:
    stmt_if(const LexLocation& ll, exprp&& c): stmt(ll), condition(std::move(c)) { }

    void AddBody(stmtp&& thp, std::list<std::pair<exprp, stmtp>>&& elseifp, stmtp&& elsp);

    virtual std::string Compile() const;
    virtual bool MayErr() const { return false; } // Structural statement: Errors are handled separately 

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
};
class stmt_select: public stmt
{
public:
    exprp ref;
    std::list<
        std::pair<exprp, stmtp>
             > cases;
public:
    stmt_select(const LexLocation& ll, exprp&& r): stmt(ll), ref(std::move(r)) { }

    virtual std::string Compile() const;
    virtual bool MayErr() const { return false; } // Structural statement: Errors are handled separately 

    bool IsEntirelyIntegerCase() const;
    bool IsEntirelyGotoCase() const;
    bool IsEntirelyGosubCase() const;
    bool IsEntirelyStringCase() const;

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
};
class stmt_doloop: public stmt
{
public:
    exprp precondition;
    exprp postcondition;
    stmtp bodyp;
    bool is_while;
    LexLocation postloc; // Location of the WEND/LOOP statement
public:
    stmt_doloop(const LexLocation& ll): stmt(ll), is_while(false) { }

    virtual std::string Compile() const;
    virtual bool MayErr() const { return false; } // Structural statement: Errors are handled separately 

    void SetPostLoc(const LexLocation& ll) { postloc = ll; }

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
    void DisableEXITDO() { is_while = true; }
};
class stmt_for: public stmt
{
public:
    exprp var;
    exprp begin, end, step;
    stmtp bodyp;
    bool begin0step1loop;
public:
    stmt_for(const LexLocation& ll, exprp&& v,
                                    exprp&& b,
                                    exprp&& e)
        : stmt(ll), var(std::move(v)), begin(std::move(b)), end(std::move(e)),
          begin0step1loop(false)
    {
    }

    void Optimize()
    {
        // Optimize a common use-case: When the loop runs from 0 to n,
        // there is a likelihood that n is an expression of type: limit-1
        // we probably want to do 0 < limit rather than 0 <= limit-1
        // as the for-condition.
        if(auto bv = dynamic_cast<expr_number*> (&*begin))
            if(auto sv = dynamic_cast<expr_number*> (&*step))
                if(bv->get_f() == 0 && sv->get_f() == 1)
                {
                    end.reset( new expr_binary(PLUS, std::move(end), exprp(new expr_number(1, TypeUbyte))) );
                    OptimizeExprp(end);
                    begin0step1loop = true;
                }
    }

    virtual std::string Compile() const;
    virtual bool MayErr() const { return false; } // Structural statement: Errors are handled separately 

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
};
class stmt_goto: public stmt
{
public:
    exprp label; // May only be expr_label

    stmt_goto(const LexLocation& ll, exprp&& l)
        : stmt(ll), label(std::move(l)) { }

    virtual bool MayErr() const
    {
        return false;
    }

public:
    virtual std::string Compile() const;

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
};
class stmt_let: public stmt
{
    exprp target;
    exprp value;
public:
    stmt_let(const LexLocation& ll, exprp&& t, exprp&& v): stmt(ll), target(std::move(t)), value(std::move(v)) { }
public:
    virtual std::string Compile() const;
    virtual bool MayErr() const { return true || target->MayErr() || value->MayErr(); }

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;

    exprp& get_target() { return target; }
    exprp& get_value()  { return value; }
};

class stmt_redim: public stmt
{
    exprp target;
    std::vector<std::pair<exprp, exprp>> dimensions;
public:
    stmt_redim(const LexLocation& ll, exprp&& t, std::vector<std::pair<exprp,exprp>>&& d)
        : stmt(ll), target(std::move(t)), dimensions(std::move(d))
    {
    }
public:
    virtual std::string Compile() const;

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
};

class stmt_erase: public stmt
{
    exprp target;
public:
    stmt_erase(const LexLocation& ll, exprp&& t) : stmt(ll), target(std::move(t))
    {
    }
public:
    virtual std::string Compile() const;

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
};

class stmt_subcall: public stmt
{
    std::string name;
    std::vector<std::pair<bool/*potential lvalue*/, exprp>> params;
public:
    stmt_subcall(const LexLocation& ll, const std::string& n) : stmt(ll), name(n) { }
    stmt_subcall(const LexLocation& ll, const std::string& n,
                 std::vector<std::pair<bool,exprp>>&& p) : stmt(ll), name(n), params(std::move(p)) { }
public:
    const std::string& getname() const { return name; }

    virtual bool MayErr() const
    {
        for(size_t a=0, b=params.size(); a<b; ++a)
            if(params[a].second->MayErr()) return true;
        return false;
    }

    virtual std::string Compile() const;

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
};

class stmt_label: public stmt
{
    std::string label;
public:
    stmt_label(const LexLocation& ll) : stmt(ll), label(0) { }
    stmt_label(const LexLocation& ll, const std::string& l) : stmt(ll), label(l) { }

public:
    virtual std::string Compile() const;
    virtual bool MayErr() const { return false; }

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
};

class stmt_lib_stmt: public stmt, public expr_builtin_function
{
public:
    template<typename... T>
    stmt_lib_stmt(const LexLocation& ll, T&&... params)
        : stmt(ll), expr_builtin_function(ll, std::forward<T>(params)... )
    {
    }

    virtual TypeP GetType() const { return nullptr; }

    virtual bool MayErr() const { return expr_builtin_function::MayErr(); }

public:
    virtual std::string Compile(ExprCompileDefs d) const { return expr_builtin_function::Compile(d); }
    virtual std::string Compile() const;

    virtual void ForEachSubStmt(const std::function<void(const stmt*)>& func) const;
    virtual void ForEachSubExpr(const expr_visitor& func) const;
};



#endif
