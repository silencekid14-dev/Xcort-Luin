#include "Lexer.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace luin {

Lexer::Lexer(std::string source)
    : m_source(std::move(source)) {}

std::vector<Token> Lexer::scanTokens() {
    while (!isAtEnd()) {
        m_start = m_current;
        scanToken();
    }

    m_tokens.emplace_back(TokenType::END_OF_FILE, "", m_line);
    return m_tokens;
}

void Lexer::scanToken() {
    char c = advance();

    switch (c) {
        case ' ': case '\r': case '\t': break;
        case '\n': m_line++; break;

        case '#':
            // A comment goes until the end of the line.
            while (peek() != '\n' && !isAtEnd()) {
                advance();
            }
            break;

        case '(': addToken(TokenType::LEFT_PAREN);    break;
        case ')': addToken(TokenType::RIGHT_PAREN);   break;
        case ':': addToken(TokenType::COLON);         break;
        case ',': addToken(TokenType::COMMA);         break;
        case '{': addToken(TokenType::LEFT_BRACE);    break;
        case '}': addToken(TokenType::RIGHT_BRACE);   break;
        case '[': addToken(TokenType::LEFT_BRACKET);  break;
        case ']': addToken(TokenType::RIGHT_BRACKET); break;
        case '.': addToken(TokenType::DOT);           break;
        case '?': addToken(TokenType::QUESTION);      break;
        case '@': addToken(TokenType::AT);            break;
        case '~': addToken(TokenType::TILDE);         break;
        case '^': addToken(TokenType::CARET);         break;
        case '&': addToken(TokenType::AMPERSAND);     break;
        case '|': addToken(TokenType::PIPE);          break;

        case '%':
            if (match('=')) addToken(TokenType::PERCENT_EQUAL, "%=");
            else            addToken(TokenType::PERCENT, "%");
            break;

        case '+':
            if (match('+'))      addToken(TokenType::PLUS_PLUS, "++");
            else if (match('=')) addToken(TokenType::PLUS_EQUAL, "+=");
            else                 addToken(TokenType::PLUS, "+");
            break;

        case '-':
            if (match('-'))      addToken(TokenType::MINUS_MINUS, "--");
            else if (match('=')) addToken(TokenType::MINUS_EQUAL, "-=");
            else                 addToken(TokenType::MINUS, "-");
            break;

        case '*':
            if (match('=')) addToken(TokenType::STAR_EQUAL, "*=");
            else            addToken(TokenType::STAR, "*");
            break;

        case '/':
            if (match('/')) {
                if (match('=')) addToken(TokenType::SLASH_SLASH_EQUAL, "//=");
                else            addToken(TokenType::SLASH_SLASH, "//");
            }
            else if (match('=')) addToken(TokenType::SLASH_EQUAL, "/=");
            else                 addToken(TokenType::SLASH, "/");
            break;

        case '=':
            if (match('=')) addToken(TokenType::EQUAL_EQUAL, "==");
            else            addToken(TokenType::EQUALS, "=");
            break;

        case '>':
            if (match('='))      addToken(TokenType::GREATER_EQUAL, ">=");
            else if (match('>')) addToken(TokenType::STREAM_IN, ">>"); // ask >> and bitwise >>
            else                 addToken(TokenType::GREATER, ">");
            break;

        case '<':
            if (match('=')) {
                if (match('>')) addToken(TokenType::SPACESHIP, "<=>");
                else            addToken(TokenType::LESS_EQUAL, "<=");
            } else if (match('<')) {
                addToken(TokenType::LESS_LESS, "<<");
            } else {
                addToken(TokenType::LESS, "<");
            }
            break;

        case '!':
            if (match('=')) addToken(TokenType::BANG_EQUAL, "!=");
            else            addToken(TokenType::BANG, "!");
            break;

        case '"': stringLiteral(); break;

        default:
            if (c == 'f' && peek() == '"') {
                fStringLiteral();
            } else if (std::isdigit(static_cast<unsigned char>(c))) {
                numberLiteral();
            } else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                identifierOrKeyword();
            } else {
                addToken(TokenType::UNKNOWN, std::string(1, c));
            }
            break;
    }
}

void Lexer::addToken(TokenType type) {
    addToken(type, m_source.substr(m_start, m_current - m_start));
}

void Lexer::addToken(TokenType type, const std::string& lexeme) {
    m_tokens.emplace_back(type, lexeme, m_line);
}

char Lexer::advance() { return m_source[m_current++]; }
char Lexer::peek() const { return isAtEnd() ? '\0' : m_source[m_current]; }
char Lexer::peekNext() const {
    if (m_current + 1 >= m_source.size()) return '\0';
    return m_source[m_current + 1];
}
bool Lexer::match(char expected) {
    if (isAtEnd()) return false;
    if (m_source[m_current] != expected) return false;
    m_current++;
    return true;
}
bool Lexer::isAtEnd() const { return m_current >= m_source.size(); }

void Lexer::stringLiteral() {
    while (peek() != '"' && !isAtEnd()) {
        if (peek() == '\\' && !isAtEnd()) {
            advance(); // consume the backslash so the escaped char (even a '"') isn't
                       // mistaken for the closing quote or a newline miscount
            if (isAtEnd()) break;
            if (peek() == '\n') m_line++;
            advance();
            continue;
        }
        if (peek() == '\n') m_line++;
        advance();
    }

    if (isAtEnd()) {
        std::string raw = m_source.substr(m_start + 1, m_current - m_start - 1);
        addToken(TokenType::STRING_LITERAL, unescape(raw));
        return;
    }

    advance(); // closing quote
    std::string raw = m_source.substr(m_start + 1, m_current - m_start - 2);
    addToken(TokenType::STRING_LITERAL, unescape(raw));
}

void Lexer::fStringLiteral() {
    advance(); // the opening '"'

    // Inside {...} a '"' starts a nested string (so f"{d["k"]}" and f"{"}"}" work) and braces
    // nest. Old style f"{d[\"k\"]}" keeps working because the backslash rule runs first.
    int depth = 0;
    while (!isAtEnd()) {
        char ch = peek();
        if (ch == '\\') {
            advance(); // consume the backslash
            if (isAtEnd()) break;
            if (peek() == '\n') m_line++;
            advance();
            continue;
        }
        if (depth == 0) {
            if (ch == '"') break;                                    // end of the f-string
            if (ch == '{') {
                if (peekNext() == '{') { advance(); advance(); continue; }   // '{{' literal
                depth = 1; advance(); continue;
            }
        } else {
            if (ch == '"') {
                // nested string literal: skip to its closing quote on this line; if there is
                // none, treat this quote as the end of the f-string (old behaviour).
                size_t save = m_current;
                int saveLine = m_line;
                advance();
                while (!isAtEnd() && peek() != '"' && peek() != '\n') {
                    if (peek() == '\\') { advance(); if (isAtEnd()) break; }
                    advance();
                }
                if (!isAtEnd() && peek() == '"') { advance(); continue; }
                m_current = save; m_line = saveLine;
                break;
            }
            if (ch == '{') depth++;
            else if (ch == '}') depth--;
        }
        if (ch == '\n') m_line++;
        advance();
    }

    if (isAtEnd()) {
        std::string raw = m_source.substr(m_start + 2, m_current - m_start - 2);
        addToken(TokenType::F_STRING, unescape(raw));
        return;
    }

    advance(); // closing quote
    std::string raw = m_source.substr(m_start + 2, m_current - m_start - 3);
    addToken(TokenType::F_STRING, unescape(raw));
}

// Turns backslash escape sequences (\n, \t, \r, \", \\) into their real
// characters. Interpolation braces { } in f-strings are untouched since
// they don't involve a backslash.
std::string Lexer::unescape(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\\' && i + 1 < raw.size()) {
            char next = raw[i + 1];
            switch (next) {
                case 'n':  out += '\n'; break;
                case 't':  out += '\t'; break;
                case 'r':  out += '\r'; break;
                case '"':  out += '"';  break;
                case '\\': out += '\\'; break;
                default:   out += next; break; // unknown escape: keep the literal char
            }
            ++i; // skip the escaped character
        } else {
            out += raw[i];
        }
    }
    return out;
}

void Lexer::numberLiteral() {
    // 0x1F (hex), 0b1010 (binary), 0o17 (octal). The token keeps a plain decimal lexeme,
    // so the parser needs no changes. A prefix only counts when a valid digit follows it.
    if (m_source[m_start] == '0') {
        char p = peek();
        int base = 0;
        if (p == 'x' || p == 'X') base = 16;
        else if (p == 'b' || p == 'B') base = 2;
        else if (p == 'o' || p == 'O') base = 8;
        if (base != 0) {
            auto digitVal = [](char ch) -> int {
                if (ch >= '0' && ch <= '9') return ch - '0';
                if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
                if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
                return 99;
            };
            if (digitVal(peekNext()) < base) {
                advance(); // x / b / o
                unsigned long long value = 0;
                bool tooBig = false;
                while (digitVal(peek()) < base || peek() == '_') {
                    char ch = advance();
                    if (ch == '_') continue;                       // 0xFF_FF digit separator
                    value = value * base + digitVal(ch);
                    if (value > 2147483647ULL) tooBig = true;
                }
                addToken(TokenType::NUMBER, tooBig ? std::string("99999999999")   // parser reports "too large"
                                                   : std::to_string(value));
                return;
            }
        }
    }

    while (std::isdigit(static_cast<unsigned char>(peek())) || peek() == '_') {
        advance();
    }

    bool isFloat = false;
    if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peekNext()))) {
        isFloat = true;
        advance(); // consume '.'
        while (std::isdigit(static_cast<unsigned char>(peek())) || peek() == '_') {
            advance();
        }
    }

    std::string text = m_source.substr(m_start, m_current - m_start);
    text.erase(std::remove(text.begin(), text.end(), '_'), text.end());   // 1_000_000
    addToken(isFloat ? TokenType::FLOAT : TokenType::NUMBER, text);
}

void Lexer::identifierOrKeyword() {
    while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') {
        advance();
    }

    std::string lexeme = m_source.substr(m_start, m_current - m_start);

    if (lexeme == "show")       addToken(TokenType::KEYWORD_SHOW, lexeme);
    else if (lexeme == "ask")   addToken(TokenType::KEYWORD_ASK, lexeme);
    else if (lexeme == "if")    addToken(TokenType::KEYWORD_IF, lexeme);
    else if (lexeme == "elf")   addToken(TokenType::KEYWORD_ELF, lexeme);
    else if (lexeme == "els" || lexeme == "else") addToken(TokenType::KEYWORD_ELS, lexeme);
    else if (lexeme == "while") addToken(TokenType::KEYWORD_WHILE, lexeme);
    else if (lexeme == "for")   addToken(TokenType::KEYWORD_FOR, lexeme);
    else if (lexeme == "loop")  addToken(TokenType::KEYWORD_LOOP, lexeme);
    else if (lexeme == "sloop") addToken(TokenType::KEYWORD_SLOOP, lexeme);
    else if (lexeme == "fn")    addToken(TokenType::KEYWORD_FN, lexeme);
    else if (lexeme == "cls")   addToken(TokenType::KEYWORD_CLS, lexeme);
    else if (lexeme == "rtn")   addToken(TokenType::KEYWORD_RTN, lexeme);
    else if (lexeme == "self")  addToken(TokenType::KEYWORD_SELF, lexeme);
    else if (lexeme == "try")   addToken(TokenType::KEYWORD_TRY, lexeme);
    else if (lexeme == "import") addToken(TokenType::KEYWORD_IMPORT, lexeme);
    else if (lexeme == "in")    addToken(TokenType::KEYWORD_IN, lexeme);
    else if (lexeme == "switch") addToken(TokenType::KEYWORD_SWITCH, lexeme);
    else if (lexeme == "case")  addToken(TokenType::KEYWORD_CASE, lexeme);
    else if (lexeme == "default") addToken(TokenType::KEYWORD_DEFAULT, lexeme);
    else if (lexeme == "const") addToken(TokenType::KEYWORD_CONST, lexeme);
    else if (lexeme == "and")   addToken(TokenType::KEYWORD_AND, lexeme);
    else if (lexeme == "or")    addToken(TokenType::KEYWORD_OR, lexeme);
    else if (lexeme == "null")  addToken(TokenType::KEYWORD_NULL, lexeme);
    else if (lexeme == "enum")  addToken(TokenType::KEYWORD_ENUM, lexeme);
    else if (lexeme == "struct") addToken(TokenType::KEYWORD_STRUCT, lexeme);
    else if (lexeme == "ns")    addToken(TokenType::KEYWORD_NS, lexeme);
    else if (lexeme == "match") addToken(TokenType::KEYWORD_MATCH, lexeme);
    else if (lexeme == "yield") addToken(TokenType::KEYWORD_YIELD, lexeme);
    else if (lexeme == "using") addToken(TokenType::KEYWORD_USING, lexeme);
    else if (lexeme == "static") addToken(TokenType::KEYWORD_STATIC, lexeme);
    else if (lexeme == "override") addToken(TokenType::KEYWORD_OVERRIDE, lexeme);
    else if (lexeme == "final") addToken(TokenType::KEYWORD_FINAL, lexeme);
    else if (lexeme == "with")  addToken(TokenType::KEYWORD_WITH, lexeme);
    else if (lexeme == "defer") addToken(TokenType::KEYWORD_DEFER, lexeme);
    else if (lexeme == "as")    addToken(TokenType::KEYWORD_AS, lexeme);
    else if (lexeme == "auto")  addToken(TokenType::KEYWORD_AUTO, lexeme);
    else if (lexeme == "constexpr") addToken(TokenType::KEYWORD_CONSTEXPR, lexeme);
    else if (lexeme == "inline") addToken(TokenType::KEYWORD_INLINE, lexeme);
    else if (lexeme == "friend") addToken(TokenType::KEYWORD_FRIEND, lexeme);
    else if (lexeme == "move")  addToken(TokenType::KEYWORD_MOVE, lexeme);
    else if (lexeme == "some")  addToken(TokenType::KEYWORD_SOME, lexeme);
    else if (lexeme == "none")  addToken(TokenType::KEYWORD_NONE, lexeme);
    else if (lexeme == "either") addToken(TokenType::KEYWORD_EITHER, lexeme);
    else if (lexeme == "fold")  addToken(TokenType::KEYWORD_FOLD, lexeme);
    else if (lexeme == "cascade") addToken(TokenType::KEYWORD_CASCADE, lexeme);
    else if (lexeme == "retro") addToken(TokenType::KEYWORD_RETRO, lexeme);
    else if (lexeme == "commit") addToken(TokenType::KEYWORD_COMMIT, lexeme);
    else if (lexeme == "unsafe") addToken(TokenType::KEYWORD_UNSAFE, lexeme);
    else if (lexeme == "true")  addToken(TokenType::KW_TRUE, lexeme);
    else if (lexeme == "false") addToken(TokenType::KW_FALSE, lexeme);
    else                        addToken(TokenType::IDENTIFIER, lexeme);
}

} // namespace luin