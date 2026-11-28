#include "Parser.h"
#include "Lexer.h"
#include <stdexcept>
#include <iostream>
#include <cstdlib>

namespace luin {

std::unordered_map<TokenType, int> Parser::precedence = {
    // higher number = tighter binding
    {TokenType::KEYWORD_OR,     1},
    {TokenType::KEYWORD_AND,    2},
    {TokenType::SPACESHIP,      3},
    {TokenType::EQUAL_EQUAL,    3},
    {TokenType::BANG_EQUAL,     3},
    {TokenType::GREATER,        4},
    {TokenType::GREATER_EQUAL,  4},
    {TokenType::LESS,           4},
    {TokenType::LESS_EQUAL,     4},
    {TokenType::PIPE,           5},   // |
    {TokenType::CARET,          6},   // ^
    {TokenType::AMPERSAND,      7},   // &
    {TokenType::LESS_LESS,      8},   // <<
    {TokenType::STREAM_IN,      8},   // >> (re-used as shift)
    {TokenType::PLUS,           9},
    {TokenType::MINUS,          9},
    {TokenType::STAR,          10},
    {TokenType::SLASH,         10},
    {TokenType::SLASH_SLASH,   10},   // // integer division
    {TokenType::PERCENT,       10}
};

Parser::Parser(std::vector<Token> tokens) : m_tokens(std::move(tokens)) {}

std::unique_ptr<Expr> Parser::parseExpressionFromTokens(std::vector<Token> tokens) {
    Parser p(std::move(tokens));
    auto expr = p.parseExpression();
    if (!expr) throw std::runtime_error("Invalid expression inside f-string interpolation");
    if (!p.isAtEnd())
        throw std::runtime_error("Unexpected token '" + p.peek().lexeme +
                                 "' inside f-string interpolation");
    return expr;
}

std::unique_ptr<Program> Parser::parse() {
    try {
        return parseProgram();
    } catch (const std::runtime_error& e) {
        // errorAt() already printed a precise "[line N] Error at ..." message; only print the
        // generic line when nothing more specific was reported (it used to print both).
        if (!m_errorReported)
            std::cerr << "Parse error: " << e.what() << std::endl;
        return nullptr;
    }
}

const Token& Parser::peek() const { return m_tokens[m_current]; }
const Token& Parser::previous() const { return m_tokens[m_current - 1]; }
bool Parser::isAtEnd() const { return peek().type == TokenType::END_OF_FILE; }
Token Parser::advance() {
    if (!isAtEnd()) m_current++;
    return previous();
}
bool Parser::check(TokenType type) const {
    if (isAtEnd()) return false;
    return peek().type == type;
}
bool Parser::match(TokenType type) {
    if (check(type)) { advance(); return true; }
    return false;
}
Token Parser::consume(TokenType type, const std::string& msg) {
    if (check(type)) return advance();
    errorAtCurrent(msg);
    throw std::runtime_error(msg);
}

void Parser::errorAt(const Token& token, const std::string& msg) {
    m_errorReported = true;
    std::cerr << "[line " << token.line << "] Error at '" << token.lexeme << "': " << msg << std::endl;
}
void Parser::errorAtCurrent(const std::string& msg) {
    errorAt(peek(), msg);
}

std::unique_ptr<Program> Parser::parseProgram() {
    auto program = std::make_unique<Program>();
    while (!isAtEnd()) {
        auto stmt = parseStatement();
        if (stmt)
            program->statements.push_back(std::move(stmt));
        else
            advance(); // skip for error recovery
    }
    return program;
}

std::unique_ptr<Stmt> Parser::parseStatement() {
    if (match(TokenType::KEYWORD_SHOW))   return parseShowStmt();
    if (match(TokenType::KEYWORD_ASK))    return parseAskStmt();
    if (match(TokenType::KEYWORD_IF))     return parseIfStmt();
    if (match(TokenType::KEYWORD_SWITCH) || match(TokenType::KEYWORD_MATCH))
                                          return parseSwitchStmt();  // match == switch
    if (match(TokenType::KEYWORD_WHILE))  return parseWhileStmt();
    if (match(TokenType::KEYWORD_FOR))    return parseForStmt();
    if (match(TokenType::KEYWORD_LOOP))   return parseLoopStmt();
    if (match(TokenType::KEYWORD_SLOOP))  return parseSloopStmt();
    if (match(TokenType::KEYWORD_RTN))    return parseRtnStmt();
    if (match(TokenType::KEYWORD_FN))     return parseFnStmt();
    if (match(TokenType::KEYWORD_CLS))    return parseClassStmt();
    if (match(TokenType::KEYWORD_TRY))    return parseTryStmt();
    if (match(TokenType::KEYWORD_IMPORT)) return parseImportStmt();
    if (match(TokenType::KEYWORD_ENUM))   return parseEnumStmt();
    if (match(TokenType::KEYWORD_STRUCT)) return parseStructStmt();
    if (match(TokenType::KEYWORD_NS))     return parseNamespaceStmt();
    if (match(TokenType::KEYWORD_USING))  return parseUsingStmt();
    if (match(TokenType::KEYWORD_YIELD))  return parseYieldStmt();
    if (match(TokenType::KEYWORD_CONST) || match(TokenType::KEYWORD_CONSTEXPR))
                                          return parseConstStmt();  // constexpr ~ const
    if (match(TokenType::KEYWORD_AUTO)) {
        // auto name = value  → same as assignment
        Token name = consume(TokenType::IDENTIFIER, "Expected name after 'auto'");
        consume(TokenType::EQUALS, "Expected '=' after auto name");
        auto value = parseExpression();
        return std::make_unique<AssignmentStmt>(name.lexeme, std::move(value), false);
    }
    if (match(TokenType::KEYWORD_INLINE)) {
        // inline fn ... — swallow and parse fn
        if (match(TokenType::KEYWORD_FN)) {
            auto fn = parseFnStmt();
            if (auto* f = dynamic_cast<FnStmt*>(fn.get())) f->isInline = true;
            return fn;
        }
        errorAtCurrent("Expected 'fn' after 'inline'");
        return nullptr;
    }
    if (match(TokenType::AT)) {
        // @attr stmt
        Token attr = consume(TokenType::IDENTIFIER, "Expected attribute name after '@'");
        auto inner = parseStatement();
        return std::make_unique<AttributeStmt>(attr.lexeme, std::move(inner));
    }
    if (match(TokenType::KEYWORD_WITH))   return parseWithStmt();
    if (match(TokenType::KEYWORD_DEFER))  return parseDeferStmt();
    if (match(TokenType::KEYWORD_CASCADE)) return parseCascadeStmt();
    if (match(TokenType::KEYWORD_COMMIT))  return std::make_unique<CommitStmt>();
    if (match(TokenType::KEYWORD_RETRO)) {
        // bare retro outside cascade is a parse error later; still parse shape
        errorAtCurrent("'retro' only valid inside a cascade block");
        return nullptr;
    }

    // structured bindings: (a, b) = expr
    if (check(TokenType::LEFT_PAREN)) {
        // Lookahead: ( IDENT ... ) EQUALS
        size_t save = m_current;
        advance(); // (
        if (check(TokenType::IDENTIFIER)) {
            std::vector<std::string> names;
            names.push_back(advance().lexeme);
            bool ok = true;
            while (match(TokenType::COMMA)) {
                if (!check(TokenType::IDENTIFIER)) { ok = false; break; }
                names.push_back(advance().lexeme);
            }
            if (ok && match(TokenType::RIGHT_PAREN) && match(TokenType::EQUALS)) {
                auto value = parseExpression();
                if (!value) throw std::runtime_error("Missing value in unpack assignment");
                return std::make_unique<UnpackStmt>(std::move(names), std::move(value));
            }
        }
        m_current = save; // not an unpack, fall through
    }

    // A bare '{' starts a block, which can stand in anywhere a single
    // statement is expected (e.g. "if cond { ... }" with no ':').
    if (check(TokenType::LEFT_BRACE)) {
        return parseBlock();
    }

    // Support for expressions, variable assignments, and property mutations
    auto expr = parseExpression();

    // v2.6 compound assignment: += -= *= /= %=
    BinaryOp compoundOp = BinaryOp::PLUS; // placeholder
    bool isCompound = false;
    if (match(TokenType::PLUS_EQUAL))    { isCompound = true; compoundOp = BinaryOp::PLUS; }
    else if (match(TokenType::MINUS_EQUAL)) { isCompound = true; compoundOp = BinaryOp::MINUS; }
    else if (match(TokenType::STAR_EQUAL))  { isCompound = true; compoundOp = BinaryOp::STAR; }
    else if (match(TokenType::SLASH_EQUAL)) { isCompound = true; compoundOp = BinaryOp::SLASH; }
    else if (match(TokenType::PERCENT_EQUAL)){ isCompound = true; compoundOp = BinaryOp::PERCENT; }
    else if (match(TokenType::SLASH_SLASH_EQUAL)){ isCompound = true; compoundOp = BinaryOp::INT_DIV; }

    if (isCompound || match(TokenType::EQUALS)) {
        auto value = parseExpression();
        if (isCompound) {
            // Desugar: x += y  =>  x = x + y  (only for simple variables for now)
            if (auto* var = dynamic_cast<VariableExpr*>(expr.get())) {
                auto leftCopy = std::make_unique<VariableExpr>(var->name);
                auto combined = std::make_unique<BinaryOpExpr>(compoundOp, std::move(leftCopy), std::move(value));
                return std::make_unique<AssignmentStmt>(var->name, std::move(combined));
            }
            if (auto* idx = dynamic_cast<IndexExpr*>(expr.get())) {
                return std::make_unique<CompoundIndexAssignmentStmt>(
                    std::move(idx->object), std::move(idx->index), compoundOp, std::move(value));
            }
            if (auto* mem = dynamic_cast<MemberAccessExpr*>(expr.get())) {
                return std::make_unique<CompoundMemberAssignmentStmt>(
                    std::move(mem->object), mem->member, compoundOp, std::move(value));
            }
            errorAtCurrent("Compound assignment needs a variable, obj.field or arr[i] on the left");
            throw std::runtime_error("Invalid compound assignment target");
        }

        // plain =
        if (auto* idx = dynamic_cast<IndexExpr*>(expr.get())) {
            return std::make_unique<IndexAssignmentStmt>(std::move(idx->object), std::move(idx->index), std::move(value));
        }
        if (auto* mem = dynamic_cast<MemberAccessExpr*>(expr.get())) {
            return std::make_unique<MemberAssignmentStmt>(std::move(mem->object), mem->member, std::move(value));
        }
        if (auto* var = dynamic_cast<VariableExpr*>(expr.get())) {
            return std::make_unique<AssignmentStmt>(var->name, std::move(value));
        }
        errorAtCurrent("Invalid assignment target.");
        return nullptr;
    }

    // standalone expression statement
    return std::make_unique<ExprStmt>(std::move(expr));
}

std::unique_ptr<BlockStmt> Parser::parseBlock() {
    consume(TokenType::LEFT_BRACE, "Expected '{' to start a block");
    auto block = std::make_unique<BlockStmt>();
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        auto stmt = parseStatement();
        if (stmt) block->statements.push_back(std::move(stmt));
        else advance();
    }
    consume(TokenType::RIGHT_BRACE, "Expected '}' after block");
    return block;
}

std::unique_ptr<Stmt> Parser::parseShowStmt() {
    consume(TokenType::LEFT_PAREN, "Expected '(' after 'show'");
    auto expr = parseExpression();
    if (!expr) throw std::runtime_error("Missing expression in show");
    consume(TokenType::RIGHT_PAREN, "Expected ')' after show expression");
    return std::make_unique<ShowStmt>(std::move(expr));
}

std::unique_ptr<Stmt> Parser::parseAssignmentStmt() {
    Token name = consume(TokenType::IDENTIFIER, "Expected variable name");
    consume(TokenType::EQUALS, "Expected '=' in assignment");
    auto expr = parseExpression();
    if (!expr) throw std::runtime_error("Missing value expression");
    return std::make_unique<AssignmentStmt>(name.lexeme, std::move(expr));
}

std::unique_ptr<Stmt> Parser::parseAskStmt() {
    consume(TokenType::LEFT_PAREN, "Expected '(' after 'ask'");
    // '>>' is ALSO the right-shift operator (precedence 8). Parsing the prompt with the full
    // expression parser swallowed the separator -- `"name: " >> ans` was read as a shift -- and
    // then failed with "Expected '>>' after prompt". Parse the prompt at precedence 9 (+ - * / %
    // and tighter) so '>>' is left for ask. Wrap a prompt in ( ) to use looser operators in it.
    auto prompt = parsePrecedence(9);
    if (!prompt) throw std::runtime_error("Missing prompt in ask");
    consume(TokenType::STREAM_IN, "Expected '>>' after prompt");
    std::vector<std::string> vars;
    vars.push_back(consume(TokenType::IDENTIFIER, "Expected variable").lexeme);
    while (match(TokenType::COMMA))
        vars.push_back(consume(TokenType::IDENTIFIER, "Expected variable").lexeme);
    consume(TokenType::RIGHT_PAREN, "Expected ')' after ask variables");
    return std::make_unique<AskStmt>(std::move(prompt), std::move(vars));
}

std::unique_ptr<Stmt> Parser::parseIfStmt() {
    auto cond = parseExpression();
    if (!cond) throw std::runtime_error("Missing condition after 'if'");
    // ':' is optional: "if cond: stmt", "if cond { block }", and
    // "if cond: { block }" are all accepted.
    match(TokenType::COLON);
    auto thenB = parseStatement();
    if (!thenB) throw std::runtime_error("Missing statement for if");
    std::unique_ptr<Stmt> elseB = nullptr;
    if (match(TokenType::KEYWORD_ELF)) {
        auto elfCond = parseExpression();
        if (!elfCond) throw std::runtime_error("Missing condition after 'elf'");
        match(TokenType::COLON);
        auto elfThen = parseStatement();
        if (!elfThen) throw std::runtime_error("Missing statement for elf");
        elseB = std::make_unique<IfStmt>(std::move(elfCond), std::move(elfThen));
        IfStmt* curIf = static_cast<IfStmt*>(elseB.get());
        while (true) {
            if (match(TokenType::KEYWORD_ELF)) {
                auto nextCond = parseExpression();
                if (!nextCond) throw std::runtime_error("Missing condition after 'elf'");
                match(TokenType::COLON);
                auto nextThen = parseStatement();
                if (!nextThen) throw std::runtime_error("Missing statement for elf");
                auto nextIf = std::make_unique<IfStmt>(std::move(nextCond), std::move(nextThen));
                curIf->elseBranch = std::move(nextIf);
                curIf = static_cast<IfStmt*>(curIf->elseBranch.get());
            } else break;
        }
    }
    if (match(TokenType::KEYWORD_ELS)) {
        match(TokenType::COLON);
        auto elsB = parseStatement();
        if (!elsB) throw std::runtime_error("Missing statement for els");
        if (elseB) {
            IfStmt* last = static_cast<IfStmt*>(elseB.get());
            while (last->elseBranch && dynamic_cast<IfStmt*>(last->elseBranch.get()))
                last = static_cast<IfStmt*>(last->elseBranch.get());
            last->elseBranch = std::move(elsB);
        } else {
            elseB = std::move(elsB);
        }
    }
    return std::make_unique<IfStmt>(std::move(cond), std::move(thenB), std::move(elseB));
}

// switch expr {
//   case 1, 2:
//     show("one or two")
//   case 3:
//     show("three")
//   default:
//     show("other")
// }
std::unique_ptr<Stmt> Parser::parseSwitchStmt() {
    auto expr = parseExpression();
    if (!expr) throw std::runtime_error("Missing expression after 'switch'");
    consume(TokenType::LEFT_BRACE, "Expected '{' after switch expression");

    std::vector<SwitchCase> cases;
    std::unique_ptr<Stmt> defaultBody = nullptr;

    // v2.6: collect one or more statements until next case/default/}
    auto collectBody = [this]() -> std::unique_ptr<Stmt> {
        std::vector<std::unique_ptr<Stmt>> stmts;
        while (!check(TokenType::RIGHT_BRACE) && !isAtEnd() &&
               !check(TokenType::KEYWORD_CASE) && !check(TokenType::KEYWORD_DEFAULT)) {
            auto s = parseStatement();
            if (!s) break;
            stmts.push_back(std::move(s));
        }
        if (stmts.empty())
            throw std::runtime_error("Missing body for case/default");
        if (stmts.size() == 1)
            return std::move(stmts[0]);
        return std::make_unique<BlockStmt>(std::move(stmts));
    };

    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        if (match(TokenType::KEYWORD_CASE)) {
            SwitchCase sc;
            do {
                auto val = parseExpression();
                if (!val) throw std::runtime_error("Missing value after 'case'");
                sc.values.push_back(std::move(val));
            } while (match(TokenType::COMMA));
            // optional guard: case n if n > 10
            if (match(TokenType::KEYWORD_IF)) {
                sc.guard = parseExpression();
                if (!sc.guard) throw std::runtime_error("Missing guard expression after 'if'");
            }
            match(TokenType::COLON);  // optional colon
            sc.body = collectBody();
            cases.push_back(std::move(sc));
        } else if (match(TokenType::KEYWORD_DEFAULT)) {
            match(TokenType::COLON);
            defaultBody = collectBody();
        } else {
            errorAtCurrent("Expected 'case' or 'default' inside switch");
            break;
        }
    }
    consume(TokenType::RIGHT_BRACE, "Expected '}' to close switch");
    return std::make_unique<SwitchStmt>(std::move(expr), std::move(cases), std::move(defaultBody));
}

std::unique_ptr<Stmt> Parser::parseWhileStmt() {
    auto cond = parseExpression();
    if (!cond) throw std::runtime_error("Missing condition for while");
    auto body = parseBlock();
    return std::make_unique<WhileStmt>(std::move(cond), std::move(body));
}

std::unique_ptr<Stmt> Parser::parseForStmt() {
    Token iter = consume(TokenType::IDENTIFIER, "Expected iterator variable after 'for'");
    match(TokenType::KEYWORD_IN); // 'in' is optional: "for x y {}" and "for x in y {}" both work
    auto iterable = parseExpression();
    if (!iterable) throw std::runtime_error("Missing iterable in for");
    auto body = parseBlock();
    return std::make_unique<ForStmt>(iter.lexeme, std::move(iterable), std::move(body));
}

std::unique_ptr<Stmt> Parser::parseLoopStmt() {
    auto body = parseBlock();
    return std::make_unique<LoopStmt>(std::move(body));
}

std::unique_ptr<Stmt> Parser::parseSloopStmt() {
    consume(TokenType::LEFT_PAREN, "Expected '(' after 'sloop'");
    consume(TokenType::RIGHT_PAREN, "Expected ')' after sloop");
    return std::make_unique<SloopStmt>();
}

std::unique_ptr<Stmt> Parser::parseRtnStmt() {
    if (check(TokenType::END_OF_FILE) || check(TokenType::RIGHT_BRACE) ||
        peek().line != previous().line)
        return std::make_unique<RtnStmt>();  // void return
    auto value = parseExpression();
    return std::make_unique<RtnStmt>(std::move(value));
}

std::unique_ptr<Stmt> Parser::parseFnStmt() {
    bool isStatic = false, isOverride = false, isFinal = false;
    // optional markers before or after name are handled by caller for class body;
    // here we support trailing markers after params: fn name(...) override { }
    Token name = consume(TokenType::IDENTIFIER, "Expected function name after 'fn'");
    consume(TokenType::LEFT_PAREN, "Expected '(' after function name");
    std::vector<std::string> params;
    std::vector<std::unique_ptr<Expr>> defaults;
    std::vector<std::string> paramTypes;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            params.push_back(consume(TokenType::IDENTIFIER, "Expected parameter name").lexeme);
            // optional type annotation: name : type
            if (match(TokenType::COLON)) {
                paramTypes.push_back(consume(TokenType::IDENTIFIER, "Expected type name after ':'").lexeme);
            } else {
                paramTypes.push_back("");
            }
            if (match(TokenType::EQUALS)) {
                auto d = parseExpression();
                if (!d) throw std::runtime_error("Missing default value after '='");
                defaults.push_back(std::move(d));
            } else {
                defaults.push_back(nullptr);
            }
        } while (match(TokenType::COMMA));
    }
    consume(TokenType::RIGHT_PAREN, "Expected ')' after parameters");
    // optional markers
    while (true) {
        if (match(TokenType::KEYWORD_OVERRIDE)) isOverride = true;
        else if (match(TokenType::KEYWORD_FINAL)) isFinal = true;
        else if (match(TokenType::KEYWORD_STATIC)) isStatic = true;
        else if (match(TokenType::KEYWORD_INLINE)) isOverride = isOverride; // swallow
        else break;
    }
    auto body = parseBlock();
    auto fn = std::make_unique<FnStmt>(name.lexeme, std::move(params), std::move(body),
                                    std::move(defaults), isOverride, isFinal, isStatic);
    fn->paramTypes = std::move(paramTypes);
    return fn;
}

std::unique_ptr<Stmt> Parser::parseClassStmt() {
    Token name = consume(TokenType::IDENTIFIER, "Expected class name after 'cls'");
    std::string parent;
    if (match(TokenType::COLON)) {
        parent = consume(TokenType::IDENTIFIER, "Expected parent class name after ':'").lexeme;
    }
    consume(TokenType::LEFT_BRACE, "Expected '{' to start class body");
    std::vector<std::unique_ptr<FnStmt>> methods;
    std::vector<std::pair<std::string, std::unique_ptr<Expr>>> statics;
    std::vector<std::string> friends;
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        if (match(TokenType::KEYWORD_STATIC)) {
            if (match(TokenType::KEYWORD_FN)) {
                auto fn = parseFnStmt();
                auto* f = static_cast<FnStmt*>(fn.release());
                f->isStatic = true;
                methods.push_back(std::unique_ptr<FnStmt>(f));
            } else {
                Token fname = consume(TokenType::IDENTIFIER, "Expected static field name");
                consume(TokenType::EQUALS, "Expected '=' after static field");
                auto val = parseExpression();
                statics.emplace_back(fname.lexeme, std::move(val));
            }
        } else if (match(TokenType::KEYWORD_FN)) {
            auto fn = parseFnStmt();
            methods.push_back(std::unique_ptr<FnStmt>(static_cast<FnStmt*>(fn.release())));
        } else if (match(TokenType::KEYWORD_FRIEND)) {
            friends.push_back(consume(TokenType::IDENTIFIER, "Expected friend name").lexeme);
        } else {
            errorAtCurrent("Only fn, static, or friend allowed in class body");
            advance();
        }
    }
    consume(TokenType::RIGHT_BRACE, "Expected '}' after class body");
    return std::make_unique<ClassStmt>(name.lexeme, std::move(methods), parent, std::move(statics), std::move(friends));
}

std::unique_ptr<Stmt> Parser::parseTryStmt() {
    // try { ... } — same brace-block shape as while/for/loop, no condition.
    auto body = parseBlock();
    auto stmt = std::make_unique<TryStmt>(std::move(body));
    // optional:  catch [name] { ... }     ('catch' is an ordinary identifier, not a keyword)
    if (check(TokenType::IDENTIFIER) && peek().lexeme == "catch") {
        advance();
        stmt->catchVar = "e";
        if (check(TokenType::IDENTIFIER)) stmt->catchVar = advance().lexeme;
        stmt->catchBody = parseBlock();
    }
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseImportStmt() {
    // import math               — bare keyword + native module name.
    // import "program.sx"       — quoted filename form.
    // import program.sx         — bare filename form: the lexer tokenizes
    //                              this as IDENTIFIER DOT IDENTIFIER, so we
    //                              stitch it back into "program.sx" here.
    if (check(TokenType::STRING_LITERAL)) {
        Token name = advance();
        return std::make_unique<ImportStmt>(name.lexeme);
    }

    Token name = consume(TokenType::IDENTIFIER, "Expected module name after 'import'");
    std::string moduleName = name.lexeme;

    if (match(TokenType::DOT)) {
        Token ext = consume(TokenType::IDENTIFIER, "Expected file extension after '.' in import");
        moduleName += "." + ext.lexeme;
    }

    return std::make_unique<ImportStmt>(moduleName);
}

// ---------- Expression parsing ----------

std::unique_ptr<Expr> Parser::parseExpression() {
    auto expr = parsePrecedence(0);
    // v2.6 ternary: expr ? then : else
    if (expr && match(TokenType::QUESTION)) {
        auto thenE = parseExpression();
        if (!thenE) throw std::runtime_error("Missing expression after '?'");
        consume(TokenType::COLON, "Expected ':' in ternary expression");
        auto elseE = parseExpression();
        if (!elseE) throw std::runtime_error("Missing expression after ':' in ternary");
        expr = std::make_unique<TernaryExpr>(std::move(expr), std::move(thenE), std::move(elseE));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parsePrecedence(int prec) {
    auto left = parsePrimary();
    if (!left) return nullptr;

    while (true) {
        TokenType opType = peek().type;
        auto it = precedence.find(opType);
        if (it == precedence.end()) break;
        int opPrec = it->second;
        if (opPrec < prec) break;

        advance(); // operator
        auto right = parsePrecedence(opPrec + 1);
        if (!right) throw std::runtime_error("Missing right operand");

        BinaryOp binOp;
        switch (opType) {
            case TokenType::PLUS:          binOp = BinaryOp::PLUS; break;
            case TokenType::MINUS:         binOp = BinaryOp::MINUS; break;
            case TokenType::STAR:          binOp = BinaryOp::STAR; break;
            case TokenType::SLASH:         binOp = BinaryOp::SLASH; break;
            case TokenType::SLASH_SLASH:   binOp = BinaryOp::INT_DIV; break;
            case TokenType::PERCENT:       binOp = BinaryOp::PERCENT; break;
            case TokenType::EQUAL_EQUAL:   binOp = BinaryOp::EQUAL_EQUAL; break;
            case TokenType::BANG_EQUAL:    binOp = BinaryOp::BANG_EQUAL; break;
            case TokenType::GREATER:       binOp = BinaryOp::GREATER; break;
            case TokenType::GREATER_EQUAL: binOp = BinaryOp::GREATER_EQUAL; break;
            case TokenType::LESS:          binOp = BinaryOp::LESS; break;
            case TokenType::LESS_EQUAL:    binOp = BinaryOp::LESS_EQUAL; break;
            case TokenType::KEYWORD_AND:   binOp = BinaryOp::AND; break;
            case TokenType::KEYWORD_OR:    binOp = BinaryOp::OR; break;
            case TokenType::AMPERSAND:     binOp = BinaryOp::BIT_AND; break;
            case TokenType::PIPE:          binOp = BinaryOp::BIT_OR; break;
            case TokenType::CARET:         binOp = BinaryOp::BIT_XOR; break;
            case TokenType::LESS_LESS:     binOp = BinaryOp::SHL; break;
            case TokenType::STREAM_IN:     binOp = BinaryOp::SHR; break; // >> as shift
            case TokenType::SPACESHIP:     binOp = BinaryOp::SPACESHIP; break;
            default: throw std::logic_error("Unreachable operator type");
        }

        left = std::make_unique<BinaryOpExpr>(binOp, std::move(left), std::move(right));
    }

    return left;
}

std::unique_ptr<Expr> Parser::parsePrimary() {
    if (match(TokenType::STRING_LITERAL))
        return std::make_unique<StringLiteral>(previous().lexeme);
    if (match(TokenType::F_STRING))
        return parseFString(previous().lexeme);
    if (match(TokenType::NUMBER)) {
        try {
            return std::make_unique<NumberLiteral>(std::stoi(previous().lexeme));
        } catch (const std::out_of_range&) {
            errorAt(previous(), "Integer literal too large (integers are 32-bit: max 2147483647)");
            throw std::runtime_error("Integer literal too large");
        }
    }
    // 'fold' is lexed as a keyword; as a primary it is just the name of the builtin, so
    // `fold(arr, init, fn)` parses as an ordinary call (it never did before).
    if (match(TokenType::KEYWORD_FOLD))
        return parsePostfix(std::make_unique<VariableExpr>("fold"));
    if (match(TokenType::FLOAT))
        return std::make_unique<FloatLiteral>(std::stod(previous().lexeme));
    if (match(TokenType::KW_TRUE))
        return std::make_unique<BoolLiteral>(true);
    if (match(TokenType::KW_FALSE))
        return std::make_unique<BoolLiteral>(false);
    if (match(TokenType::KEYWORD_NULL))
        return std::make_unique<NullLiteral>();
    if (match(TokenType::KEYWORD_NONE))
        return std::make_unique<NoneExpr>();
    if (match(TokenType::KEYWORD_SOME)) {
        consume(TokenType::LEFT_PAREN, "Expected '(' after some");
        auto v = parseExpression();
        consume(TokenType::RIGHT_PAREN, "Expected ')' after some(...)");
        return std::make_unique<SomeExpr>(std::move(v));
    }
    if (match(TokenType::KEYWORD_EITHER)) {
        consume(TokenType::LEFT_PAREN, "Expected '(' after either");
        auto l = parseExpression();
        consume(TokenType::COMMA, "Expected ',' in either");
        auto r = parseExpression();
        consume(TokenType::RIGHT_PAREN, "Expected ')' after either(...)");
        return std::make_unique<EitherExpr>(std::move(l), std::move(r));
    }
    if (match(TokenType::KEYWORD_MOVE)) {
        consume(TokenType::LEFT_PAREN, "Expected '(' after move");
        auto o = parseExpression();
        consume(TokenType::RIGHT_PAREN, "Expected ')' after move(...)");
        return std::make_unique<MoveExpr>(std::move(o));
    }
    // anonymous lambda: fn(a, b = 1) { ... }
    if (match(TokenType::KEYWORD_FN))
        return parseLambdaExpr();
    if (match(TokenType::KEYWORD_SELF)) {
        auto selfNode = std::make_unique<SelfExpr>();
        return parsePostfix(std::move(selfNode));
    }
    if (match(TokenType::IDENTIFIER)) {
        auto var = std::make_unique<VariableExpr>(previous().lexeme);
        return parsePostfix(std::move(var));
    }
    if (match(TokenType::LEFT_PAREN)) {
        auto expr = parseExpression();
        if (!expr) throw std::runtime_error("Missing expression inside parentheses");
        consume(TokenType::RIGHT_PAREN, "Expected ')' after grouped expression");
        return parsePostfix(std::move(expr));
    }
    if (match(TokenType::LEFT_BRACKET))
        return parseArrayLiteral();
    // v2.6 dict literal {"key": value, ...}
    if (match(TokenType::LEFT_BRACE)) {
        std::vector<std::pair<std::unique_ptr<Expr>, std::unique_ptr<Expr>>> pairs;
        if (!check(TokenType::RIGHT_BRACE)) {
            do {
                auto key = parseExpression();
                if (!key) throw std::runtime_error("Missing key in dict literal");
                consume(TokenType::COLON, "Expected ':' after dict key");
                auto val = parseExpression();
                if (!val) throw std::runtime_error("Missing value in dict literal");
                pairs.emplace_back(std::move(key), std::move(val));
            } while (match(TokenType::COMMA));
        }
        consume(TokenType::RIGHT_BRACE, "Expected '}' after dict literal");
        return std::make_unique<DictLiteral>(std::move(pairs));
    }
    // unary operators
    if (match(TokenType::MINUS)) {
        auto operand = parsePrimary();
        if (!operand) throw std::runtime_error("Missing operand after unary '-'");
        return std::make_unique<UnaryOpExpr>(UnaryOp::MINUS, std::move(operand));
    }
    if (match(TokenType::TILDE)) {
        auto operand = parsePrimary();
        if (!operand) throw std::runtime_error("Missing operand after '~'");
        return std::make_unique<UnaryOpExpr>(UnaryOp::TILDE, std::move(operand));
    }
    if (match(TokenType::BANG)) {
        auto operand = parsePrimary();
        if (!operand) throw std::runtime_error("Missing operand after '!'");
        return std::make_unique<UnaryOpExpr>(UnaryOp::BANG, std::move(operand));
    }
    if (match(TokenType::PLUS_PLUS)) {
        auto operand = parsePrimary();
        if (!operand) throw std::runtime_error("Missing operand after '++'");
        return std::make_unique<UnaryOpExpr>(UnaryOp::PRE_INC, std::move(operand));
    }
    if (match(TokenType::MINUS_MINUS)) {
        auto operand = parsePrimary();
        if (!operand) throw std::runtime_error("Missing operand after '--'");
        return std::make_unique<UnaryOpExpr>(UnaryOp::PRE_DEC, std::move(operand));
    }

    errorAtCurrent("Expected an expression");
    throw std::runtime_error("Invalid expression");
}

std::unique_ptr<Expr> Parser::parsePostfix(std::unique_ptr<Expr> left) {
    while (true) {
        // '(' and '[' only continue an expression on the SAME line: a new line starting with
        // '(' or '[' is a new statement (e.g. a tuple unpack `(a, b) = ...` after a call line).
        if (check(TokenType::LEFT_PAREN) && peek().line == previous().line && (advance(), true)) {
            std::vector<std::unique_ptr<Expr>> args;
            if (!check(TokenType::RIGHT_PAREN)) {
                do {
                    args.push_back(parseExpression());
                } while (match(TokenType::COMMA));
            }
            consume(TokenType::RIGHT_PAREN, "Expected ')' after arguments");
            left = std::make_unique<CallExpr>(std::move(left), std::move(args));
        } else if (match(TokenType::DOT)) {
            Token member = consume(TokenType::IDENTIFIER, "Expected member name after '.'");
            left = std::make_unique<MemberAccessExpr>(std::move(left), member.lexeme);
        } else if (check(TokenType::LEFT_BRACKET) && peek().line == previous().line && (advance(), true)) {
            // slice: [start:end] or [start:] or [:end] or plain [index]
            std::unique_ptr<Expr> startExpr = nullptr;
            std::unique_ptr<Expr> endExpr = nullptr;
            bool isSlice = false;
            if (check(TokenType::COLON)) {
                isSlice = true;
                advance(); // :
                if (!check(TokenType::RIGHT_BRACKET))
                    endExpr = parseExpression();
            } else {
                startExpr = parseExpression();
                if (match(TokenType::COLON)) {
                    isSlice = true;
                    if (!check(TokenType::RIGHT_BRACKET))
                        endExpr = parseExpression();
                }
            }
            consume(TokenType::RIGHT_BRACKET, "Expected ']' after index/slice");
            if (isSlice)
                left = std::make_unique<SliceExpr>(std::move(left), std::move(startExpr), std::move(endExpr));
            else
                left = std::make_unique<IndexExpr>(std::move(left), std::move(startExpr));
        } else if ((check(TokenType::PLUS_PLUS) || check(TokenType::MINUS_MINUS)) &&
                   peek().line == previous().line &&            // `x++` only on the same line, so
                   (dynamic_cast<VariableExpr*>(left.get()) ||    // a following line starting with ++y
                    dynamic_cast<MemberAccessExpr*>(left.get()) || // is still its own statement
                    dynamic_cast<IndexExpr*>(left.get()))) {
            bool inc = check(TokenType::PLUS_PLUS);
            advance();
            left = std::make_unique<UnaryOpExpr>(inc ? UnaryOp::POST_INC : UnaryOp::POST_DEC, std::move(left));
            break;
        } else {
            break;
        }
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseArrayLiteral() {
    std::vector<std::unique_ptr<Expr>> elements;
    if (!check(TokenType::RIGHT_BRACKET)) {
        do {
            elements.push_back(parseExpression());
        } while (match(TokenType::COMMA));
    }
    consume(TokenType::RIGHT_BRACKET, "Expected ']' after array elements");
    return std::make_unique<ArrayLiteral>(std::move(elements));
}

std::unique_ptr<Expr> Parser::parseFString(const std::string& raw) {
    std::vector<FStringLiteral::Segment> segments;
    std::string literal; // accumulates plain text until the next '{' or end

    auto flushLiteral = [&]() {
        if (!literal.empty()) {
            FStringLiteral::Segment seg;
            seg.literal = literal;
            seg.expr = nullptr;
            segments.push_back(std::move(seg));
            literal.clear();
        }
    };

    for (size_t i = 0; i < raw.size(); ++i) {
        char c = raw[i];

        if (c == '{' && i + 1 < raw.size() && raw[i + 1] == '{') {
            literal += '{'; // "{{" -> literal '{'
            ++i;
            continue;
        }
        if (c == '}' && i + 1 < raw.size() && raw[i + 1] == '}') {
            literal += '}'; // "}}" -> literal '}'
            ++i;
            continue;
        }

        if (c == '{') {
            // matching '}' : braces nest, and a "..." string inside may contain braces
            size_t end = std::string::npos;
            {
                int depth = 1;
                size_t j = i + 1;
                while (j < raw.size()) {
                    char ch = raw[j];
                    if (ch == '"') {
                        ++j;
                        while (j < raw.size() && raw[j] != '"') { if (raw[j] == '\\') ++j; ++j; }
                        ++j;
                        continue;
                    }
                    if (ch == '{') ++depth;
                    else if (ch == '}' && --depth == 0) { end = j; break; }
                    ++j;
                }
            }
            if (end == std::string::npos)
                throw std::runtime_error("Unterminated '{' in f-string interpolation");

            std::string innerSrc = raw.substr(i + 1, end - i - 1);
            flushLiteral();

            // Re-lex and parse the interpolated text as a standalone expression,
            // so any expression (calls, arithmetic, member access, ...) works.
            Lexer innerLexer(innerSrc);
            std::vector<Token> innerTokens = innerLexer.scanTokens();
            std::unique_ptr<Expr> innerExpr;
            try {
                innerExpr = parseExpressionFromTokens(std::move(innerTokens));
            } catch (const std::runtime_error& e) {
                throw std::runtime_error(std::string("In f-string interpolation '{") +
                                         innerSrc + "}': " + e.what());
            }

            FStringLiteral::Segment seg;
            seg.expr = std::move(innerExpr);
            segments.push_back(std::move(seg));

            i = end; // resume scanning after the closing '}'
            continue;
        }

        literal += c;
    }

    flushLiteral();
    return std::make_unique<FStringLiteral>(std::move(segments));
}


// ---------- v2.6+ statement parsers ----------

// Folds a constant integer expression (literals, unary -, ~, + - * << >> | & ^) for enum values.
static bool foldConstInt(const Expr* e, int& out) {
    if (auto* n = dynamic_cast<const NumberLiteral*>(e)) { out = n->value; return true; }
    if (auto* u = dynamic_cast<const UnaryOpExpr*>(e)) {
        int v;
        if (!foldConstInt(u->operand.get(), v)) return false;
        if (u->op == UnaryOp::MINUS) { out = -v; return true; }
        if (u->op == UnaryOp::TILDE) { out = ~v; return true; }
        return false;
    }
    if (auto* b = dynamic_cast<const BinaryOpExpr*>(e)) {
        int l, r;
        if (!foldConstInt(b->left.get(), l) || !foldConstInt(b->right.get(), r)) return false;
        switch (b->op) {
            case BinaryOp::PLUS:    out = l + r; return true;
            case BinaryOp::MINUS:   out = l - r; return true;
            case BinaryOp::STAR:    out = l * r; return true;
            case BinaryOp::SHL:     out = l << r; return true;
            case BinaryOp::SHR:     out = l >> r; return true;
            case BinaryOp::BIT_OR:  out = l | r; return true;
            case BinaryOp::BIT_AND: out = l & r; return true;
            case BinaryOp::BIT_XOR: out = l ^ r; return true;
            default: return false;
        }
    }
    return false;
}

std::unique_ptr<Stmt> Parser::parseEnumStmt() {
    Token name = consume(TokenType::IDENTIFIER, "Expected enum name");
    consume(TokenType::LEFT_BRACE, "Expected '{' after enum name");
    std::vector<std::pair<std::string, int>> members;
    int nextVal = 0;
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        Token m = consume(TokenType::IDENTIFIER, "Expected enum member name");
        int val = nextVal;
        if (match(TokenType::EQUALS)) {
            auto lit = parseExpression();
            // evaluate constant at parse time if NumberLiteral
            if (!foldConstInt(lit.get(), val))
                throw std::runtime_error("Enum member value must be a constant integer (e.g. 5, -1, 1 << 3)");
        }
        members.emplace_back(m.lexeme, val);
        nextVal = val + 1;
        match(TokenType::COMMA);  // optional
    }
    consume(TokenType::RIGHT_BRACE, "Expected '}' after enum body");
    return std::make_unique<EnumStmt>(name.lexeme, std::move(members));
}

std::unique_ptr<Stmt> Parser::parseStructStmt() {
    Token name = consume(TokenType::IDENTIFIER, "Expected struct name");
    consume(TokenType::LEFT_BRACE, "Expected '{' after struct name");
    std::vector<std::string> fields;
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        fields.push_back(consume(TokenType::IDENTIFIER, "Expected field name").lexeme);
        match(TokenType::COMMA);
    }
    consume(TokenType::RIGHT_BRACE, "Expected '}' after struct body");
    return std::make_unique<StructStmt>(name.lexeme, std::move(fields));
}

std::unique_ptr<Stmt> Parser::parseNamespaceStmt() {
    Token name = consume(TokenType::IDENTIFIER, "Expected namespace name");
    consume(TokenType::LEFT_BRACE, "Expected '{' after namespace name");
    std::vector<std::unique_ptr<Stmt>> body;
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        auto s = parseStatement();
        if (s) body.push_back(std::move(s));
        else advance();
    }
    consume(TokenType::RIGHT_BRACE, "Expected '}' after namespace body");
    return std::make_unique<NamespaceStmt>(name.lexeme, std::move(body));
}

std::unique_ptr<Stmt> Parser::parseUsingStmt() {
    Token alias = consume(TokenType::IDENTIFIER, "Expected alias name after 'using'");
    consume(TokenType::EQUALS, "Expected '=' in using declaration");
    Token target = consume(TokenType::IDENTIFIER, "Expected target name after '='");
    return std::make_unique<UsingStmt>(alias.lexeme, target.lexeme);
}

std::unique_ptr<Stmt> Parser::parseYieldStmt() {
    if (check(TokenType::END_OF_FILE) || check(TokenType::RIGHT_BRACE) ||
        peek().line != previous().line)
        return std::make_unique<YieldStmt>(nullptr);
    auto v = parseExpression();
    return std::make_unique<YieldStmt>(std::move(v));
}

std::unique_ptr<Stmt> Parser::parseConstStmt() {
    // const name = value
    Token name = consume(TokenType::IDENTIFIER, "Expected name after 'const'");
    consume(TokenType::EQUALS, "Expected '=' after const name");
    auto value = parseExpression();
    if (!value) throw std::runtime_error("Missing value in const declaration");
    return std::make_unique<AssignmentStmt>(name.lexeme, std::move(value), true);
}


std::unique_ptr<Stmt> Parser::parseWithStmt() {
    // with expr as name { body }
    auto resource = parseExpression();
    if (!resource) throw std::runtime_error("Missing resource expression after 'with'");
    consume(TokenType::KEYWORD_AS, "Expected 'as' in with statement");
    Token name = consume(TokenType::IDENTIFIER, "Expected name after 'as'");
    auto body = parseBlock();
    return std::make_unique<WithStmt>(std::move(resource), name.lexeme, std::move(body));
}

std::unique_ptr<Stmt> Parser::parseDeferStmt() {
    auto body = parseStatement();
    if (!body) throw std::runtime_error("Missing statement after 'defer'");
    return std::make_unique<DeferStmt>(std::move(body));
}

std::unique_ptr<Expr> Parser::parseLambdaExpr() {
    // already consumed 'fn'
    consume(TokenType::LEFT_PAREN, "Expected '(' after 'fn' in lambda");
    std::vector<std::string> params;
    std::vector<std::unique_ptr<Expr>> defaults;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            params.push_back(consume(TokenType::IDENTIFIER, "Expected parameter name").lexeme);
            if (match(TokenType::EQUALS)) {
                auto d = parseExpression();
                defaults.push_back(std::move(d));
            } else {
                defaults.push_back(nullptr);
            }
        } while (match(TokenType::COMMA));
    }
    consume(TokenType::RIGHT_PAREN, "Expected ')' after lambda params");
    auto body = parseBlock();
    return std::make_unique<LambdaExpr>(std::move(params), std::move(body), std::move(defaults));
}


std::unique_ptr<Stmt> Parser::parseCascadeStmt() {
    // cascade [unsafe] [name] { ... retro (...) { } ... }
    bool isUnsafe = false;
    std::string name;
    if (match(TokenType::KEYWORD_UNSAFE)) isUnsafe = true;
    if (check(TokenType::IDENTIFIER)) name = advance().lexeme;
    if (!isUnsafe && match(TokenType::KEYWORD_UNSAFE)) isUnsafe = true;
    consume(TokenType::LEFT_BRACE, "Expected '{' after cascade");

    std::vector<std::unique_ptr<Stmt>> body;
    std::unique_ptr<RetroClause> retro;

    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        if (match(TokenType::KEYWORD_RETRO)) {
            auto clause = std::make_unique<RetroClause>();
            if (match(TokenType::LEFT_PAREN)) {
                if (!check(TokenType::RIGHT_PAREN)) {
                    do {
                        clause->errorNames.push_back(
                            consume(TokenType::IDENTIFIER, "Expected error name in retro(...)").lexeme);
                    } while (match(TokenType::COMMA));
                }
                consume(TokenType::RIGHT_PAREN, "Expected ')' after retro error list");
            }
            clause->body = parseBlock();
            retro = std::move(clause);
        } else {
            auto s = parseStatement();
            if (s) body.push_back(std::move(s));
            else advance();
        }
    }
    consume(TokenType::RIGHT_BRACE, "Expected '}' to close cascade");
    return std::make_unique<CascadeStmt>(std::move(name), std::move(body), std::move(retro), isUnsafe);
}

} // namespace luin