#include "Interpreter.h"
#include <climits>
#include <cmath>
#include "math.h"
#include "time.h"
#include "string_module.h"
#include "random_module.h"
#include "arrays_module.h"
#include "os_module.h"
#include "app_module.h"
#include "gui.h"
#include "pkg_module.h"
#include "Lexer.h"
#include "Parser.h"
#include <stdexcept>
#include <sstream>
#include <cctype>
#include <fstream>
#include <filesystem>

namespace luin {

void Interpreter::interpret(const Program& program) {
    m_envStack.push_back({});   // global scope
    for (const auto& stmt : program.statements)
        execute(*stmt);
}
enum StmtKind { SK_Other = 0, SK_Show, SK_Assign, SK_If, SK_While, SK_For, SK_Rtn, SK_ExprStmt,
                SK_IndexAssign, SK_CompoundMember, SK_CompoundIndex, SK_Block };

static int classifyStmt(const Stmt& s) {
    if (dynamic_cast<const ShowStmt*>(&s)) return SK_Show;
    if (dynamic_cast<const AssignmentStmt*>(&s)) return SK_Assign;
    if (dynamic_cast<const IfStmt*>(&s)) return SK_If;
    if (dynamic_cast<const WhileStmt*>(&s)) return SK_While;
    if (dynamic_cast<const ForStmt*>(&s)) return SK_For;
    if (dynamic_cast<const RtnStmt*>(&s)) return SK_Rtn;
    if (dynamic_cast<const ExprStmt*>(&s)) return SK_ExprStmt;
    if (dynamic_cast<const IndexAssignmentStmt*>(&s)) return SK_IndexAssign;
    if (dynamic_cast<const CompoundMemberAssignmentStmt*>(&s)) return SK_CompoundMember;
    if (dynamic_cast<const CompoundIndexAssignmentStmt*>(&s)) return SK_CompoundIndex;
    if (dynamic_cast<const BlockStmt*>(&s)) return SK_Block;
    return SK_Other;
}

void Interpreter::execute(const Stmt& stmt) {
    int k = stmt.kindId;
    if (k == -1) k = stmt.kindId = classifyStmt(stmt);
    switch (k) {
        case SK_Show:           return executeShowStmt(static_cast<const ShowStmt&>(stmt));
        case SK_Assign:         return executeAssignmentStmt(static_cast<const AssignmentStmt&>(stmt));
        case SK_If:             return executeIfStmt(static_cast<const IfStmt&>(stmt));
        case SK_While:          return executeWhileStmt(static_cast<const WhileStmt&>(stmt));
        case SK_For:            return executeForStmt(static_cast<const ForStmt&>(stmt));
        case SK_Rtn:            return executeRtnStmt(static_cast<const RtnStmt&>(stmt));
        case SK_ExprStmt:       evaluate(*static_cast<const ExprStmt&>(stmt).expression); return;
        case SK_IndexAssign:    return executeIndexAssignmentStmt(static_cast<const IndexAssignmentStmt&>(stmt));
        case SK_CompoundMember: return executeCompoundMemberAssignmentStmt(static_cast<const CompoundMemberAssignmentStmt&>(stmt));
        case SK_CompoundIndex:  return executeCompoundIndexAssignmentStmt(static_cast<const CompoundIndexAssignmentStmt&>(stmt));
        case SK_Block:          return executeBlock(static_cast<const BlockStmt&>(stmt));
        default:                return executeOther(stmt);
    }
}

void Interpreter::executeOther(const Stmt& stmt) {
    if (auto* s = dynamic_cast<const ShowStmt*>(&stmt)) {
        executeShowStmt(*s);
    } else if (auto* a = dynamic_cast<const AssignmentStmt*>(&stmt)) {
        executeAssignmentStmt(*a);
    } else if (auto* ask = dynamic_cast<const AskStmt*>(&stmt)) {
        executeAskStmt(*ask);
    } else if (auto* ifStmt = dynamic_cast<const IfStmt*>(&stmt)) {
        executeIfStmt(*ifStmt);
    } else if (auto* switchStmt = dynamic_cast<const SwitchStmt*>(&stmt)) {
        executeSwitchStmt(*switchStmt);
    } else if (auto* whileStmt = dynamic_cast<const WhileStmt*>(&stmt)) {
        executeWhileStmt(*whileStmt);
    } else if (auto* forStmt = dynamic_cast<const ForStmt*>(&stmt)) {
        executeForStmt(*forStmt);
    } else if (auto* loopStmt = dynamic_cast<const LoopStmt*>(&stmt)) {
        executeLoopStmt(*loopStmt);
    } else if (dynamic_cast<const SloopStmt*>(&stmt)) {
        throw SloopException();
    } else if (auto* rtn = dynamic_cast<const RtnStmt*>(&stmt)) {
        executeRtnStmt(*rtn);
    } else if (auto* fn = dynamic_cast<const FnStmt*>(&stmt)) {
        executeFnStmt(*fn);
    } else if (auto* cls = dynamic_cast<const ClassStmt*>(&stmt)) {
        executeClassStmt(*cls);
    } else if (auto* tryStmt = dynamic_cast<const TryStmt*>(&stmt)) {
        executeTryStmt(*tryStmt);
    } else if (auto* importStmt = dynamic_cast<const ImportStmt*>(&stmt)) {
        executeImportStmt(*importStmt);
    } else if (auto* enumStmt = dynamic_cast<const EnumStmt*>(&stmt)) {
        executeEnumStmt(*enumStmt);
    } else if (auto* structStmt = dynamic_cast<const StructStmt*>(&stmt)) {
        executeStructStmt(*structStmt);
    } else if (auto* nsStmt = dynamic_cast<const NamespaceStmt*>(&stmt)) {
        executeNamespaceStmt(*nsStmt);
    } else if (auto* usingStmt = dynamic_cast<const UsingStmt*>(&stmt)) {
        executeUsingStmt(*usingStmt);
    } else if (auto* yieldStmt = dynamic_cast<const YieldStmt*>(&stmt)) {
        executeYieldStmt(*yieldStmt);
    } else if (auto* withStmt = dynamic_cast<const WithStmt*>(&stmt)) {
        executeWithStmt(*withStmt);
    } else if (auto* deferStmt = dynamic_cast<const DeferStmt*>(&stmt)) {
        executeDeferStmt(*deferStmt);
    } else if (auto* unpackStmt = dynamic_cast<const UnpackStmt*>(&stmt)) {
        executeUnpackStmt(*unpackStmt);
    } else if (auto* attrStmt = dynamic_cast<const AttributeStmt*>(&stmt)) {
        if (attrStmt->attr == "deprecated") {
            std::cerr << "[warning] deprecated: attribute noted\n";
        }
        if (attrStmt->inner)
            execute(*attrStmt->inner);
    } else if (auto* cascadeStmt = dynamic_cast<const CascadeStmt*>(&stmt)) {
        executeCascadeStmt(*cascadeStmt);
    } else if (auto* commitStmt = dynamic_cast<const CommitStmt*>(&stmt)) {
        executeCommitStmt(*commitStmt);
    } else if (auto* exprStmt = dynamic_cast<const ExprStmt*>(&stmt)) {
        // Run the function/method expression and discard the return value
        evaluate(*exprStmt->expression);
    } else if (auto* memAssign = dynamic_cast<const MemberAssignmentStmt*>(&stmt)) {
        Value objVal = evaluate(*memAssign->object);
        if (std::holds_alternative<std::shared_ptr<Class>>(objVal)) {
            auto cls = std::get<std::shared_ptr<Class>>(objVal);
            std::string key;
            if (!findStaticSlot(cls, memAssign->member, &key))
                throw std::runtime_error("Class '" + cls->name + "' has no static field '" + memAssign->member + "'");
            Value nv = evaluate(*memAssign->value);
            Value* slot = findStaticSlot(cls, memAssign->member, &key);   // re-find: evaluate() may move frames
            trackCascadeWrite(key, *slot);
            *slot = nv;
        } else {
        if (!std::holds_alternative<std::shared_ptr<ClassInstance>>(objVal)) {
            throw std::runtime_error("Only class instances can contain mutable fields.");
        }
        auto instance = std::get<std::shared_ptr<ClassInstance>>(objVal);
        trackCascadeInstance(instance);  // full field map once per instance
        Value computedValue = evaluate(*memAssign->value);
        instance->fields[memAssign->member] = computedValue;
        }
    } else if (auto* idxAssign = dynamic_cast<const IndexAssignmentStmt*>(&stmt)) {
        executeIndexAssignmentStmt(*idxAssign);
    } else if (auto* cMem = dynamic_cast<const CompoundMemberAssignmentStmt*>(&stmt)) {
        executeCompoundMemberAssignmentStmt(*cMem);
    } else if (auto* cIdx = dynamic_cast<const CompoundIndexAssignmentStmt*>(&stmt)) {
        executeCompoundIndexAssignmentStmt(*cIdx);
    } else if (auto* block = dynamic_cast<const BlockStmt*>(&stmt)) {
        // A bare '{ ... }' used as a single statement (e.g. brace-form 'if').
        executeBlock(*block);
    } else { // <-- Notice how everything pairs up properly here
        throw std::runtime_error("Unknown statement type in interpreter.");
    }
}

void Interpreter::executeBlock(const BlockStmt& block) {
    size_t deferBase = m_deferStack.size();
    try {
        for (const auto& stmt : block.statements)
            execute(*stmt);
    } catch (...) {
        // run defers even on exception
        while (m_deferStack.size() > deferBase) {
            Stmt* d = m_deferStack.back();
            m_deferStack.pop_back();
            try { execute(*d); } catch (...) {}
        }
        throw;
    }
    while (m_deferStack.size() > deferBase) {
        Stmt* d = m_deferStack.back();
        m_deferStack.pop_back();
        execute(*d);
    }
}

Value* Interpreter::findVariable(const std::string& name) {
    // Visible: every frame of the CURRENT function (m_frameBase .. top) plus the
    // global frame (0). Frames of callers further down the stack are hidden.
    for (size_t i = m_envStack.size(); i-- > m_frameBase; ) {
        auto found = m_envStack[i].find(name);
        if (found != m_envStack[i].end()) return &found->second;
    }
    if (m_curModule) {                       // inside a namespace function: its siblings / variables
        auto found = m_curModule->members.find(name);
        if (found != m_curModule->members.end()) return &found->second;
    }
    if (m_frameBase > 0) {
        auto found = m_envStack[0].find(name);
        if (found != m_envStack[0].end()) return &found->second;
    }
    return nullptr;
}

void Interpreter::executeShowStmt(const ShowStmt& stmt) {
    Value val = evaluate(*stmt.expression);
    std::cout << valueToString(val) << std::endl;
}

void Interpreter::executeAssignmentStmt(const AssignmentStmt& stmt) {
    Value val = evaluate(*stmt.value);
    // Safe cascade: deep-copy shared objects so a=u / b=u diverge under mutation
    if (!m_cascadeStack.empty() && !m_cascadeStack.back().isUnsafe)
        val = deepCopyValue(val);
    if (Value* existing = findVariable(stmt.name)) {
        if (m_constNames.count(stmt.name))
            throw std::runtime_error("Cannot reassign const variable '" + stmt.name + "'");
        trackCascadeWrite(stmt.name, *existing);
        *existing = val;
    } else {
        if (!m_cascadeStack.empty()) {
            auto& frame = m_cascadeStack.back();
            if (!frame.originals.count(stmt.name))
                frame.originals[stmt.name] = NullType{};
        }
        m_envStack.back()[stmt.name] = val;
        if (stmt.isConst)
            m_constNames.insert(stmt.name);
    }
}

void Interpreter::executeAskStmt(const AskStmt& stmt) {
    Value promptVal = evaluate(*stmt.prompt);
    if (!std::holds_alternative<std::string>(promptVal))
        throw std::runtime_error("Prompt in ask() must be a string");
    std::string promptStr = std::get<std::string>(promptVal);
    std::cout << promptStr << std::flush;

    std::string input;
    std::getline(std::cin, input);

    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string tok;
    while (iss >> tok) tokens.push_back(tok);

    if (tokens.size() != stmt.variables.size())
        throw std::runtime_error("ask: expected " + std::to_string(stmt.variables.size()) +
                                 " inputs, got " + std::to_string(tokens.size()));

    for (size_t i = 0; i < stmt.variables.size(); ++i) {
        // Search the whole scope chain (same rule as reads/assignments) instead
        // of only the innermost frame, so ask() can update outer/global variables.
        Value* found = findVariable(stmt.variables[i]);
        if (!found)
            throw std::runtime_error("Undefined variable '" + stmt.variables[i] + "' in ask");
        Value& old = *found;
        const std::string& token = tokens[i];

        if (std::holds_alternative<int>(old)) {
            try {
                size_t pos;
                int val = std::stoi(token, &pos);
                if (pos != token.size()) throw std::invalid_argument("");
                old = val;
            } catch (...) {
                throw std::runtime_error("Cannot put '" + token + "' into integer variable");
            }
        } else if (std::holds_alternative<double>(old)) {
            try {
                size_t pos;
                double val = std::stod(token, &pos);
                if (pos != token.size()) throw std::invalid_argument("");
                old = val;
            } catch (...) {
                throw std::runtime_error("Cannot put '" + token + "' into float variable");
            }
        } else if (std::holds_alternative<bool>(old)) {
            if (token == "true") old = true;
            else if (token == "false") old = false;
            else throw std::runtime_error("Cannot put '" + token + "' into boolean (true/false only)");
        } else {
            old = token; // string
        }
    }
}

void Interpreter::executeIfStmt(const IfStmt& stmt) {
    if (isTruthy(evaluate(*stmt.condition)))
        execute(*stmt.thenBranch);
    else if (stmt.elseBranch)
        execute(*stmt.elseBranch);
}

void Interpreter::executeSwitchStmt(const SwitchStmt& stmt) {
    Value subject = evaluate(*stmt.expression);
    for (const auto& c : stmt.cases) {
        bool matched = false;
        // pattern bind: single identifier value binds the subject
        if (c.values.size() == 1) {
            if (auto* var = dynamic_cast<const VariableExpr*>(c.values[0].get())) {
                // `case x if guard:` is a bind pattern (binds the subject to x).
                // Without a guard, a name that is ALREADY defined (a constant, say) is compared
                // by value like any other case value; only an undefined name still binds.
                if (c.guard || !findVariable(var->name)) {
                    m_envStack.back()[var->name] = subject;
                    matched = true;
                }
            }
        }
        if (!matched) {
            for (const auto& vExpr : c.values) {
                Value v = evaluate(*vExpr);
                if (valuesEqual(subject, v)) {
                    matched = true;
                    break;
                }
            }
        }
        if (matched) {
            if (c.guard && !isTruthy(evaluate(*c.guard)))
                continue;  // guard failed
            execute(*c.body);
            return;
        }
    }
    if (stmt.defaultBody)
        execute(*stmt.defaultBody);
}

void Interpreter::executeWhileStmt(const WhileStmt& stmt) {
    while (isTruthy(evaluate(*stmt.condition))) {
        try {
            executeBlock(*stmt.body);
        } catch (const SloopException&) {
            break;
        } catch (const ReturnException&) {
            throw; // propagate
        }
    }
}

void Interpreter::executeForStmt(const ForStmt& stmt) {
    // `for x in f(...)`: evaluate the call in generator-collect mode (see m_forCollect).
    std::vector<Value> collected;
    if (dynamic_cast<const CallExpr*>(stmt.iterable.get())) m_forCollect = &collected;
    Value iterableVal;
    try {
        iterableVal = evaluate(*stmt.iterable);
    } catch (...) {
        m_forCollect = nullptr;
        throw;
    }
    m_forCollect = nullptr;

    // returns false when the loop must stop (sloop)
    auto runBody = [&](const Value& item) -> bool {
        m_envStack.back()[stmt.iterator] = item;
        try {
            executeBlock(*stmt.body);
        } catch (const SloopException&) {
            return false;
        }
        return true;
    };

    if (!collected.empty()) {                       // generator: every yielded value
        for (size_t i = 0; i < collected.size(); ++i)
            if (!runBody(collected[i])) break;
    } else if (std::holds_alternative<std::shared_ptr<ValueArray>>(iterableVal)) {
        auto arr = std::get<std::shared_ptr<ValueArray>>(iterableVal);
        // index-based and live: safe even if the body appends to / changes the array
        for (size_t i = 0; i < arr->elements.size(); ++i) {
            Value item = arr->elements[i];
            if (!runBody(item)) break;
        }
    } else if (std::holds_alternative<std::string>(iterableVal)) {
        std::string s = std::get<std::string>(iterableVal);          // each character
        for (size_t i = 0; i < s.size(); ++i)
            if (!runBody(Value(std::string(1, s[i])))) break;
    } else if (std::holds_alternative<std::shared_ptr<ValueDict>>(iterableVal)) {
        auto d = std::get<std::shared_ptr<ValueDict>>(iterableVal);
        std::vector<std::string> keys = d->order;                     // keys, insertion order
        for (const auto& k : keys)
            if (!runBody(Value(k))) break;
    } else {
        throw std::runtime_error("For loop iterable must be an array, a string, a dict or a generator call");
    }
}

void Interpreter::executeLoopStmt(const LoopStmt& stmt) {
    while (true) {
        try {
            executeBlock(*stmt.body);
        } catch (const SloopException&) {
            break;
        } catch (const ReturnException&) {
            throw;
        }
    }
}

void Interpreter::executeTryStmt(const TryStmt& stmt) {
    bool caught = false;
    std::string message;
    try {
        executeBlock(*stmt.body);
        // Ran clean: clear any earlier error so get(e) doesn't report stale info.
        m_lastError.clear();
        m_hasError = false;
    } catch (const ReturnException&) {
        throw;  // control flow (rtn), not a real error — must propagate
    } catch (const SloopException&) {
        throw;  // control flow (sloop break), not a real error — must propagate
    } catch (const YieldException&) {
        throw;  // control flow (yield) — try used to swallow it as if it were an error
    } catch (const std::exception& e) {
        // A genuine runtime error: remember its message for get(e) and swallow
        // it here so the program keeps running instead of crashing.
        m_lastError = e.what();
        m_hasError = true;
        caught = true;
        message = e.what();
    }
    // try { ... } catch e { ... }: run the handler OUTSIDE the try so its own errors propagate
    if (caught && stmt.catchBody) {
        m_envStack.back()[stmt.catchVar] = message;
        executeBlock(*stmt.catchBody);
    }
}

void Interpreter::executeIndexAssignmentStmt(const IndexAssignmentStmt& stmt) {
    Value obj = evaluate(*stmt.object);
    if (std::holds_alternative<std::shared_ptr<ValueDict>>(obj)) {
        auto dict = std::get<std::shared_ptr<ValueDict>>(obj);
        std::string key = dictKey(evaluate(*stmt.index));
        Value nv = evaluate(*stmt.value);
        trackCascadeDict(dict);
        dict->set(key, nv);                 // creates the key if it is new
        return;
    }
    if (!std::holds_alternative<std::shared_ptr<ValueArray>>(obj))
        throw std::runtime_error("Only arrays and dicts support index assignment (e.g. arr[i] = value, d[\"k\"] = value)");
    auto arr = std::get<std::shared_ptr<ValueArray>>(obj);

    Value idxVal = evaluate(*stmt.index);
    if (!std::holds_alternative<int>(idxVal))
        throw std::runtime_error("Array index must be an integer");
    int idx = std::get<int>(idxVal);
    if (idx < 0 || idx >= static_cast<int>(arr->elements.size()))
        throw std::runtime_error("Array index out of range: " + std::to_string(idx));

    trackCascadeArray(arr);  // full array once
    arr->elements[idx] = evaluate(*stmt.value);
}

void Interpreter::executeCompoundMemberAssignmentStmt(const CompoundMemberAssignmentStmt& stmt) {
    Value objVal = evaluate(*stmt.object);
    if (std::holds_alternative<std::shared_ptr<Class>>(objVal)) {
        auto cls = std::get<std::shared_ptr<Class>>(objVal);
        Value rhs = evaluate(*stmt.value);
        std::string key;
        Value* slot = findStaticSlot(cls, stmt.member, &key);
        if (!slot) throw std::runtime_error("Class '" + cls->name + "' has no static field '" + stmt.member + "'");
        Value current = *slot;
        Value result = applyBinaryOp(stmt.op, current, rhs);
        slot = findStaticSlot(cls, stmt.member, &key);
        trackCascadeWrite(key, *slot);
        *slot = result;
        return;
    }
    if (!std::holds_alternative<std::shared_ptr<ClassInstance>>(objVal))
        throw std::runtime_error("Compound assignment on a field needs a class instance");
    auto inst = std::get<std::shared_ptr<ClassInstance>>(objVal);
    Value rhs = evaluate(*stmt.value);
    auto it = inst->fields.find(stmt.member);   // looked up AFTER evaluating rhs (it may mutate fields)
    if (it == inst->fields.end())
        throw std::runtime_error("Field '" + stmt.member + "' not found (compound assignment needs an existing field)");
    Value current = it->second;
    Value result = applyBinaryOp(stmt.op, current, rhs);
    trackCascadeInstance(inst);           // snapshot BEFORE writing, as plain member assignment does
    inst->fields[stmt.member] = result;
}

void Interpreter::executeCompoundIndexAssignmentStmt(const CompoundIndexAssignmentStmt& stmt) {
    Value obj = evaluate(*stmt.object);
    if (std::holds_alternative<std::shared_ptr<ValueDict>>(obj)) {
        auto dict = std::get<std::shared_ptr<ValueDict>>(obj);
        std::string key = dictKey(evaluate(*stmt.index));
        Value rhs = evaluate(*stmt.value);
        auto it = dict->entries.find(key);
        if (it == dict->entries.end())
            throw std::runtime_error("Key '" + key + "' not found (compound assignment needs an existing key)");
        Value result = applyBinaryOp(stmt.op, it->second, rhs);
        trackCascadeDict(dict);
        dict->set(key, result);
        return;
    }
    if (!std::holds_alternative<std::shared_ptr<ValueArray>>(obj))
        throw std::runtime_error("Compound assignment on arr[i] needs an array or dict");
    auto arr = std::get<std::shared_ptr<ValueArray>>(obj);
    Value idxVal = evaluate(*stmt.index);
    if (!std::holds_alternative<int>(idxVal))
        throw std::runtime_error("Array index must be an integer");
    int idx = std::get<int>(idxVal);
    Value rhs = evaluate(*stmt.value);
    if (idx < 0 || idx >= static_cast<int>(arr->elements.size()))
        throw std::runtime_error("Array index out of range: " + std::to_string(idx));
    Value result = applyBinaryOp(stmt.op, arr->elements[idx], rhs);
    trackCascadeArray(arr);
    arr->elements[idx] = result;
}

void Interpreter::executeImportStmt(const ImportStmt& stmt) {
    // Native modules, v2.2.
    if (stmt.moduleName == "math") {
        m_envStack.back()["math"] = createMathModule();
    } else if (stmt.moduleName == "time") {
        m_envStack.back()["time"] = createTimeModule();
    } else if (stmt.moduleName == "string") {
        m_envStack.back()["string"] = createStringModule();
    } else if (stmt.moduleName == "random") {
        m_envStack.back()["random"] = createRandomModule();
    } else if (stmt.moduleName == "arrays") {
        m_envStack.back()["arrays"] = createArraysModule();
    } else if (stmt.moduleName == "os") {
        m_envStack.back()["os"] = createOsModule();
    } else if (stmt.moduleName == "app") {
        m_envStack.back()["app"] = createAppModule();
    } else if (stmt.moduleName == "gui") {
        m_envStack.back()["gui"] = createGuiModule();
    } else if (stmt.moduleName == "pkg") {
        m_envStack.back()["pkg"] = createPkgModule();
    } else if (stmt.moduleName.size() > 3 &&
               stmt.moduleName.substr(stmt.moduleName.size() - 3) == ".sx") {
        // v2.2: import "some_program.sx" / import some_program.sx --
        // loads another Luin script's fn/cls definitions into scope.
        executeSxFileImport(stmt.moduleName);
    } else {
        throw std::runtime_error("Unknown module '" + stmt.moduleName + "'");
    }
}

void Interpreter::executeSxFileImport(const std::string& path) {
    namespace fs = std::filesystem;

    std::error_code ec;
    fs::path resolved = fs::absolute(path, ec);
    std::string key = ec ? path : resolved.string();

    // Already imported (directly or via a cycle) -- no-op.
    if (m_importedSxFiles.count(key)) return;
    m_importedSxFiles.insert(key);

    std::ifstream file(path);
    if (!file.is_open())
        throw std::runtime_error("import: could not open '" + path + "'");
    std::ostringstream buffer;
    buffer << file.rdbuf();

    Lexer lexer(buffer.str());
    auto tokens = lexer.scanTokens();
    Parser parser(std::move(tokens));
    auto program = parser.parse();
    if (!program)
        throw std::runtime_error("import: parsing failed for '" + path + "'");

    // Only top-level fn/cls definitions are imported into the current
    // scope; other top-level statements in the imported file (e.g. show(),
    // assignments) are executed too, same as running the file directly --
    // this matches how `fn`/`cls` already register themselves globally
    // when a program runs, so importing "runs" the file once and leaves
    // its functions/classes available to the importer afterward.
    Program* rawProgram = program.get();
    m_importedPrograms.push_back(std::move(program));
    for (const auto& s : rawProgram->statements) {
        execute(*s);
    }
}

void Interpreter::executeRtnStmt(const RtnStmt& stmt) {
    if (stmt.value)
        throw ReturnException(evaluate(*stmt.value));
    else
        throw ReturnException(Value(std::string("")));  // void return
}

void Interpreter::executeFnStmt(const FnStmt& stmt) {
    auto func = std::make_shared<Function>();
    func->def = const_cast<FnStmt*>(&stmt);
    m_envStack.back()[stmt.name] = func;
}

void Interpreter::executeClassStmt(const ClassStmt& stmt) {
    auto cls = std::make_shared<Class>();
    cls->name = stmt.name;
    cls->parent = stmt.parentName;
    // inheritance: copy parent methods first, then override
    if (!stmt.parentName.empty()) {
        auto it = m_classes.find(stmt.parentName);
        if (it == m_classes.end())
            throw std::runtime_error("Unknown parent class '" + stmt.parentName + "'");
        for (const auto& kv : it->second->methods)
            cls->methods[kv.first] = kv.second;
    }
    for (const auto& method : stmt.methods)
        cls->methods[method->name] = method.get();
    // static fields
    for (const auto& sf : stmt.staticFields) {
        Value v = evaluate(*sf.second);
        // store on a module-like entry ClassName.field via a synthetic module
        // For simplicity put statics in a parallel map keyed by ClassName.field
        m_envStack.back()[stmt.name + "." + sf.first] = v;
    }
    m_envStack.back()[stmt.name] = cls;
    m_classes[stmt.name] = cls;
}

// ---------- Expression evaluation ----------

// Node kinds are worked out ONCE per AST node (dynamic_cast chain) and cached in node.kindId;
// afterwards evaluation is a single switch instead of up to ~20 dynamic_casts per node.
static int classifyExpr(const Expr& e) {
    if (dynamic_cast<const StringLiteral*>(&e)) return 0;
    if (dynamic_cast<const FStringLiteral*>(&e)) return 1;
    if (dynamic_cast<const NumberLiteral*>(&e)) return 2;
    if (dynamic_cast<const FloatLiteral*>(&e)) return 3;
    if (dynamic_cast<const BoolLiteral*>(&e)) return 4;
    if (dynamic_cast<const NullLiteral*>(&e)) return 5;
    if (dynamic_cast<const VariableExpr*>(&e)) return 6;
    if (dynamic_cast<const SelfExpr*>(&e)) return 7;
    if (dynamic_cast<const MemberAccessExpr*>(&e)) return 8;
    if (dynamic_cast<const CallExpr*>(&e)) return 9;
    if (dynamic_cast<const ArrayLiteral*>(&e)) return 10;
    if (dynamic_cast<const DictLiteral*>(&e)) return 11;
    if (dynamic_cast<const IndexExpr*>(&e)) return 12;
    if (dynamic_cast<const BinaryOpExpr*>(&e)) return 13;
    if (dynamic_cast<const UnaryOpExpr*>(&e)) return 14;
    if (dynamic_cast<const TernaryExpr*>(&e)) return 15;
    if (dynamic_cast<const SliceExpr*>(&e)) return 16;
    if (dynamic_cast<const LambdaExpr*>(&e)) return 17;
    if (dynamic_cast<const SomeExpr*>(&e)) return 18;
    if (dynamic_cast<const NoneExpr*>(&e)) return 19;
    if (dynamic_cast<const EitherExpr*>(&e)) return 20;
    if (dynamic_cast<const MoveExpr*>(&e)) return 21;
    return -2;
}

Value Interpreter::evaluate(const Expr& expr) {
    int k = expr.kindId;
    if (k == -1) k = expr.kindId = classifyExpr(expr);
    switch (k) {
        case 0: return evaluateStringLiteral(static_cast<const StringLiteral&>(expr));
        case 1: return evaluateFStringLiteral(static_cast<const FStringLiteral&>(expr));
        case 2: return evaluateNumberLiteral(static_cast<const NumberLiteral&>(expr));
        case 3: return evaluateFloatLiteral(static_cast<const FloatLiteral&>(expr));
        case 4: return evaluateBoolLiteral(static_cast<const BoolLiteral&>(expr));
        case 5: return NullType{};   // null / none
        case 6: return evaluateVariableExpr(static_cast<const VariableExpr&>(expr));
        case 7: return evaluateSelfExpr(static_cast<const SelfExpr&>(expr));
        case 8: return evaluateMemberAccessExpr(static_cast<const MemberAccessExpr&>(expr));
        case 9: return evaluateCallExpr(static_cast<const CallExpr&>(expr));
        case 10: return evaluateArrayLiteral(static_cast<const ArrayLiteral&>(expr));
        case 11: return evaluateDictLiteral(static_cast<const DictLiteral&>(expr));
        case 12: return evaluateIndexExpr(static_cast<const IndexExpr&>(expr));
        case 13: return evaluateBinaryOp(static_cast<const BinaryOpExpr&>(expr));
        case 14: return evaluateUnaryOpExpr(static_cast<const UnaryOpExpr&>(expr));
        case 15: return evaluateTernaryExpr(static_cast<const TernaryExpr&>(expr));
        case 16: return evaluateSliceExpr(static_cast<const SliceExpr&>(expr));
        case 17: return evaluateLambdaExpr(static_cast<const LambdaExpr&>(expr));
        case 18: return evaluateSomeExpr(static_cast<const SomeExpr&>(expr));
        case 19: return NullType{};   // null / none
        case 20: return evaluateEitherExpr(static_cast<const EitherExpr&>(expr));
        case 21: return evaluateMoveExpr(static_cast<const MoveExpr&>(expr));
        default: break;
    }
    throw std::runtime_error("Unknown expression type in interpreter.");
}

Value Interpreter::evaluateStringLiteral(const StringLiteral& expr) {
    return expr.value;
}

Value Interpreter::evaluateFStringLiteral(const FStringLiteral& expr) {
    std::ostringstream result;
    for (const auto& segment : expr.segments) {
        if (segment.expr) {
            // Any expression is supported here: variables, member access,
            // arithmetic, unary minus, and function/method calls like
            // {factorial(5)} or {hero.isAlive()}.
            result << valueToString(evaluate(*segment.expr));
        } else {
            result << segment.literal;
        }
    }
    return result.str();
}

Value Interpreter::evaluateNumberLiteral(const NumberLiteral& expr) {
    return expr.value;
}

Value Interpreter::evaluateFloatLiteral(const FloatLiteral& expr) {
    return expr.value;
}

Value Interpreter::evaluateBoolLiteral(const BoolLiteral& expr) {
    return expr.value;
}

Value Interpreter::evaluateVariableExpr(const VariableExpr& expr) {
    if (Value* found = findVariable(expr.name)) return *found;
    throw std::runtime_error("Undefined variable '" + expr.name + "'");
}

Value Interpreter::evaluateSelfExpr(const SelfExpr& expr) {
    (void)expr;
    if (Value* found = findVariable("self")) return *found;
    throw std::runtime_error("'self' used outside of a method");
}

Value Interpreter::evaluateMemberAccessExpr(const MemberAccessExpr& expr) {
    Value obj = evaluate(*expr.object);
    if (std::holds_alternative<std::shared_ptr<ClassInstance>>(obj)) {
        auto inst = std::get<std::shared_ptr<ClassInstance>>(obj);
        
        // 1. Check if it's a field variable (e.g., p.hp)
        auto it = inst->fields.find(expr.member);
        if (it != inst->fields.end()) return it->second;
        
        // 2. Check if it's a class method (e.g., p.takeDamage)
        if (inst->klass && inst->klass->methods.find(expr.member) != inst->klass->methods.end()) {
            luin::FnStmt* methodStmt = inst->klass->methods[expr.member];
            
            // Wrap it into a callable Function object bound to this specific instance
            auto methodCallable = std::make_shared<Function>(methodStmt, inst); 
            return methodCallable;
        }
        
        throw std::runtime_error("Field or Method '" + expr.member + "' not found");
    }
    if (std::holds_alternative<std::shared_ptr<Module>>(obj)) {
        auto mod = std::get<std::shared_ptr<Module>>(obj);
        auto it = mod->members.find(expr.member);
        if (it == mod->members.end())
            throw std::runtime_error("Module '" + mod->name + "' has no member '" + expr.member + "'");
        return it->second;
    }
    if (std::holds_alternative<std::shared_ptr<Class>>(obj)) {
        auto cls = std::get<std::shared_ptr<Class>>(obj);
        if (Value* sv = findStaticSlot(cls, expr.member)) return *sv;
        auto mit = cls->methods.find(expr.member);
        if (mit != cls->methods.end()) {
            if (!mit->second->isStatic)
                throw std::runtime_error("'" + expr.member + "' is an instance method of '" + cls->name +
                                         "'; call it on an instance, or declare it 'static fn'");
            return std::make_shared<Function>(mit->second, nullptr);   // static: no self
        }
        throw std::runtime_error("Class '" + cls->name + "' has no static member '" + expr.member + "'");
    }
    throw std::runtime_error("Only class instances, classes and modules have fields and methods");
}
Value Interpreter::evaluateIndexExpr(const IndexExpr& expr) {
    Value obj = evaluate(*expr.object);
    Value idxVal = evaluate(*expr.index);

    // v2.6 dictionary access: dict["key"] or dict[key]
    if (std::holds_alternative<std::shared_ptr<ValueDict>>(obj)) {
        auto dict = std::get<std::shared_ptr<ValueDict>>(obj);
        std::string key;
        if (std::holds_alternative<std::string>(idxVal))
            key = std::get<std::string>(idxVal);
        else
            key = valueToString(idxVal);
        auto it = dict->entries.find(key);
        if (it == dict->entries.end())
            return NullType{};  // missing key -> null
        return it->second;
    }

    if (!std::holds_alternative<int>(idxVal))
        throw std::runtime_error("Array/string index must be an integer");
    int idx = std::get<int>(idxVal);

    if (std::holds_alternative<std::shared_ptr<ValueArray>>(obj)) {
        auto arr = std::get<std::shared_ptr<ValueArray>>(obj);
        if (idx < 0 || idx >= static_cast<int>(arr->elements.size()))
            throw std::runtime_error("Array index out of range: " + std::to_string(idx));
        return arr->elements[idx];
    }
    if (std::holds_alternative<std::string>(obj)) {
        const std::string& s = std::get<std::string>(obj);
        if (idx < 0 || idx >= static_cast<int>(s.size()))
            throw std::runtime_error("String index out of range: " + std::to_string(idx));
        return std::string(1, s[idx]);
    }
    throw std::runtime_error("Only arrays, strings and dicts can be indexed with []");
}

Value Interpreter::evaluateGetBuiltin(const CallExpr& expr) {
    const auto& args = expr.arguments;

    if (args.size() == 1) {
        // get(e) — only the literal identifier 'e' is accepted here; it reads
        // the message from the most recent error caught by a try { ... } block.
        auto* var = dynamic_cast<const VariableExpr*>(args[0].get());
        if (!var || var->name != "e")
            throw std::runtime_error(
                "get() with a single argument must be written as get(e), "
                "to read the last error caught by a try block");
        return m_hasError ? m_lastError : std::string("");
    }

    if (args.size() == 2) {
        // Two shapes share this arity:
        //   get("file.ext", varName)  -> READ:  arg0 is a filename (literal or
        //                                        variable), arg1 is the
        //                                        destination variable
        //   get(value, "file.ext")    -> WRITE: arg0 is the value, arg1 is
        //                                        the filename (literal or
        //                                        variable)
        // A literal string/f-string in arg0 is an unambiguous READ signal.
        // Otherwise, when arg1 is a bare identifier, we disambiguate by
        // whether it currently holds a string: a WRITE target must already
        // be a filename string, so if arg1 is undefined or non-string, this
        // must be a READ into a fresh/overwritten destination variable.
        bool arg0IsStringLiteral = dynamic_cast<const StringLiteral*>(args[0].get()) ||
                                    dynamic_cast<const FStringLiteral*>(args[0].get());
        auto* arg1Var = dynamic_cast<const VariableExpr*>(args[1].get());

        bool treatAsRead = false;
        if (arg1Var) {
            if (arg0IsStringLiteral) {
                treatAsRead = true;
            } else {
                Value* existing = findVariable(arg1Var->name);
                if (!existing || !std::holds_alternative<std::string>(*existing))
                    treatAsRead = true;
            }
        }

        if (treatAsRead) {
            // READ: get(filename, varName) — load the file's contents into varName.
            Value fileVal = evaluate(*args[0]);
            if (!std::holds_alternative<std::string>(fileVal))
                throw std::runtime_error("get(filename, var): filename must be a string");
            const std::string& filename = std::get<std::string>(fileVal);

            std::ifstream in(filename, std::ios::in | std::ios::binary);
            if (!in.is_open())
                throw std::runtime_error("get(): could not open file '" + filename + "' for reading");
            std::ostringstream contents;
            contents << in.rdbuf();
            in.close();

            Value data = contents.str();
            // Same scope rule as normal assignment: update if it exists anywhere
            // in the visible chain, otherwise create it in the current scope.
            if (Value* existing = findVariable(arg1Var->name))
                *existing = data;
            else
                m_envStack.back()[arg1Var->name] = data;
            return data;
        }

        // WRITE: get(value, "filename.ext") — writes value's text form to that
        // file, creating the file (with whatever extension is given) if needed.
        Value data = evaluate(*args[0]);
        Value fileVal = evaluate(*args[1]);
        if (!std::holds_alternative<std::string>(fileVal))
            throw std::runtime_error("get(value, filename): filename must be a string");
        const std::string& filename = std::get<std::string>(fileVal);

        std::ofstream out(filename, std::ios::out | std::ios::trunc);
        if (!out.is_open())
            throw std::runtime_error("get(): could not create or open file '" + filename + "'");
        out << valueToString(data);
        out.close();

        return std::string("");  // void-style return, like rtn with no value
    }

    throw std::runtime_error(
        "get() expects either 1 argument (get(e)) or 2 arguments "
        "(get(value, \"filename\") to write, or get(\"filename\", varName) to read)");
}

Value Interpreter::evaluateDelBuiltin(const CallExpr& expr) {
    const auto& args = expr.arguments;
    if (args.empty() || args.size() > 2)
        throw std::runtime_error(
            "del() expects 1 argument (del(\"name\")) or 2 arguments (del(\"name\", \"path\"))");

    Value nameVal = evaluate(*args[0]);
    if (!std::holds_alternative<std::string>(nameVal))
        throw std::runtime_error("del(): file/folder name must be a string");
    const std::string& name = std::get<std::string>(nameVal);

    std::filesystem::path target = name;
    if (args.size() == 2) {
        Value pathVal = evaluate(*args[1]);
        if (!std::holds_alternative<std::string>(pathVal))
            throw std::runtime_error("del(): path must be a string");
        target = std::filesystem::path(std::get<std::string>(pathVal)) / name;
    }

    std::error_code ec;
    if (!std::filesystem::exists(target, ec))
        throw std::runtime_error("del(): '" + target.string() + "' does not exist");

    // remove_all works for both a single file and a whole folder (recursively).
    std::filesystem::remove_all(target, ec);
    if (ec)
        throw std::runtime_error("del(): failed to delete '" + target.string() + "': " + ec.message());

    return std::string("");
}

Value Interpreter::evaluateCrtBuiltin(const CallExpr& expr) {
    const auto& args = expr.arguments;
    if (args.empty() || args.size() > 2)
        throw std::runtime_error(
            "crt() expects 1 argument (crt(\"name\")) or 2 arguments (crt(\"name\", \"path\"))");

    Value nameVal = evaluate(*args[0]);
    if (!std::holds_alternative<std::string>(nameVal))
        throw std::runtime_error("crt(): file/folder name must be a string");
    const std::string& name = std::get<std::string>(nameVal);

    std::filesystem::path target = name;
    if (args.size() == 2) {
        Value pathVal = evaluate(*args[1]);
        if (!std::holds_alternative<std::string>(pathVal))
            throw std::runtime_error("crt(): path must be a string");
        std::filesystem::path dir(std::get<std::string>(pathVal));
        std::error_code dirEc;
        if (!dir.empty())
            std::filesystem::create_directories(dir, dirEc);  // make sure the path exists
        target = dir / name;
    }

    // A name with no extension is treated as a folder; otherwise it's a file
    // (matches del()'s "folder_name" vs "file_name.ext" convention).
    bool isFolder = !target.has_extension();
    std::error_code ec;

    if (isFolder) {
        std::filesystem::create_directories(target, ec);
        if (ec)
            throw std::runtime_error("crt(): failed to create folder '" + target.string() + "': " + ec.message());
    } else {
        if (target.has_parent_path())
            std::filesystem::create_directories(target.parent_path(), ec);
        std::ofstream out(target);
        if (!out.is_open())
            throw std::runtime_error("crt(): failed to create file '" + target.string() + "'");
        out.close();
    }

    return std::string("");
}

Value Interpreter::evaluateLenBuiltin(const CallExpr& expr) {
    const auto& args = expr.arguments;
    if (args.size() != 1)
        throw std::runtime_error("len() expects exactly 1 argument");
    Value v = evaluate(*args[0]);
    if (std::holds_alternative<std::shared_ptr<ValueArray>>(v))
        return static_cast<int>(std::get<std::shared_ptr<ValueArray>>(v)->elements.size());
    if (std::holds_alternative<std::string>(v))
        return static_cast<int>(std::get<std::string>(v).size());
    if (std::holds_alternative<std::shared_ptr<ValueDict>>(v))
        return static_cast<int>(std::get<std::shared_ptr<ValueDict>>(v)->order.size());
    throw std::runtime_error("len(): argument must be an array, a string or a dict");
}

Value Interpreter::evaluateCallExpr(const CallExpr& expr) {
    // take over (and clear) the generator-collect request from an enclosing `for`
    std::vector<Value>* collectOut = m_forCollect;
    m_forCollect = nullptr;

    // 'get' / 'del' / 'crt' / 'len' are reserved builtins, handled before
    // normal variable/function resolution so the user never has to (and
    // can't) redefine them.
    if (auto* calleeVar = dynamic_cast<const VariableExpr*>(expr.callee.get())) {
        if (calleeVar->name == "get") return evaluateGetBuiltin(expr);
        if (calleeVar->name == "del") return evaluateDelBuiltin(expr);
        if (calleeVar->name == "crt") return evaluateCrtBuiltin(expr);
        if (calleeVar->name == "len") return evaluateLenBuiltin(expr);
        if (calleeVar->name == "fold") return evaluateFoldBuiltin(expr);
        if (calleeVar->name == "is_some") return evaluateIsSomeBuiltin(expr);
        if (calleeVar->name == "unwrap") return evaluateUnwrapBuiltin(expr);
    }

    Value callee = evaluate(*expr.callee);
    std::vector<Value> args;
    for (const auto& arg : expr.arguments)
        args.push_back(evaluate(*arg));

    if (std::holds_alternative<std::shared_ptr<NativeFunction>>(callee)) {
        auto native = std::get<std::shared_ptr<NativeFunction>>(callee);
        return native->fn(args);
    }

    if (std::holds_alternative<std::shared_ptr<Function>>(callee)) {
        auto func = std::get<std::shared_ptr<Function>>(callee);
        FnStmt* def = func->def;
        size_t required = 0;
        for (size_t i = 0; i < def->params.size(); ++i) {
            if (i >= def->defaultValues.size() || !def->defaultValues[i])
                required = i + 1;
        }
        if (args.size() < required || args.size() > def->params.size())
            throw std::runtime_error("Function '" + def->name + "' expects " +
                                     std::to_string(required) + ".." +
                                     std::to_string(def->params.size()) +
                                     " arguments, got " + std::to_string(args.size()));

        FrameScope scope(*this);   // new function scope; popped automatically, even on errors
        CollectScope collectScope(*this, collectOut);   // nested ordinary calls reset this to nullptr
        std::shared_ptr<Module> modKeep = func->module.lock();
        ModuleScope moduleScope(*this, modKeep.get());  // null for ordinary functions
        if (func->captured)                              // closure variables first, so params can shadow them
            for (const auto& kv : *func->captured) m_envStack.back()[kv.first] = kv.second;
        if (func->closure != nullptr)
            m_envStack.back()["self"] = func->closure;

        for (size_t i = 0; i < def->params.size(); ++i) {
            if (i < args.size())
                m_envStack.back()[def->params[i]] = args[i];
            else if (i < def->defaultValues.size() && def->defaultValues[i]) {
                Value dv = evaluate(*def->defaultValues[i]);   // may push frames; do not hold references across it
                m_envStack.back()[def->params[i]] = dv;
            } else
                throw std::runtime_error("Missing argument for parameter '" + def->params[i] + "'");
            // soft concept/type check
            if (i < def->paramTypes.size() && !def->paramTypes[i].empty()) {
                const std::string& ty = def->paramTypes[i];
                Value& av = m_envStack.back()[def->params[i]];
                bool ok = true;
                if (ty == "num" || ty == "int" || ty == "float")
                    ok = std::holds_alternative<int>(av) || std::holds_alternative<double>(av);
                else if (ty == "str" || ty == "string")
                    ok = std::holds_alternative<std::string>(av);
                else if (ty == "bool")
                    ok = std::holds_alternative<bool>(av);
                else if (ty == "array")
                    ok = std::holds_alternative<std::shared_ptr<ValueArray>>(av);
                if (!ok)
                    throw std::runtime_error("Type constraint failed: parameter '" +
                        def->params[i] + "' expected " + ty);
            }
        }
        try {
            executeBlock(*def->body);
            return Value(std::string(""));
        } catch (const ReturnException& ret) {
            return ret.value;
        } catch (const YieldException& y) {
            return y.value;  // simple generator: first yield returns
        }
    }
    else if (std::holds_alternative<std::shared_ptr<Class>>(callee)) {
        auto cls = std::get<std::shared_ptr<Class>>(callee);
        auto inst = std::make_shared<ClassInstance>();
        inst->klass = cls;

        // struct sugar: if we have recorded fields and no init, assign args positionally
        auto sfit = m_structFields.find(cls->name);
        if (sfit != m_structFields.end() && cls->methods.find("init") == cls->methods.end()) {
            const auto& fields = sfit->second;
            if (args.size() != fields.size())
                throw std::runtime_error("struct '" + cls->name + "' expects " +
                                         std::to_string(fields.size()) + " arguments");
            for (size_t i = 0; i < fields.size(); ++i)
                inst->fields[fields[i]] = args[i];
            return inst;
        }

        auto initIt = cls->methods.find("init");
        if (initIt == cls->methods.end())
            throw std::runtime_error("Class '" + cls->name + "' has no init method");
        FnStmt* init = initIt->second;
        FrameScope scope(*this);   // popped automatically, even on errors
        m_envStack.back()["self"] = inst;

        size_t required = 0;
        for (size_t i = 0; i < init->params.size(); ++i) {
            if (i >= init->defaultValues.size() || !init->defaultValues[i])
                required = i + 1;
        }
        if (args.size() < required || args.size() > init->params.size())
            throw std::runtime_error("init expects " + std::to_string(required) + ".." +
                                     std::to_string(init->params.size()) +
                                     " arguments, got " + std::to_string(args.size()));
        for (size_t i = 0; i < init->params.size(); ++i) {
            if (i < args.size())
                m_envStack.back()[init->params[i]] = args[i];
            else if (i < init->defaultValues.size() && init->defaultValues[i]) {
                Value dv = evaluate(*init->defaultValues[i]);
                m_envStack.back()[init->params[i]] = dv;
            }
        }
        try {
            executeBlock(*init->body);
            return inst;
        } catch (const ReturnException&) {
            return inst;
        }
    }
    throw std::runtime_error("Cannot call a non-function value");
}

Value Interpreter::evaluateUnaryOpExpr(const UnaryOpExpr& expr) {
    if (expr.op == UnaryOp::PRE_INC || expr.op == UnaryOp::PRE_DEC ||
        expr.op == UnaryOp::POST_INC || expr.op == UnaryOp::POST_DEC)
        return evaluateIncDec(expr);          // must not pre-evaluate the operand (index side effects!)
    Value v = evaluate(*expr.operand);
    switch (expr.op) {
        case UnaryOp::MINUS:
            if (std::holds_alternative<int>(v)) {
                if (std::get<int>(v) == INT_MIN) throw std::runtime_error("Integer overflow in unary '-' (integers are 32-bit)");
                return -std::get<int>(v);
            }
            if (std::holds_alternative<double>(v)) return -std::get<double>(v);
            throw std::runtime_error("Unary '-' requires a numeric operand");
        case UnaryOp::TILDE: {
            if (!std::holds_alternative<int>(v))
                throw std::runtime_error("Bitwise '~' requires an integer");
            return ~std::get<int>(v);
        }
        case UnaryOp::BANG:
            return !isTruthy(v);
        default:
            break;   // ++/-- handled at the top by evaluateIncDec
    }
    throw std::runtime_error("Unknown unary operator");
}

Value Interpreter::evaluateIncDec(const UnaryOpExpr& expr) {
    const bool inc  = expr.op == UnaryOp::PRE_INC  || expr.op == UnaryOp::POST_INC;
    const bool post = expr.op == UnaryOp::POST_INC || expr.op == UnaryOp::POST_DEC;
    auto step = [&](const Value& old) -> Value {
        if (std::holds_alternative<int>(old)) {
            int n = std::get<int>(old), res;
            if (inc ? __builtin_add_overflow(n, 1, &res) : __builtin_sub_overflow(n, 1, &res))
                throw std::runtime_error("Integer overflow in ++/-- (integers are 32-bit)");
            return res;
        }
        if (std::holds_alternative<double>(old)) { double d = std::get<double>(old); return inc ? d + 1.0 : d - 1.0; }
        throw std::runtime_error("++/-- requires a number");
    };
    const Expr* target = expr.operand.get();

    if (auto* var = dynamic_cast<const VariableExpr*>(target)) {
        Value* slot = findVariable(var->name);
        if (!slot) throw std::runtime_error("Undefined variable for ++/--: " + var->name);
        Value old = *slot;
        Value nv = step(old);
        trackCascadeWrite(var->name, old);
        *slot = nv;
        return post ? old : nv;
    }
    if (auto* mem = dynamic_cast<const MemberAccessExpr*>(target)) {
        Value obj = evaluate(*mem->object);
        if (std::holds_alternative<std::shared_ptr<ClassInstance>>(obj)) {
            auto inst = std::get<std::shared_ptr<ClassInstance>>(obj);
            auto it = inst->fields.find(mem->member);
            if (it == inst->fields.end())
                throw std::runtime_error("Field '" + mem->member + "' not found for ++/--");
            Value old = it->second;
            Value nv = step(old);
            trackCascadeInstance(inst);
            inst->fields[mem->member] = nv;
            return post ? old : nv;
        }
        if (std::holds_alternative<std::shared_ptr<Class>>(obj)) {
            auto cls = std::get<std::shared_ptr<Class>>(obj);
            std::string key;
            Value* slot = findStaticSlot(cls, mem->member, &key);
            if (!slot) throw std::runtime_error("Class '" + cls->name + "' has no static field '" + mem->member + "'");
            Value old = *slot;
            Value nv = step(old);
            trackCascadeWrite(key, old);
            *slot = nv;
            return post ? old : nv;
        }
        throw std::runtime_error("++/-- on a field needs a class instance");
    }
    if (auto* ix = dynamic_cast<const IndexExpr*>(target)) {
        Value obj = evaluate(*ix->object);
        Value iv = evaluate(*ix->index);
        if (std::holds_alternative<std::shared_ptr<ValueDict>>(obj)) {
            auto dict = std::get<std::shared_ptr<ValueDict>>(obj);
            std::string key = dictKey(iv);
            auto it = dict->entries.find(key);
            if (it == dict->entries.end())
                throw std::runtime_error("Key '" + key + "' not found for ++/--");
            Value old = it->second;
            Value nv = step(old);
            trackCascadeDict(dict);
            dict->set(key, nv);
            return post ? old : nv;
        }
        if (std::holds_alternative<std::shared_ptr<ValueArray>>(obj)) {
            auto arr = std::get<std::shared_ptr<ValueArray>>(obj);
            if (!std::holds_alternative<int>(iv))
                throw std::runtime_error("Array index must be an integer");
            int idx = std::get<int>(iv);
            if (idx < 0 || idx >= static_cast<int>(arr->elements.size()))
                throw std::runtime_error("Array index out of range: " + std::to_string(idx));
            Value old = arr->elements[idx];
            Value nv = step(old);
            trackCascadeArray(arr);
            arr->elements[idx] = nv;
            return post ? old : nv;
        }
        throw std::runtime_error("++/-- on arr[i] needs an array or dict");
    }
    throw std::runtime_error("++/-- needs a variable, obj.field or arr[i]");
}

Value Interpreter::evaluateTernaryExpr(const TernaryExpr& expr) {
    if (isTruthy(evaluate(*expr.condition)))
        return evaluate(*expr.thenExpr);
    return evaluate(*expr.elseExpr);
}

Value Interpreter::evaluateDictLiteral(const DictLiteral& expr) {
    auto dict = std::make_shared<ValueDict>();
    for (auto& p : expr.pairs) {
        Value k = evaluate(*p.first);
        Value v = evaluate(*p.second);
        std::string key;
        if (std::holds_alternative<std::string>(k))
            key = std::get<std::string>(k);
        else
            key = valueToString(k);
        dict->set(key, v);
    }
    return dict;
}

Value Interpreter::evaluateArrayLiteral(const ArrayLiteral& expr) {
    auto arr = std::make_shared<ValueArray>();
    for (const auto& elem : expr.elements)
        arr->elements.push_back(evaluate(*elem));
    return arr;
}

double Interpreter::toNumeric(const Value& value) {
    if (std::holds_alternative<int>(value))    return std::get<int>(value);
    if (std::holds_alternative<double>(value)) return std::get<double>(value);
    throw std::runtime_error("Numeric value expected");
}

Value Interpreter::evaluateBinaryOp(const BinaryOpExpr& expr) {
    // Short-circuit and / or
    if (expr.op == BinaryOp::AND) {
        Value leftVal = evaluate(*expr.left);
        if (!isTruthy(leftVal)) return false;
        return isTruthy(evaluate(*expr.right));
    }
    if (expr.op == BinaryOp::OR) {
        Value leftVal = evaluate(*expr.left);
        if (isTruthy(leftVal)) return true;
        return isTruthy(evaluate(*expr.right));
    }

    Value leftVal = evaluate(*expr.left);
    Value rightVal = evaluate(*expr.right);

    return applyBinaryOp(expr.op, leftVal, rightVal);
}

// The operation itself, shared by binary expressions and compound assignment (+= -= ...).
Value Interpreter::applyBinaryOp(BinaryOp op, const Value& leftVal, const Value& rightVal) {
    // Operator overloading on class instances
    if (std::holds_alternative<std::shared_ptr<ClassInstance>>(leftVal)) {
        auto inst = std::get<std::shared_ptr<ClassInstance>>(leftVal);
        const char* methodName = nullptr;
        switch (op) {
            case BinaryOp::PLUS: methodName = "__add__"; break;
            case BinaryOp::MINUS: methodName = "__sub__"; break;
            case BinaryOp::STAR: methodName = "__mul__"; break;
            case BinaryOp::SLASH: methodName = "__div__"; break;
            case BinaryOp::INT_DIV: methodName = "__idiv__"; break;
            case BinaryOp::PERCENT: methodName = "__mod__"; break;
            case BinaryOp::EQUAL_EQUAL: methodName = "__eq__"; break;
            case BinaryOp::BANG_EQUAL: methodName = "__ne__"; break;
            case BinaryOp::LESS: methodName = "__lt__"; break;
            case BinaryOp::LESS_EQUAL: methodName = "__le__"; break;
            case BinaryOp::GREATER: methodName = "__gt__"; break;
            case BinaryOp::GREATER_EQUAL: methodName = "__ge__"; break;
            default: break;
        }
        if (methodName) {
            auto mit = inst->klass->methods.find(methodName);
            if (mit != inst->klass->methods.end()) {
                FnStmt* def = mit->second;
                FrameScope scope(*this);
                m_envStack.back()["self"] = inst;
                if (!def->params.empty())
                    m_envStack.back()[def->params[0]] = rightVal;
                try {
                    executeBlock(*def->body);
                    return Value(std::string(""));
                } catch (const ReturnException& ret) {
                    return ret.value;
                }
            }
        }
    }

    switch (op) {
        case BinaryOp::EQUAL_EQUAL:
            return valuesEqual(leftVal, rightVal);
        case BinaryOp::BANG_EQUAL:
            return !valuesEqual(leftVal, rightVal);
        case BinaryOp::SPACESHIP: {
            if (std::holds_alternative<std::string>(leftVal) && std::holds_alternative<std::string>(rightVal)) {
                int c = std::get<std::string>(leftVal).compare(std::get<std::string>(rightVal));
                return c < 0 ? -1 : (c > 0 ? 1 : 0);
            }
            double l = toNumeric(leftVal), r = toNumeric(rightVal);
            if (l < r) return -1;
            if (l > r) return 1;
            return 0;
        }
        case BinaryOp::GREATER:
        case BinaryOp::GREATER_EQUAL:
        case BinaryOp::LESS:
        case BinaryOp::LESS_EQUAL: {
            if (std::holds_alternative<std::string>(leftVal) && std::holds_alternative<std::string>(rightVal)) {
                // strings compare lexicographically (byte order), e.g. "apple" < "banana", "a" <= "z"
                int c = std::get<std::string>(leftVal).compare(std::get<std::string>(rightVal));
                switch (op) {
                    case BinaryOp::GREATER:       return c > 0;
                    case BinaryOp::GREATER_EQUAL: return c >= 0;
                    case BinaryOp::LESS:          return c < 0;
                    case BinaryOp::LESS_EQUAL:    return c <= 0;
                    default: break;
                }
            }
            double l = toNumeric(leftVal), r = toNumeric(rightVal);
            switch (op) {
                case BinaryOp::GREATER:       return l > r;
                case BinaryOp::GREATER_EQUAL: return l >= r;
                case BinaryOp::LESS:          return l < r;
                case BinaryOp::LESS_EQUAL:    return l <= r;
                default: break;
            }
        }
        default: break;
    }

    // Array concatenation: arr1 + arr2 builds a new array with arr2's
    // elements appended after arr1's (e.g. self.employees + [employee]).
    if (op == BinaryOp::PLUS &&
        std::holds_alternative<std::shared_ptr<ValueArray>>(leftVal) &&
        std::holds_alternative<std::shared_ptr<ValueArray>>(rightVal)) {
        auto result = std::make_shared<ValueArray>();
        const auto& leftElems = std::get<std::shared_ptr<ValueArray>>(leftVal)->elements;
        const auto& rightElems = std::get<std::shared_ptr<ValueArray>>(rightVal)->elements;
        result->elements.reserve(leftElems.size() + rightElems.size());
        result->elements.insert(result->elements.end(), leftElems.begin(), leftElems.end());
        result->elements.insert(result->elements.end(), rightElems.begin(), rightElems.end());
        return result;
    }

    // String concatenation: "a" + "b" -> "ab". Also allow a string on either
    // side combined with a number, so f-string-free concatenation like
    // "Total: " + total also works.
    if (op == BinaryOp::PLUS &&
        (std::holds_alternative<std::string>(leftVal) || std::holds_alternative<std::string>(rightVal)) &&
        !std::holds_alternative<std::shared_ptr<ValueArray>>(leftVal) &&
        !std::holds_alternative<std::shared_ptr<ValueArray>>(rightVal)) {
        return valueToString(leftVal) + valueToString(rightVal);
    }

    // Arithmetic
    bool leftInt = std::holds_alternative<int>(leftVal);
    bool rightInt = std::holds_alternative<int>(rightVal);
    bool leftDouble = std::holds_alternative<double>(leftVal);
    bool rightDouble = std::holds_alternative<double>(rightVal);

    if (!(leftInt || leftDouble) || !(rightInt || rightDouble))
        throw std::runtime_error("Arithmetic requires numeric operands");

    double l = toNumeric(leftVal), r = toNumeric(rightVal);

    switch (op) {
        // integers are 32-bit: overflow is an error (it used to wrap silently / be undefined)
        case BinaryOp::PLUS:
            if (leftInt && rightInt) {
                int res;
                if (__builtin_add_overflow(std::get<int>(leftVal), std::get<int>(rightVal), &res))
                    throw std::runtime_error("Integer overflow in '+' (integers are 32-bit)");
                return res;
            }
            else return l + r;
        case BinaryOp::MINUS:
            if (leftInt && rightInt) {
                int res;
                if (__builtin_sub_overflow(std::get<int>(leftVal), std::get<int>(rightVal), &res))
                    throw std::runtime_error("Integer overflow in '-' (integers are 32-bit)");
                return res;
            }
            else return l - r;
        case BinaryOp::STAR:
            if (leftInt && rightInt) {
                int res;
                if (__builtin_mul_overflow(std::get<int>(leftVal), std::get<int>(rightVal), &res))
                    throw std::runtime_error("Integer overflow in '*' (integers are 32-bit)");
                return res;
            }
            else return l * r;
        case BinaryOp::SLASH:
            if (r == 0) throw std::runtime_error("Division by zero");
            return l / r;
        case BinaryOp::INT_DIV:                    // a // b : floor division
            if (r == 0) throw std::runtime_error("Division by zero");
            if (leftInt && rightInt) {
                int a = std::get<int>(leftVal), b = std::get<int>(rightVal);
                if (a == INT_MIN && b == -1) throw std::runtime_error("Integer overflow in '//' (integers are 32-bit)");
                int q = a / b;
                if ((a % b != 0) && ((a < 0) != (b < 0))) --q;      // round toward -infinity
                return q;
            }
            return std::floor(l / r);
        case BinaryOp::PERCENT:
            if (leftInt && rightInt) {
                int ri = std::get<int>(rightVal);
                if (ri == 0) throw std::runtime_error("Modulo by zero");
                if (ri == -1) return 0;            // INT_MIN % -1 is undefined behaviour in C++
                return std::get<int>(leftVal) % ri;
            } else throw std::runtime_error("Modulus (%) requires integer operands");
        case BinaryOp::BIT_AND:
        case BinaryOp::BIT_OR:
        case BinaryOp::BIT_XOR:
        case BinaryOp::SHL:
        case BinaryOp::SHR: {
            if (!leftInt || !rightInt)
                throw std::runtime_error("Bitwise operators require integer operands");
            int li = std::get<int>(leftVal), ri = std::get<int>(rightVal);
            switch (op) {
                case BinaryOp::BIT_AND: return li & ri;
                case BinaryOp::BIT_OR:  return li | ri;
                case BinaryOp::BIT_XOR: return li ^ ri;
                case BinaryOp::SHL:
                    if (ri < 0 || ri > 31) throw std::runtime_error("Shift count must be between 0 and 31");
                    return static_cast<int>(static_cast<unsigned int>(li) << ri);
                case BinaryOp::SHR:
                    if (ri < 0 || ri > 31) throw std::runtime_error("Shift count must be between 0 and 31");
                    return li >> ri;
                default: break;
            }
        }
        default:
            throw std::runtime_error("Unknown binary operator");
    }
}

bool Interpreter::valuesEqual(const Value& a, const Value& b) const {
    bool aNum = std::holds_alternative<int>(a) || std::holds_alternative<double>(a);
    bool bNum = std::holds_alternative<int>(b) || std::holds_alternative<double>(b);

    // Numbers compare by numeric value regardless of int vs double (e.g. 9 == 9.0).
    if (aNum && bNum) return toNumeric(a) == toNumeric(b);

    // Different underlying types (and not both numeric) are never equal.
    if (a.index() != b.index()) return false;

    // Arrays behave as value types: compare element-by-element.
    if (std::holds_alternative<std::shared_ptr<ValueArray>>(a)) {
        auto arrA = std::get<std::shared_ptr<ValueArray>>(a);
        auto arrB = std::get<std::shared_ptr<ValueArray>>(b);
        if (arrA->elements.size() != arrB->elements.size()) return false;
        for (size_t i = 0; i < arrA->elements.size(); ++i)
            if (!valuesEqual(arrA->elements[i], arrB->elements[i])) return false;
        return true;
    }

    // Everything else (string/int/double/bool compare by value; class instances,
    // classes, and functions compare by identity via shared_ptr's operator==,
    // so two distinct instances are correctly NOT equal).
    return a == b;
}

std::string Interpreter::valueToString(const Value& value) const {
    if (std::holds_alternative<std::string>(value))
        return std::get<std::string>(value);
    if (std::holds_alternative<int>(value))
        return std::to_string(std::get<int>(value));
    if (std::holds_alternative<double>(value)) {
        std::string s = std::to_string(std::get<double>(value));
        s.erase(s.find_last_not_of('0') + 1, std::string::npos);
        if (s.back() == '.') s.pop_back();
        return s;
    }
    if (std::holds_alternative<bool>(value))
        return std::get<bool>(value) ? "true" : "false";
    if (std::holds_alternative<std::shared_ptr<ValueArray>>(value)) {
        auto arr = std::get<std::shared_ptr<ValueArray>>(value);
        std::ostringstream oss; oss << "[";
        for (size_t i = 0; i < arr->elements.size(); ++i) {
            if (i > 0) oss << ", ";
            oss << valueToString(arr->elements[i]);
        }
        oss << "]";
        return oss.str();
    }
    if (std::holds_alternative<NullType>(value))
        return "null";          // `none` is null too
    if (std::holds_alternative<std::shared_ptr<ValueDict>>(value)) {
        auto d = std::get<std::shared_ptr<ValueDict>>(value);
        auto tag = d->entries.find("__tag");
        if (tag != d->entries.end() && std::holds_alternative<std::string>(tag->second)) {
            const std::string& t = std::get<std::string>(tag->second);
            if (t == "some" && d->entries.count("value"))
                return "some(" + valueToString(d->entries.at("value")) + ")";
            if (t == "either" && d->entries.count("left") && d->entries.count("right"))
                return "either(" + valueToString(d->entries.at("left")) + ", " + valueToString(d->entries.at("right")) + ")";
        }
        std::ostringstream oss; oss << "{";
        for (size_t i = 0; i < d->order.size(); ++i) {
            if (i > 0) oss << ", ";
            oss << d->order[i] << ": " << valueToString(d->entries.at(d->order[i]));
        }
        oss << "}";
        return oss.str();
    }
    if (std::holds_alternative<std::shared_ptr<ClassInstance>>(value))
        return "<instance>";
    if (std::holds_alternative<std::shared_ptr<Class>>(value))
        return "<class " + std::get<std::shared_ptr<Class>>(value)->name + ">";
    if (std::holds_alternative<std::shared_ptr<Function>>(value))
        return "<function>";
    if (std::holds_alternative<std::shared_ptr<Module>>(value))
        return "<module " + std::get<std::shared_ptr<Module>>(value)->name + ">";
    if (std::holds_alternative<std::shared_ptr<NativeFunction>>(value))
        return "<native function " + std::get<std::shared_ptr<NativeFunction>>(value)->name + ">";
    return "???";
}


void Interpreter::executeEnumStmt(const EnumStmt& stmt) {
    // Create a module-like object holding the enum members as integer constants
    auto mod = std::make_shared<Module>();
    mod->name = stmt.name;
    for (const auto& m : stmt.members)
        mod->members[m.first] = m.second;
    m_envStack.back()[stmt.name] = mod;
}

void Interpreter::executeStructStmt(const StructStmt& stmt) {
    // Structs are sugar for a class with only an init that sets fields
    auto cls = std::make_shared<Class>();
    cls->name = stmt.name;
    // store field list in a special static for construction
    // We create a synthetic init later when called
    m_structFields[stmt.name] = stmt.fields;
    m_envStack.back()[stmt.name] = cls;
}

void Interpreter::executeNamespaceStmt(const NamespaceStmt& stmt) {
    auto mod = std::make_shared<Module>();
    mod->name = stmt.name;
    // Run body in a temporary env, then harvest top-level names into the module
    {
        FrameScope scope(*this, false);   // popped even if the body throws
        for (const auto& s : stmt.body)
            execute(*s);
        // harvest
        for (auto& kv : m_envStack.back())
            mod->members[kv.first] = kv.second;
    }
    for (auto& kv : mod->members)             // let each function resolve bare names inside its namespace
        if (std::holds_alternative<std::shared_ptr<Function>>(kv.second))
            std::get<std::shared_ptr<Function>>(kv.second)->module = mod;
    m_envStack.back()[stmt.name] = mod;
}

void Interpreter::executeUsingStmt(const UsingStmt& stmt) {
    Value* target = findVariable(stmt.target);
    if (!target)
        throw std::runtime_error("using: unknown target '" + stmt.target + "'");
    m_envStack.back()[stmt.alias] = *target;
}

void Interpreter::executeYieldStmt(const YieldStmt& stmt) {
    Value v = stmt.value ? evaluate(*stmt.value) : Value(std::string(""));
    if (m_curCollect) {                         // running under `for x in gen()`: keep going
        if (m_curCollect->size() >= 1000000)
            throw std::runtime_error("generator produced more than 1000000 values; use a bounded loop");
        m_curCollect->push_back(std::move(v));
        return;
    }
    throw YieldException(std::move(v));         // plain call: stop at the first yield
}


void Interpreter::executeWithStmt(const WithStmt& stmt) {
    Value res = evaluate(*stmt.resource);
    FrameScope scope(*this, false);   // popped on every exit path
    m_envStack.back()[stmt.name] = res;
    try {
        executeBlock(*stmt.body);
    } catch (...) {
        tryCloseResource(res);
        throw;
    }
    tryCloseResource(res);
}

void Interpreter::tryCloseResource(Value& res) {
    if (!std::holds_alternative<std::shared_ptr<ClassInstance>>(res)) return;
    auto inst = std::get<std::shared_ptr<ClassInstance>>(res);
    auto it = inst->klass->methods.find("close");
    if (it == inst->klass->methods.end()) return;
    FrameScope scope(*this);
    m_envStack.back()["self"] = inst;
    try {
        executeBlock(*it->second->body);
    } catch (const ReturnException&) {}
}

void Interpreter::executeDeferStmt(const DeferStmt& stmt) {
    m_deferStack.push_back(const_cast<Stmt*>(stmt.body.get()));
}

void Interpreter::executeUnpackStmt(const UnpackStmt& stmt) {
    Value v = evaluate(*stmt.value);
    if (std::holds_alternative<std::shared_ptr<ValueArray>>(v)) {
        auto arr = std::get<std::shared_ptr<ValueArray>>(v);
        for (size_t i = 0; i < stmt.names.size(); ++i) {
            Value elem = (i < arr->elements.size()) ? arr->elements[i] : Value(NullType{});
            if (Value* existing = findVariable(stmt.names[i]))
                *existing = elem;
            else
                m_envStack.back()[stmt.names[i]] = elem;
        }
        return;
    }
    if (std::holds_alternative<std::shared_ptr<ClassInstance>>(v)) {
        auto inst = std::get<std::shared_ptr<ClassInstance>>(v);
        size_t i = 0;
        for (const auto& name : stmt.names) {
            auto fit = inst->fields.find(name);
            if (fit != inst->fields.end())
                m_envStack.back()[name] = fit->second;
            else
                m_envStack.back()[name] = NullType{};
            ++i;
        }
        return;
    }
    throw std::runtime_error("unpack requires an array or instance");
}

Value Interpreter::evaluateSliceExpr(const SliceExpr& expr) {
    Value obj = evaluate(*expr.object);
    int start = 0, end = 0;
    if (std::holds_alternative<std::shared_ptr<ValueArray>>(obj)) {
        auto arr = std::get<std::shared_ptr<ValueArray>>(obj);
        end = static_cast<int>(arr->elements.size());
        if (expr.start) start = static_cast<int>(toNumeric(evaluate(*expr.start)));
        if (expr.end) end = static_cast<int>(toNumeric(evaluate(*expr.end)));
        if (start < 0) start = 0;
        if (end > static_cast<int>(arr->elements.size())) end = static_cast<int>(arr->elements.size());
        if (start > end) start = end;
        auto out = std::make_shared<ValueArray>();
        for (int i = start; i < end; ++i)
            out->elements.push_back(arr->elements[i]);
        return out;
    }
    if (std::holds_alternative<std::string>(obj)) {
        const std::string& s = std::get<std::string>(obj);
        end = static_cast<int>(s.size());
        if (expr.start) start = static_cast<int>(toNumeric(evaluate(*expr.start)));
        if (expr.end) end = static_cast<int>(toNumeric(evaluate(*expr.end)));
        if (start < 0) start = 0;
        if (end > static_cast<int>(s.size())) end = static_cast<int>(s.size());
        if (start > end) start = end;
        return s.substr(static_cast<size_t>(start), static_cast<size_t>(end - start));
    }
    throw std::runtime_error("slice only supports arrays and strings");
}

Value Interpreter::evaluateLambdaExpr(const LambdaExpr& expr) {
    // The function object is built ONCE per lambda expression and cached on the AST node.
    // (Before, the body was moved out on every evaluation, so evaluating the same lambda a
    // second time -- e.g. a function that returns a lambda, called twice -- gave an empty body.)
    if (!expr.cachedFn) {
        auto heapFn = std::make_unique<FnStmt>(
            "<lambda>",
            expr.params,
            std::make_unique<BlockStmt>(),
            std::vector<std::unique_ptr<Expr>>{},
            false, false, false);
        auto* srcBody = const_cast<BlockStmt*>(expr.body.get());
        for (auto& s : srcBody->statements)
            heapFn->body->statements.push_back(std::move(s));
        srcBody->statements.clear();
        heapFn->defaultValues = std::move(const_cast<LambdaExpr&>(expr).defaultValues);   // lambdas keep their defaults too
        expr.cachedFn = heapFn.get();
        m_heapFns.push_back(std::move(heapFn));
    }
    auto func = std::make_shared<Function>();
    func->def = expr.cachedFn;
    if (m_frameBase > 0) {                     // created inside a function: capture its variables
        auto cap = std::make_shared<std::unordered_map<std::string, Value>>();
        for (size_t i = m_frameBase; i < m_envStack.size(); ++i)
            for (const auto& kv : m_envStack[i]) (*cap)[kv.first] = kv.second;
        func->captured = cap;
    }
    return func;
}


Value Interpreter::evaluateSomeExpr(const SomeExpr& expr) {
    // Represent some(x) as a single-element array tagged conceptually, or a dict
    auto d = std::make_shared<ValueDict>();
    d->set("__tag", std::string("some"));
    d->set("value", evaluate(*expr.value));
    return d;
}

Value Interpreter::evaluateEitherExpr(const EitherExpr& expr) {
    auto d = std::make_shared<ValueDict>();
    d->set("__tag", std::string("either"));
    d->set("left", evaluate(*expr.left));
    d->set("right", evaluate(*expr.right));
    return d;
}

Value Interpreter::evaluateMoveExpr(const MoveExpr& expr) {
    // Soft move: evaluate and if variable, clear it
    if (auto* var = dynamic_cast<const VariableExpr*>(expr.operand.get())) {
        Value* slot = findVariable(var->name);
        if (!slot) throw std::runtime_error("move: undefined variable '" + var->name + "'");
        Value v = *slot;
        *slot = NullType{};
        return v;
    }
    return evaluate(*expr.operand);
}

Value Interpreter::evaluateFoldBuiltin(const CallExpr& expr) {
    // fold(arr, init, fn)
    if (expr.arguments.size() != 3)
        throw std::runtime_error("fold(arr, init, fn) expects 3 arguments");
    Value arrV = evaluate(*expr.arguments[0]);
    Value acc = evaluate(*expr.arguments[1]);
    Value fnV = evaluate(*expr.arguments[2]);
    if (!std::holds_alternative<std::shared_ptr<ValueArray>>(arrV))
        throw std::runtime_error("fold: first argument must be an array");
    if (!std::holds_alternative<std::shared_ptr<Function>>(fnV))
        throw std::runtime_error("fold: third argument must be a function");
    auto arr = std::get<std::shared_ptr<ValueArray>>(arrV);
    auto func = std::get<std::shared_ptr<Function>>(fnV);
    for (const auto& elem : arr->elements) {
        FrameScope scope(*this, false);
        if (func->captured)
            for (const auto& kv : *func->captured) m_envStack.back()[kv.first] = kv.second;
        if (func->def->params.size() >= 1)
            m_envStack.back()[func->def->params[0]] = acc;
        if (func->def->params.size() >= 2)
            m_envStack.back()[func->def->params[1]] = elem;
        try {
            executeBlock(*func->def->body);
        } catch (const ReturnException& ret) {
            acc = ret.value;
        }
    }
    return acc;
}

Value Interpreter::evaluateIsSomeBuiltin(const CallExpr& expr) {
    if (expr.arguments.size() != 1)
        throw std::runtime_error("is_some(x) expects 1 argument");
    Value v = evaluate(*expr.arguments[0]);
    if (std::holds_alternative<std::shared_ptr<ValueDict>>(v)) {
        auto d = std::get<std::shared_ptr<ValueDict>>(v);
        auto it = d->entries.find("__tag");
        if (it != d->entries.end() && std::holds_alternative<std::string>(it->second)
            && std::get<std::string>(it->second) == "some")
            return true;
    }
    return false;
}

Value Interpreter::evaluateUnwrapBuiltin(const CallExpr& expr) {
    if (expr.arguments.size() != 1)
        throw std::runtime_error("unwrap(x) expects 1 argument");
    Value v = evaluate(*expr.arguments[0]);
    if (std::holds_alternative<std::shared_ptr<ValueDict>>(v)) {
        auto d = std::get<std::shared_ptr<ValueDict>>(v);
        auto it = d->entries.find("value");
        if (it != d->entries.end()) return it->second;
    }
    throw std::runtime_error("unwrap: not a some(...) value");
}


void Interpreter::trackCascadeWrite(const std::string& name, const Value& oldVal) {
    if (m_cascadeStack.empty()) return;
    auto& frame = m_cascadeStack.back();
    if (!frame.originals.count(name))
        frame.originals[name] = oldVal;
}

void Interpreter::trackCascadeInstance(const std::shared_ptr<ClassInstance>& inst) {
    if (m_cascadeStack.empty() || !inst) return;
    auto& frame = m_cascadeStack.back();
    for (const auto& s : frame.instances)
        if (s.instance == inst) return;  // already snapshotted once
    if (frame.instances.size() + frame.arrays.size() >= CascadeFrame::kMaxTrackedObjects)
        throw std::runtime_error(
            "cascade: too many distinct objects mutated (>" +
            std::to_string(CascadeFrame::kMaxTrackedObjects) +
            "); use 'cascade unsafe' or commit more often");
    CascadeInstanceSnap snap;
    snap.instance = inst;
    snap.fields = inst->fields;  // copy entire field map (values share nested ptrs; restore replaces map)
    frame.instances.push_back(std::move(snap));
}

void Interpreter::trackCascadeArray(const std::shared_ptr<ValueArray>& arr) {
    if (m_cascadeStack.empty() || !arr) return;
    auto& frame = m_cascadeStack.back();
    for (const auto& s : frame.arrays)
        if (s.array == arr) return;
    if (frame.instances.size() + frame.arrays.size() >= CascadeFrame::kMaxTrackedObjects)
        throw std::runtime_error(
            "cascade: too many distinct objects mutated (>" +
            std::to_string(CascadeFrame::kMaxTrackedObjects) +
            "); use 'cascade unsafe' or commit more often");
    CascadeArraySnap snap;
    snap.array = arr;
    snap.elements = arr->elements;
    frame.arrays.push_back(std::move(snap));
}

void Interpreter::trackCascadeDict(const std::shared_ptr<ValueDict>& d) {
    if (m_cascadeStack.empty() || !d) return;
    auto& frame = m_cascadeStack.back();
    for (const auto& s : frame.dicts)
        if (s.dict == d) return;
    if (frame.instances.size() + frame.arrays.size() + frame.dicts.size() >= CascadeFrame::kMaxTrackedObjects)
        throw std::runtime_error(
            "cascade: too many distinct objects mutated (>" +
            std::to_string(CascadeFrame::kMaxTrackedObjects) +
            "); use 'cascade unsafe' or commit more often");
    CascadeDictSnap snap;
    snap.dict = d;
    snap.entries = d->entries;
    snap.order = d->order;
    frame.dicts.push_back(std::move(snap));
}

std::string Interpreter::dictKey(const Value& idx) {
    if (std::holds_alternative<std::string>(idx)) return std::get<std::string>(idx);
    return valueToString(idx);
}

// Static fields live as variables named "Class.field"; walk up the parent chain.
Value* Interpreter::findStaticSlot(const std::shared_ptr<Class>& cls, const std::string& member, std::string* keyOut) {
    std::shared_ptr<Class> c = cls;
    for (int depth = 0; c && depth < 64; ++depth) {
        std::string key = c->name + "." + member;
        if (Value* v = findVariable(key)) {
            if (keyOut) *keyOut = key;
            return v;
        }
        if (c->parent.empty()) break;
        auto it = m_classes.find(c->parent);
        if (it == m_classes.end()) break;
        c = it->second;
    }
    return nullptr;
}

std::shared_ptr<ValueArray> Interpreter::deepCopyArray(const std::shared_ptr<ValueArray>& src) {
    auto out = std::make_shared<ValueArray>();
    out->elements.reserve(src->elements.size());
    for (const auto& e : src->elements)
        out->elements.push_back(deepCopyValue(e));
    return out;
}

std::shared_ptr<ClassInstance> Interpreter::deepCopyInstance(const std::shared_ptr<ClassInstance>& src) {
    auto out = std::make_shared<ClassInstance>();
    out->klass = src->klass;
    for (const auto& kv : src->fields)
        out->fields[kv.first] = deepCopyValue(kv.second);
    return out;
}

Value Interpreter::deepCopyValue(const Value& v) {
    if (std::holds_alternative<std::shared_ptr<ValueArray>>(v))
        return deepCopyArray(std::get<std::shared_ptr<ValueArray>>(v));
    if (std::holds_alternative<std::shared_ptr<ClassInstance>>(v))
        return deepCopyInstance(std::get<std::shared_ptr<ClassInstance>>(v));
    if (std::holds_alternative<std::shared_ptr<ValueDict>>(v)) {
        auto src = std::get<std::shared_ptr<ValueDict>>(v);
        auto out = std::make_shared<ValueDict>();
        for (const auto& k : src->order)
            out->set(k, deepCopyValue(src->entries.at(k)));
        return out;
    }
    return v;  // primitives, functions, modules: shared by design
}

void Interpreter::restoreCascadeFrame(CascadeFrame& frame) {
    for (auto& kv : frame.originals) {
        if (std::holds_alternative<NullType>(kv.second)) {
            for (auto it = m_envStack.rbegin(); it != m_envStack.rend(); ++it) {
                auto found = it->find(kv.first);
                if (found != it->end()) { it->erase(found); break; }
            }
        } else {
            if (Value* slot = findVariable(kv.first))
                *slot = kv.second;
            else
                m_envStack.back()[kv.first] = kv.second;
        }
    }
    for (auto it = frame.instances.rbegin(); it != frame.instances.rend(); ++it) {
        if (it->instance)
            it->instance->fields = it->fields;
    }
    for (auto it = frame.arrays.rbegin(); it != frame.arrays.rend(); ++it) {
        if (it->array)
            it->array->elements = it->elements;
    }
    for (auto it = frame.dicts.rbegin(); it != frame.dicts.rend(); ++it) {
        if (it->dict) {
            it->dict->entries = it->entries;
            it->dict->order = it->order;
        }
    }
}

// Pops the innermost cascade frame. Its snapshots are handed to the parent frame (unless the
// parent already has its own, older one), so an OUTER cascade that fails later still rolls
// back what an inner cascade that "succeeded" had changed.
void Interpreter::popCascadeFrame() {
    CascadeFrame f = std::move(m_cascadeStack.back());
    m_cascadeStack.pop_back();
    if (m_cascadeStack.empty()) return;
    CascadeFrame& parent = m_cascadeStack.back();
    for (auto& kv : f.originals)
        parent.originals.emplace(kv.first, kv.second);          // emplace keeps the parent's older value
    for (auto& s : f.instances) {
        bool dup = false;
        for (auto& p : parent.instances) if (p.instance == s.instance) { dup = true; break; }
        if (!dup) parent.instances.push_back(std::move(s));
    }
    for (auto& s : f.arrays) {
        bool dup = false;
        for (auto& p : parent.arrays) if (p.array == s.array) { dup = true; break; }
        if (!dup) parent.arrays.push_back(std::move(s));
    }
    for (auto& s : f.dicts) {
        bool dup = false;
        for (auto& p : parent.dicts) if (p.dict == s.dict) { dup = true; break; }
        if (!dup) parent.dicts.push_back(std::move(s));
    }
}

void Interpreter::executeCascadeStmt(const CascadeStmt& stmt) {
    CascadeFrame frame;
    frame.retroPtr = stmt.retro.get();
    frame.isUnsafe = stmt.isUnsafe;
    m_cascadeStack.push_back(std::move(frame));
    const size_t myDepth = m_cascadeStack.size();

    try {
        for (const auto& s : stmt.body)
            execute(*s);
    } catch (const ReturnException&) {
        // rtn / sloop / yield are control flow, not errors: keep the changes and let it pass
        // (it used to be treated as an error: retro ran and everything was rolled back).
        popCascadeFrame();
        throw;
    } catch (const SloopException&) {
        popCascadeFrame();
        throw;
    } catch (const YieldException&) {
        popCascadeFrame();
        throw;
    } catch (const std::exception& e) {
        while (m_cascadeStack.size() > myDepth) m_cascadeStack.pop_back();   // defensive
        CascadeFrame& top = m_cascadeStack.back();
        bool handled = false;
        if (top.retroPtr) {
            const auto& names = top.retroPtr->errorNames;
            std::string msg = e.what();
            if (names.empty()) handled = true;
            else {
                for (const auto& n : names)
                    if (msg.find(n) != std::string::npos) { handled = true; break; }
            }
        }
        if (handled && top.retroPtr) {
            restoreCascadeFrame(top);
            try {
                executeBlock(*top.retroPtr->body);
            } catch (...) {
                popCascadeFrame();
                throw;
            }
            popCascadeFrame();
            return;
        }
        popCascadeFrame();
        throw;
    } catch (...) {
        popCascadeFrame();
        throw;
    }
    popCascadeFrame();
}

void Interpreter::executeCommitStmt(const CommitStmt&) {
    if (m_cascadeStack.empty())
        throw std::runtime_error("commit: not inside a cascade block");
    auto& frame = m_cascadeStack.back();
    frame.originals.clear();
    frame.instances.clear();
    frame.arrays.clear();
    frame.dicts.clear();
}

bool Interpreter::isTruthy(const Value& value) const {
    if (std::holds_alternative<bool>(value))
        return std::get<bool>(value);
    if (std::holds_alternative<int>(value))
        return std::get<int>(value) != 0;
    if (std::holds_alternative<double>(value))
        return std::get<double>(value) != 0.0;
    if (std::holds_alternative<std::string>(value))
        return !std::get<std::string>(value).empty();
    if (std::holds_alternative<std::shared_ptr<ValueArray>>(value))
        return !std::get<std::shared_ptr<ValueArray>>(value)->elements.empty();
    if (std::holds_alternative<NullType>(value))
        return false;
    if (std::holds_alternative<std::shared_ptr<ValueDict>>(value))
        return !std::get<std::shared_ptr<ValueDict>>(value)->entries.empty();
    if (std::holds_alternative<std::shared_ptr<ClassInstance>>(value))
        return true;
    if (std::holds_alternative<std::shared_ptr<Class>>(value))
        return true;
    if (std::holds_alternative<std::shared_ptr<Function>>(value))
        return true;
    if (std::holds_alternative<std::shared_ptr<Module>>(value))
        return true;
    if (std::holds_alternative<std::shared_ptr<NativeFunction>>(value))
        return true;
    return false;
}

} // namespace luin