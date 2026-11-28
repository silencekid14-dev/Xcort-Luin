#ifndef LUIN_TOKEN_H
#define LUIN_TOKEN_H

#include <string>
#include <ostream>

namespace luin {

enum class TokenType {
    // Keywords
    KEYWORD_SHOW,
    KEYWORD_ASK,
    KEYWORD_IF,
    KEYWORD_ELF,
    KEYWORD_ELS,
    KEYWORD_WHILE,
    KEYWORD_FOR,
    KEYWORD_LOOP,
    KEYWORD_SLOOP,
    KEYWORD_FN,
    KEYWORD_CLS,
    KEYWORD_RTN,
    KEYWORD_SELF,
    KEYWORD_TRY,
    KEYWORD_IMPORT,
    KEYWORD_IN,
    KEYWORD_SWITCH,
    KEYWORD_CASE,
    KEYWORD_DEFAULT,
    KEYWORD_CONST,          // v2.6
    KEYWORD_AND,            // v2.6 short-circuit
    KEYWORD_OR,             // v2.6 short-circuit
    KEYWORD_NULL,           // v2.6
    KEYWORD_ENUM,           // v2.6+
    KEYWORD_STRUCT,         // v2.6+
    KEYWORD_NS,             // v2.6+ namespaces
    KEYWORD_MATCH,          // v2.6+ pattern matching
    KEYWORD_YIELD,          // v2.6+ generators
    KEYWORD_USING,          // v2.6+ alias
    KEYWORD_STATIC,         // v2.6+ static members
    KEYWORD_OVERRIDE,       // v2.6+
    KEYWORD_FINAL,          // v2.6+
    KEYWORD_WITH,           // RAII with
    KEYWORD_DEFER,          // defer cleanup
    KEYWORD_AS,             // with ... as
    KEYWORD_AUTO,           // auto
    KEYWORD_CONSTEXPR,      // constexpr
    KEYWORD_INLINE,         // inline hint
    KEYWORD_FRIEND,         // friend
    KEYWORD_MOVE,           // move()
    KEYWORD_SOME,           // optional some(x)
    KEYWORD_NONE,           // optional none
    KEYWORD_EITHER,         // variant either
    KEYWORD_FOLD,           // fold builtin keyword optional
    KEYWORD_CASCADE,        // temporal cascade block
    KEYWORD_RETRO,          // rollback handler
    KEYWORD_COMMIT,
    KEYWORD_UNSAFE,         // cascade unsafe (no deep isolation)
         // accept mutations inside cascade
    AT,                  // @ attributes
    SPACESHIP,              // <=>


    // Literal keywords
    KW_TRUE,
    KW_FALSE,

    // Identifiers and literals
    IDENTIFIER,
    STRING_LITERAL,
    F_STRING,
    NUMBER,
    FLOAT,

    // Operators
    PLUS,
    MINUS,
    STAR,
    SLASH,
    PERCENT,
    EQUAL_EQUAL,
    BANG_EQUAL,
    GREATER,
    GREATER_EQUAL,
    LESS,
    LESS_EQUAL,

    // v2.6 operators
    PLUS_EQUAL,             // +=
    MINUS_EQUAL,            // -=
    STAR_EQUAL,             // *=
    SLASH_EQUAL,            // /=
    PERCENT_EQUAL,          // %=
    PLUS_PLUS,              // ++
    MINUS_MINUS,            // --
    AMPERSAND,              // &
    PIPE,                   // |
    CARET,                  // ^
    TILDE,                  // ~
    LESS_LESS,              // <<
    GREATER_GREATER,        // >>  (also STREAM_IN kept for compatibility)
    QUESTION,               // ?
    BANG,                   // !

    // Assignment and grouping
    EQUALS,
    LEFT_PAREN,
    RIGHT_PAREN,
    COMMA,
    COLON,
    LEFT_BRACE,
    RIGHT_BRACE,
    LEFT_BRACKET,
    RIGHT_BRACKET,
    DOT,

    // Input stream (legacy name kept)
    STREAM_IN,              // >>

    // Special
    END_OF_FILE,
    UNKNOWN,

    // Added after v2.6: appended at the end so the numeric ids of every older token
    // (and therefore old .sxc files) stay valid.
    SLASH_SLASH,            // //   integer division
    SLASH_SLASH_EQUAL       // //=
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;

    Token(TokenType type, std::string lexeme, int line)
        : type(type), lexeme(std::move(lexeme)), line(line) {}

    std::string toString() const;
};

std::ostream& operator<<(std::ostream& os, const Token& token);

// Stable names for token types (used by the .sxc v2 format, which stores names instead of
// raw enum numbers so compiled files survive new tokens being added).
std::string tokenTypeToString(TokenType type);
bool tokenTypeFromString(const std::string& name, TokenType& out);

} // namespace luin

#endif // LUIN_TOKEN_H
