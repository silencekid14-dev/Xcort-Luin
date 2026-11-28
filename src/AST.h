#ifndef LUIN_AST_H
#define LUIN_AST_H

#include <memory>
#include <string>
#include <vector>

namespace luin {

// ---------- Expressions ----------
class Expr {
public:
    virtual ~Expr() = default;
    mutable int kindId = -1;      // interpreter dispatch cache (filled on first evaluation)
};

class StringLiteral : public Expr {
public:
    std::string value;
    explicit StringLiteral(std::string value) : value(std::move(value)) {}
};

// An f-string is split at parse time into a sequence of segments:
// either literal text, or a fully parsed expression to evaluate and
// stringify at runtime (e.g. {factorial(5)}, {a + b}, {hero.isAlive()}).
class FStringLiteral : public Expr {
public:
    struct Segment {
        std::string literal;         // used when expr == nullptr
        std::unique_ptr<Expr> expr;  // used when non-null (literal is ignored)
    };
    std::vector<Segment> segments;
    FStringLiteral() = default;
    explicit FStringLiteral(std::vector<Segment> segs) : segments(std::move(segs)) {}
};

class NumberLiteral : public Expr {
public:
    int value;
    explicit NumberLiteral(int value) : value(value) {}
};

class FloatLiteral : public Expr {
public:
    double value;
    explicit FloatLiteral(double value) : value(value) {}
};

class BoolLiteral : public Expr {
public:
    bool value;
    explicit BoolLiteral(bool value) : value(value) {}
};

// v2.6 null
class NullLiteral : public Expr {};

// v2.6 ternary: cond ? then : else
class TernaryExpr : public Expr {
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Expr> thenExpr;
    std::unique_ptr<Expr> elseExpr;
    TernaryExpr(std::unique_ptr<Expr> c, std::unique_ptr<Expr> t, std::unique_ptr<Expr> e)
        : condition(std::move(c)), thenExpr(std::move(t)), elseExpr(std::move(e)) {}
};

// v2.6 unary ops beyond minus: ~ ! ++ --
enum class UnaryOp { MINUS, TILDE, BANG, PRE_INC, PRE_DEC, POST_INC, POST_DEC };

class UnaryOpExpr : public Expr {
public:
    UnaryOp op;
    std::unique_ptr<Expr> operand;
    UnaryOpExpr(UnaryOp op, std::unique_ptr<Expr> operand)
        : op(op), operand(std::move(operand)) {}
};

// v2.6 dictionary literal {"k": v, ...}
class DictLiteral : public Expr {
public:
    // pairs of (key expr, value expr)
    std::vector<std::pair<std::unique_ptr<Expr>, std::unique_ptr<Expr>>> pairs;
    DictLiteral() = default;
    explicit DictLiteral(std::vector<std::pair<std::unique_ptr<Expr>, std::unique_ptr<Expr>>> p)
        : pairs(std::move(p)) {}
};

class VariableExpr : public Expr {
public:
    std::string name;
    explicit VariableExpr(std::string name) : name(std::move(name)) {}
};

class SelfExpr : public Expr {};

class MemberAccessExpr : public Expr {
public:
    std::unique_ptr<Expr> object;
    std::string member;
    MemberAccessExpr(std::unique_ptr<Expr> object, std::string member)
        : object(std::move(object)), member(std::move(member)) {}
};

class CallExpr : public Expr {
public:
    std::unique_ptr<Expr> callee;
    std::vector<std::unique_ptr<Expr>> arguments;
    CallExpr(std::unique_ptr<Expr> callee, std::vector<std::unique_ptr<Expr>> arguments)
        : callee(std::move(callee)), arguments(std::move(arguments)) {}
};

class ArrayLiteral : public Expr {
public:
    std::vector<std::unique_ptr<Expr>> elements;
    ArrayLiteral() = default;
    explicit ArrayLiteral(std::vector<std::unique_ptr<Expr>> elements)
        : elements(std::move(elements)) {}
};

// Array/string indexing: object[index], e.g. self.employees[i], name[0]
class IndexExpr : public Expr {
public:
    std::unique_ptr<Expr> object;
    std::unique_ptr<Expr> index;
    IndexExpr(std::unique_ptr<Expr> object, std::unique_ptr<Expr> index)
        : object(std::move(object)), index(std::move(index)) {}
};

enum class BinaryOp {
    PLUS, MINUS, STAR, SLASH, PERCENT,
    EQUAL_EQUAL, BANG_EQUAL, GREATER, GREATER_EQUAL, LESS, LESS_EQUAL,
    // v2.6
    AND, OR,
    BIT_AND, BIT_OR, BIT_XOR, SHL, SHR,
    SPACESHIP,
    INT_DIV          // //  integer (floor) division
};

class BinaryOpExpr : public Expr {
public:
    BinaryOp op;
    std::unique_ptr<Expr> left, right;
    BinaryOpExpr(BinaryOp op, std::unique_ptr<Expr> left, std::unique_ptr<Expr> right)
        : op(op), left(std::move(left)), right(std::move(right)) {}
};

// Unary minus, e.g. -5, -age, -(a + b)
class UnaryMinusExpr : public Expr {
public:
    std::unique_ptr<Expr> operand;
    explicit UnaryMinusExpr(std::unique_ptr<Expr> operand) : operand(std::move(operand)) {}
};

// ---------- Statements ----------
class Stmt {
public:
    virtual ~Stmt() = default;
    mutable int kindId = -1;      // interpreter dispatch cache (filled on first execution)
};

class ExprStmt : public Stmt {
public:
    std::unique_ptr<Expr> expression;
    explicit ExprStmt(std::unique_ptr<Expr> expr) : expression(std::move(expr)) {}
};

class MemberAssignmentStmt : public Stmt {
public:
    std::unique_ptr<Expr> object;
    std::string member;
    std::unique_ptr<Expr> value;
    MemberAssignmentStmt(std::unique_ptr<Expr> obj, std::string mem, std::unique_ptr<Expr> val)
        : object(std::move(obj)), member(std::move(mem)), value(std::move(val)) {}
};

// Index assignment: object[index] = value, e.g. self.employees[i] = emp
class IndexAssignmentStmt : public Stmt {
public:
    std::unique_ptr<Expr> object;
    std::unique_ptr<Expr> index;
    std::unique_ptr<Expr> value;
    IndexAssignmentStmt(std::unique_ptr<Expr> obj, std::unique_ptr<Expr> idx, std::unique_ptr<Expr> val)
        : object(std::move(obj)), index(std::move(idx)), value(std::move(val)) {}
};

// Compound assignment on a member or an array slot: obj.field += v, arr[i] *= v
// (object / index are evaluated exactly once)
class CompoundMemberAssignmentStmt : public Stmt {
public:
    std::unique_ptr<Expr> object;
    std::string member;
    BinaryOp op;
    std::unique_ptr<Expr> value;
    CompoundMemberAssignmentStmt(std::unique_ptr<Expr> obj, std::string mem, BinaryOp o,
                                 std::unique_ptr<Expr> val)
        : object(std::move(obj)), member(std::move(mem)), op(o), value(std::move(val)) {}
};

class CompoundIndexAssignmentStmt : public Stmt {
public:
    std::unique_ptr<Expr> object;
    std::unique_ptr<Expr> index;
    BinaryOp op;
    std::unique_ptr<Expr> value;
    CompoundIndexAssignmentStmt(std::unique_ptr<Expr> obj, std::unique_ptr<Expr> idx, BinaryOp o,
                                std::unique_ptr<Expr> val)
        : object(std::move(obj)), index(std::move(idx)), op(o), value(std::move(val)) {}
};

class ShowStmt : public Stmt {
public:
    std::unique_ptr<Expr> expression;
    explicit ShowStmt(std::unique_ptr<Expr> e) : expression(std::move(e)) {}
};

class AssignmentStmt : public Stmt {
public:
    std::string name;
    std::unique_ptr<Expr> value;
    bool isConst = false;  // v2.6 const binding
    AssignmentStmt(std::string n, std::unique_ptr<Expr> v, bool isConst = false)
        : name(std::move(n)), value(std::move(v)), isConst(isConst) {}
};

class AskStmt : public Stmt {
public:
    std::unique_ptr<Expr> prompt;
    std::vector<std::string> variables;
    AskStmt(std::unique_ptr<Expr> p, std::vector<std::string> v)
        : prompt(std::move(p)), variables(std::move(v)) {}
};

class IfStmt : public Stmt {
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> thenBranch;
    std::unique_ptr<Stmt> elseBranch;   // another IfStmt or a final statement

    IfStmt(std::unique_ptr<Expr> cond, std::unique_ptr<Stmt> thenB,
           std::unique_ptr<Stmt> elseB = nullptr)
        : condition(std::move(cond)), thenBranch(std::move(thenB)),
          elseBranch(std::move(elseB)) {}
};

// switch expr { case v1, v2: stmt  case v3: stmt  default: stmt }
// No fall-through: each case body runs exclusively. Simple & clean.
struct SwitchCase {
    std::vector<std::unique_ptr<Expr>> values;  // one or more match values
    std::unique_ptr<Expr> guard;                // optional: case n if n > 10
    std::unique_ptr<Stmt> body;
    bool isPatternBind = false;                 // case n: binds n when value is identifier-only
};

class SwitchStmt : public Stmt {
public:
    std::unique_ptr<Expr> expression;
    std::vector<SwitchCase> cases;
    std::unique_ptr<Stmt> defaultBody;  // optional

    SwitchStmt(std::unique_ptr<Expr> expr,
               std::vector<SwitchCase> cases,
               std::unique_ptr<Stmt> def = nullptr)
        : expression(std::move(expr)), cases(std::move(cases)),
          defaultBody(std::move(def)) {}
};

class BlockStmt : public Stmt {
public:
    std::vector<std::unique_ptr<Stmt>> statements;
    BlockStmt() = default;
    explicit BlockStmt(std::vector<std::unique_ptr<Stmt>> stmts)
        : statements(std::move(stmts)) {}
};

class WhileStmt : public Stmt {
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<BlockStmt> body;
    WhileStmt(std::unique_ptr<Expr> cond, std::unique_ptr<BlockStmt> b)
        : condition(std::move(cond)), body(std::move(b)) {}
};

class ForStmt : public Stmt {
public:
    std::string iterator;
    std::unique_ptr<Expr> iterable;
    std::unique_ptr<BlockStmt> body;
    ForStmt(std::string iter, std::unique_ptr<Expr> iterable,
            std::unique_ptr<BlockStmt> b)
        : iterator(std::move(iter)), iterable(std::move(iterable)),
          body(std::move(b)) {}
};

class LoopStmt : public Stmt {
public:
    std::unique_ptr<BlockStmt> body;
    explicit LoopStmt(std::unique_ptr<BlockStmt> b) : body(std::move(b)) {}
};

class SloopStmt : public Stmt {};

// import math — loads a native module (currently just "math") into scope
// under its own name, so its members can be used as math.sqrt(x), math.pi, etc.
class ImportStmt : public Stmt {
public:
    std::string moduleName;
    explicit ImportStmt(std::string name) : moduleName(std::move(name)) {}
};

// try { ... } — runs body and, if a runtime error occurs anywhere inside it,
// catches it instead of letting the program crash. The error message becomes
// available afterwards through the builtin call get(e). Control-flow
// exceptions (rtn / sloop) are NOT treated as errors and pass through.
class TryStmt : public Stmt {
public:
    std::unique_ptr<BlockStmt> body;
    // optional:  try { ... } catch e { ... }
    std::string catchVar;                    // name the error message is bound to ("e" if omitted)
    std::unique_ptr<BlockStmt> catchBody;    // nullptr when there is no catch block
    explicit TryStmt(std::unique_ptr<BlockStmt> b) : body(std::move(b)) {}
};

class RtnStmt : public Stmt {
public:
    std::unique_ptr<Expr> value;   // nullptr if void
    explicit RtnStmt(std::unique_ptr<Expr> v = nullptr) : value(std::move(v)) {}
};

class FnStmt : public Stmt {
public:
    std::string name;
    std::vector<std::string> params;
    std::vector<std::unique_ptr<Expr>> defaultValues;  // parallel to params, nullptr = required
    std::unique_ptr<BlockStmt> body;
    bool isOverride = false;
    bool isFinal = false;
    bool isStatic = false;
    bool isInline = false;
    bool isConstexpr = false;
    std::vector<std::string> paramTypes;  // parallel to params, empty = any

    FnStmt(std::string name, std::vector<std::string> params,
           std::unique_ptr<BlockStmt> body,
           std::vector<std::unique_ptr<Expr>> defaults = {},
           bool ov = false, bool fin = false, bool st = false)
        : name(std::move(name)), params(std::move(params)),
          defaultValues(std::move(defaults)), body(std::move(body)),
          isOverride(ov), isFinal(fin), isStatic(st) {}
};

class ClassStmt : public Stmt {
public:
    std::string name;
    std::string parentName;  // empty = no inheritance
    std::vector<std::unique_ptr<FnStmt>> methods;
    std::vector<std::pair<std::string, std::unique_ptr<Expr>>> staticFields;
    std::vector<std::string> friends;
    ClassStmt(std::string name, std::vector<std::unique_ptr<FnStmt>> methods,
              std::string parent = "",
              std::vector<std::pair<std::string, std::unique_ptr<Expr>>> statics = {},
              std::vector<std::string> friends = {})
        : name(std::move(name)), parentName(std::move(parent)),
          methods(std::move(methods)), staticFields(std::move(statics)),
          friends(std::move(friends)) {}
};


// v2.6+ enum Color { Red = 1, Green = 2 }
class EnumStmt : public Stmt {
public:
    std::string name;
    std::vector<std::pair<std::string, int>> members;  // name -> value
    EnumStmt(std::string n, std::vector<std::pair<std::string, int>> m)
        : name(std::move(n)), members(std::move(m)) {}
};

// v2.6+ struct Point { x y }
class StructStmt : public Stmt {
public:
    std::string name;
    std::vector<std::string> fields;
    StructStmt(std::string n, std::vector<std::string> f)
        : name(std::move(n)), fields(std::move(f)) {}
};

// v2.6+ ns mathx { ... }
class NamespaceStmt : public Stmt {
public:
    std::string name;
    std::vector<std::unique_ptr<Stmt>> body;
    NamespaceStmt(std::string n, std::vector<std::unique_ptr<Stmt>> b)
        : name(std::move(n)), body(std::move(b)) {}
};

// v2.6+ using Alias = Target
class UsingStmt : public Stmt {
public:
    std::string alias;
    std::string target;
    UsingStmt(std::string a, std::string t)
        : alias(std::move(a)), target(std::move(t)) {}
};

// v2.6+ yield expr
class YieldStmt : public Stmt {
public:
    std::unique_ptr<Expr> value;  // optional
    explicit YieldStmt(std::unique_ptr<Expr> v = nullptr) : value(std::move(v)) {}
};

// v2.6+ match is an alias of switch with optional guards already supported via case
// (we reuse SwitchStmt; KEYWORD_MATCH just routes to the same parser)


// with expr as name { body }  — RAII-style
class WithStmt : public Stmt {
public:
    std::unique_ptr<Expr> resource;
    std::string name;  // bound name
    std::unique_ptr<BlockStmt> body;
    WithStmt(std::unique_ptr<Expr> r, std::string n, std::unique_ptr<BlockStmt> b)
        : resource(std::move(r)), name(std::move(n)), body(std::move(b)) {}
};

// defer stmt  — run at end of current block/scope
class DeferStmt : public Stmt {
public:
    std::unique_ptr<Stmt> body;
    explicit DeferStmt(std::unique_ptr<Stmt> b) : body(std::move(b)) {}
};

// (a, b) = expr  — structured bindings / unpack
class UnpackStmt : public Stmt {
public:
    std::vector<std::string> names;
    std::unique_ptr<Expr> value;
    UnpackStmt(std::vector<std::string> n, std::unique_ptr<Expr> v)
        : names(std::move(n)), value(std::move(v)) {}
};

// arr[start:end] slice
class SliceExpr : public Expr {
public:
    std::unique_ptr<Expr> object;
    std::unique_ptr<Expr> start;  // optional
    std::unique_ptr<Expr> end;    // optional
    SliceExpr(std::unique_ptr<Expr> o, std::unique_ptr<Expr> s, std::unique_ptr<Expr> e)
        : object(std::move(o)), start(std::move(s)), end(std::move(e)) {}
};

// anonymous lambda: fn(a, b) { ... } used as expression
class LambdaExpr : public Expr {
public:
    std::vector<std::string> params;
    std::vector<std::unique_ptr<Expr>> defaultValues;
    std::unique_ptr<BlockStmt> body;
    // Built once on first evaluation and reused, so the same lambda expression can be
    // evaluated any number of times (it used to give an empty body the 2nd time).
    mutable FnStmt* cachedFn = nullptr;
    LambdaExpr(std::vector<std::string> p, std::unique_ptr<BlockStmt> b,
               std::vector<std::unique_ptr<Expr>> d = {})
        : params(std::move(p)), defaultValues(std::move(d)), body(std::move(b)) {}
};


// some(x) / none  — optional
class SomeExpr : public Expr {
public:
    std::unique_ptr<Expr> value;
    explicit SomeExpr(std::unique_ptr<Expr> v) : value(std::move(v)) {}
};
class NoneExpr : public Expr {};

// either(a, b) — simple variant holding one of two values + tag
class EitherExpr : public Expr {
public:
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;  // may be null if only one provided at runtime via tag
    int tag;  // 0 = left, 1 = right — set at eval from which was "active"
    EitherExpr(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
        : left(std::move(l)), right(std::move(r)), tag(0) {}
};

// move(x)
class MoveExpr : public Expr {
public:
    std::unique_ptr<Expr> operand;
    explicit MoveExpr(std::unique_ptr<Expr> o) : operand(std::move(o)) {}
};

// @attr fn ...  or  @attr before statement
class AttributeStmt : public Stmt {
public:
    std::string attr;
    std::unique_ptr<Stmt> inner;
    AttributeStmt(std::string a, std::unique_ptr<Stmt> i)
        : attr(std::move(a)), inner(std::move(i)) {}
};


// Temporal Cascades (v2.6+)
// cascade { ... retro (Err1, Err2) { fallback } ... }
// Tracks variable mutations; on matching error restores snapshot and runs retro body.
struct RetroClause {
    std::vector<std::string> errorNames;  // empty = catch any error
    std::unique_ptr<BlockStmt> body;
};

class CascadeStmt : public Stmt {
public:
    std::string name;
    std::vector<std::unique_ptr<Stmt>> body;
    std::unique_ptr<RetroClause> retro;
    bool isUnsafe = false;  // true = shared refs, no deep copy (fast path)
    CascadeStmt(std::string n, std::vector<std::unique_ptr<Stmt>> b,
                std::unique_ptr<RetroClause> r, bool unsafe = false)
        : name(std::move(n)), body(std::move(b)), retro(std::move(r)), isUnsafe(unsafe) {}
};

// commit — accept current mutations inside an active cascade
class CommitStmt : public Stmt {};

// ---------- Program root ----------
class Program : public Stmt {
public:
    std::vector<std::unique_ptr<Stmt>> statements;
    Program() = default;
    explicit Program(std::vector<std::unique_ptr<Stmt>> stmts)
        : statements(std::move(stmts)) {}
};

} // namespace luin

#endif // LUIN_AST_H