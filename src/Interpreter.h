#ifndef LUIN_INTERPRETER_H
#define LUIN_INTERPRETER_H

#include "AST.h"
#include <unordered_map>
#include <variant>
#include <memory>
#include <vector>
#include <string>
#include <iostream>
#include <exception>
#include <functional>
#include <set>

namespace luin {

// Forward declarations
struct ValueArray;
struct ClassInstance;
struct Class;
struct Function;
struct Module;
struct NativeFunction;
struct ValueDict;
struct NullType {
    bool operator==(const NullType&) const { return true; }
    bool operator!=(const NullType&) const { return false; }
};

// Runtime value
using Value = std::variant<
    std::string,
    int,
    double,
    bool,
    std::shared_ptr<ValueArray>,
    std::shared_ptr<ClassInstance>,
    std::shared_ptr<Class>,
    std::shared_ptr<Function>,
    std::shared_ptr<Module>,
    std::shared_ptr<NativeFunction>,
    NullType,
    std::shared_ptr<ValueDict>
>;

struct ValueDict {
    std::unordered_map<std::string, Value> entries;
    std::vector<std::string> order;          // keys in insertion order (iteration / printing)
    void set(const std::string& k, Value v) {
        auto it = entries.find(k);
        if (it == entries.end()) { order.push_back(k); entries.emplace(k, std::move(v)); }
        else it->second = std::move(v);
    }
    bool erase(const std::string& k) {
        if (entries.erase(k) == 0) return false;
        for (size_t i = 0; i < order.size(); ++i)
            if (order[i] == k) { order.erase(order.begin() + static_cast<std::ptrdiff_t>(i)); break; }
        return true;
    }
};

struct ValueArray {
    std::vector<Value> elements;
    ValueArray() = default;
    explicit ValueArray(std::vector<Value> elems) : elements(std::move(elems)) {}
};

struct ClassInstance {
    std::shared_ptr<Class> klass;
    std::unordered_map<std::string, Value> fields;
};

struct Class {
    std::string name;
    std::string parent;   // parent class name ("" if none), used to find inherited static fields
    std::unordered_map<std::string, FnStmt*> methods;  // raw pointers to AST
};

struct Module;

struct Function {
    FnStmt* def;                            
    std::shared_ptr<ClassInstance> closure; 
    std::weak_ptr<Module> module;           // namespace this function was declared in (bare names resolve there)
    // Lambdas capture the enclosing function's variables BY VALUE when they are created, so a
    // lambda returned from a function (or stored and called later) still sees them.
    std::shared_ptr<std::unordered_map<std::string, Value>> captured;

    // Add "= nullptr" to the first parameter here:
    Function(FnStmt* d = nullptr, std::shared_ptr<ClassInstance> clos = nullptr)
        : def(d), closure(clos) {}
};

// A callable implemented in C++ rather than in Luin (e.g. math.sqrt).
// Modules like "math" expose their functions as these.
struct NativeFunction {
    std::string name;
    std::function<Value(std::vector<Value>&)> fn;
};

// A native namespace loaded via `import <name>`, e.g. `import math` then
// `math.sqrt(x)` / `math.pi`. Members are either NativeFunction callables
// or plain constant Values (like math.pi).
struct Module {
    std::string name;
    std::unordered_map<std::string, Value> members;
};

class SloopException : public std::exception {
public:
    const char* what() const noexcept override { return "Sloop break"; }
};

class ReturnException : public std::exception {
public:
    Value value;
    explicit ReturnException(Value val) : value(std::move(val)) {}
};

class YieldException : public std::exception {
public:
    Value value;
    explicit YieldException(Value val) : value(std::move(val)) {}
};

// Temporal cascade mutation frame
// Full-object snapshots (bounded: one per unique instance/array touched)
struct CascadeInstanceSnap {
    std::shared_ptr<ClassInstance> instance;   // kept alive so a rollback can never touch freed memory
    std::unordered_map<std::string, Value> fields;  // full field map copy
};

struct CascadeArraySnap {
    std::shared_ptr<ValueArray> array;
    std::vector<Value> elements;  // full element vector copy
};

struct CascadeDictSnap {
    std::shared_ptr<ValueDict> dict;                 // kept alive so restore is always safe
    std::unordered_map<std::string, Value> entries;  // full copy
    std::vector<std::string> order;
};

struct CascadeFrame {
    std::unordered_map<std::string, Value> originals;  // plain variables (first write)
    std::vector<CascadeInstanceSnap> instances;        // one snap per instance
    std::vector<CascadeArraySnap> arrays;              // one snap per array
    std::vector<CascadeDictSnap> dicts;                // one snap per dict
    const RetroClause* retroPtr = nullptr;
    bool isUnsafe = false;   // skip deep-copy on assign
    static constexpr size_t kMaxTrackedObjects = 100000;  // guard against runaway loops
};

class Interpreter {
public:
    Interpreter() = default;
    void interpret(const Program& program);

private:
    // First stack index a variable lookup may see besides the global frame (index 0).
    // A function call raises it to its own frame, so a callee can no longer read or
    // overwrite its caller's locals (previously: dynamic scoping).
    size_t m_frameBase = 0;

    // Module (namespace) of the function being executed; its members are visible by bare name.
    Module* m_curModule = nullptr;
    struct ModuleScope {
        Interpreter& in; Module* saved;
        ModuleScope(Interpreter& i, Module* m) : in(i), saved(i.m_curModule) { in.m_curModule = m; }
        ~ModuleScope() { in.m_curModule = saved; }
    };

    // Generators: `for x in gen()` runs gen() in "collect" mode, where every `yield` appends to
    // a list (so the loop sees ALL yielded values). A plain call `gen()` still stops at the
    // first yield, as documented. m_forCollect is the hand-off from the for statement to the
    // call it evaluates; m_curCollect is the collector of the function currently running.
    std::vector<Value>* m_forCollect = nullptr;
    std::vector<Value>* m_curCollect = nullptr;
    struct CollectScope {
        Interpreter& in; std::vector<Value>* saved;
        CollectScope(Interpreter& i, std::vector<Value>* c) : in(i), saved(i.m_curCollect) { in.m_curCollect = c; }
        ~CollectScope() { in.m_curCollect = saved; }
    };

    // RAII: pushes one environment frame and ALWAYS pops it, even when a runtime error
    // unwinds through the call (the old code leaked the frame on errors).
    // isolate=true  -> this frame starts a new function scope (hides caller locals).
    // isolate=false -> plain extra frame inside the same function scope.
    struct FrameScope {
        Interpreter& in;
        size_t savedBase;
        explicit FrameScope(Interpreter& i, bool isolate = true)
            : in(i), savedBase(i.m_frameBase) {
            in.m_envStack.push_back({});
            if (isolate) in.m_frameBase = in.m_envStack.size() - 1;
        }
        ~FrameScope() {
            in.m_envStack.pop_back();
            in.m_frameBase = savedBase;
        }
        FrameScope(const FrameScope&) = delete;
        FrameScope& operator=(const FrameScope&) = delete;
    };

    void execute(const Stmt& stmt);
    void executeBlock(const BlockStmt& block);
    void executeShowStmt(const ShowStmt& stmt);
    void executeAssignmentStmt(const AssignmentStmt& stmt);
    void executeAskStmt(const AskStmt& stmt);
    void executeIfStmt(const IfStmt& stmt);
    void executeSwitchStmt(const SwitchStmt& stmt);
    void executeWhileStmt(const WhileStmt& stmt);
    void executeForStmt(const ForStmt& stmt);
    void executeLoopStmt(const LoopStmt& stmt);
    void executeRtnStmt(const RtnStmt& stmt);
    void executeFnStmt(const FnStmt& stmt);
    void executeClassStmt(const ClassStmt& stmt);
    void executeTryStmt(const TryStmt& stmt);
    void executeImportStmt(const ImportStmt& stmt);
    void executeEnumStmt(const EnumStmt& stmt);
    void executeStructStmt(const StructStmt& stmt);
    void executeNamespaceStmt(const NamespaceStmt& stmt);
    void executeUsingStmt(const UsingStmt& stmt);
    void executeYieldStmt(const YieldStmt& stmt);
    void executeWithStmt(const WithStmt& stmt);
    void executeDeferStmt(const DeferStmt& stmt);
    void executeUnpackStmt(const UnpackStmt& stmt);
    void executeCascadeStmt(const CascadeStmt& stmt);
    void executeCommitStmt(const CommitStmt& stmt);
    void trackCascadeWrite(const std::string& name, const Value& oldVal);
    void trackCascadeInstance(const std::shared_ptr<ClassInstance>& inst);
    void trackCascadeArray(const std::shared_ptr<ValueArray>& arr);
    void popCascadeFrame();   // pops the top frame and merges its snapshots into the parent frame
    void trackCascadeDict(const std::shared_ptr<ValueDict>& d);
    Value* findStaticSlot(const std::shared_ptr<Class>& cls, const std::string& member, std::string* keyOut = nullptr);
    std::string dictKey(const Value& idx);
    Value evaluateIncDec(const UnaryOpExpr& expr);
    void restoreCascadeFrame(CascadeFrame& frame);
    Value deepCopyValue(const Value& v);
    std::shared_ptr<ClassInstance> deepCopyInstance(const std::shared_ptr<ClassInstance>& src);
    std::shared_ptr<ValueArray> deepCopyArray(const std::shared_ptr<ValueArray>& src);

    void tryCloseResource(Value& res);
    Value evaluateSliceExpr(const SliceExpr& expr);
    Value evaluateLambdaExpr(const LambdaExpr& expr);
    Value evaluateSomeExpr(const SomeExpr& expr);
    Value evaluateEitherExpr(const EitherExpr& expr);
    Value evaluateMoveExpr(const MoveExpr& expr);
    Value evaluateFoldBuiltin(const CallExpr& expr);
    Value evaluateIsSomeBuiltin(const CallExpr& expr);
    Value evaluateUnwrapBuiltin(const CallExpr& expr);
    void executeIndexAssignmentStmt(const IndexAssignmentStmt& stmt);
    void executeOther(const Stmt& stmt);   // the less common statement kinds
    void executeCompoundMemberAssignmentStmt(const CompoundMemberAssignmentStmt& stmt);
    void executeCompoundIndexAssignmentStmt(const CompoundIndexAssignmentStmt& stmt);
    Value applyBinaryOp(BinaryOp op, const Value& leftVal, const Value& rightVal);

    // v2.2: `import "some_program.sx"` (or `import some_program.sx`) loads
    // and runs another .sx file's top-level fn/cls definitions into the
    // current global scope, so its functions/classes become callable from
    // the importing script. Guards against importing the same resolved
    // file twice (e.g. diamond imports).
    void executeSxFileImport(const std::string& path);

    Value evaluate(const Expr& expr);
    Value evaluateStringLiteral(const StringLiteral& expr);
    Value evaluateFStringLiteral(const FStringLiteral& expr);
    Value evaluateNumberLiteral(const NumberLiteral& expr);
    Value evaluateFloatLiteral(const FloatLiteral& expr);
    Value evaluateBoolLiteral(const BoolLiteral& expr);
    Value evaluateVariableExpr(const VariableExpr& expr);
    Value evaluateSelfExpr(const SelfExpr& expr);
    Value evaluateMemberAccessExpr(const MemberAccessExpr& expr);
    Value evaluateCallExpr(const CallExpr& expr);
    Value evaluateArrayLiteral(const ArrayLiteral& expr);
    Value evaluateDictLiteral(const DictLiteral& expr);
    Value evaluateIndexExpr(const IndexExpr& expr);
    Value evaluateBinaryOp(const BinaryOpExpr& expr);
    Value evaluateUnaryOpExpr(const UnaryOpExpr& expr);
    Value evaluateTernaryExpr(const TernaryExpr& expr);

    // Builtin get():
    //   get(e)                        -> returns the message of the last error
    //                                    caught by a try { ... } block (string,
    //                                    or "" if none)
    //   get(value, "file.ext")        -> WRITE: writes value's text form to
    //                                    that file, creating it if needed
    //   get(filename, varName)        -> READ: reads that file's contents into
    //                                    the (possibly new) variable varName.
    //                                    filename may be a literal string/f-string
    //                                    or a variable holding a filename.
    //                                    Distinguished from WRITE by varName being
    //                                    a bare identifier that isn't currently
    //                                    holding a string (i.e. not a valid WRITE
    //                                    filename target).
    Value evaluateGetBuiltin(const CallExpr& expr);

    // Builtin del(): deletes a file or folder (recursively).
    //   del("name.ext")             -> deletes name.ext from the program's folder
    //   del("name.ext", "C:\\path") -> deletes <path>/name.ext
    //   del("folder_name")          -> deletes a folder (no extension in the name)
    Value evaluateDelBuiltin(const CallExpr& expr);

    // Builtin crt(): creates a file or folder.
    //   crt("name.ext")             -> creates an empty name.ext in the program's folder
    //   crt("name.ext", "C:\\path") -> creates it at <path>/name.ext
    //   crt("folder_name")          -> creates a folder (name has no extension)
    Value evaluateCrtBuiltin(const CallExpr& expr);

    // Builtin len(): returns the element count of an array, or the character
    // count of a string. len(arr) / len(str)
    Value evaluateLenBuiltin(const CallExpr& expr);

    std::string valueToString(const Value& value) const;
    bool isTruthy(const Value& value) const;
    bool valuesEqual(const Value& a, const Value& b) const;
    static double toNumeric(const Value& value);

    // Looks up a variable across the whole scope stack (innermost first).
    // Returns nullptr if it isn't defined anywhere.
    Value* findVariable(const std::string& name);

    // Environment: stack of scopes (global + function locals)
    std::vector<std::unordered_map<std::string, Value>> m_envStack;
    // Global class storage (to find Class objects by name)
    std::unordered_map<std::string, std::shared_ptr<Class>> m_classes;
    std::set<std::string> m_constNames;   // v2.6 const bindings
    std::unordered_map<std::string, std::vector<std::string>> m_structFields;  // struct name -> fields
    std::vector<Stmt*> m_deferStack;
    std::vector<std::unique_ptr<FnStmt>> m_heapFns;  // lambda storage

    std::vector<CascadeFrame> m_cascadeStack;


    // Message of the most recent error caught by a try { ... } block,
    // readable afterwards via get(e). m_hasError distinguishes "no error
    // caught yet" from "an error with an empty message".
    std::string m_lastError;
    bool m_hasError = false;

    // v2.2: resolved absolute paths of .sx files already imported via
    // `import "file.sx"`, so re-importing (directly or via a cycle) is a
    // harmless no-op instead of re-running the file's top-level code.
    std::set<std::string> m_importedSxFiles;

    // v2.2: keeps the AST of every imported .sx file alive for the whole
    // interpreter run, since Function/Class values hold raw FnStmt*
    // pointers into it.
    std::vector<std::unique_ptr<Program>> m_importedPrograms;
};

} // namespace luin

#endif // LUIN_INTERPRETER_H
