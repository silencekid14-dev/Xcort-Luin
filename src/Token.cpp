#include <unordered_map>
#include <stdexcept>
#include "Token.h"
#include <stdexcept>

namespace luin {

static std::string tokenTypeName(TokenType type) {
    switch (type) {
        case TokenType::KEYWORD_SHOW:      return "KEYWORD_SHOW";
        case TokenType::KEYWORD_ASK:       return "KEYWORD_ASK";
        case TokenType::KEYWORD_IF:        return "KEYWORD_IF";
        case TokenType::KEYWORD_ELF:       return "KEYWORD_ELF";
        case TokenType::KEYWORD_ELS:       return "KEYWORD_ELS";
        case TokenType::KEYWORD_WHILE:     return "KEYWORD_WHILE";
        case TokenType::KEYWORD_FOR:       return "KEYWORD_FOR";
        case TokenType::KEYWORD_LOOP:      return "KEYWORD_LOOP";
        case TokenType::KEYWORD_SLOOP:     return "KEYWORD_SLOOP";
        case TokenType::KEYWORD_FN:        return "KEYWORD_FN";
        case TokenType::KEYWORD_CLS:       return "KEYWORD_CLS";
        case TokenType::KEYWORD_RTN:       return "KEYWORD_RTN";
        case TokenType::KEYWORD_SELF:      return "KEYWORD_SELF";
        case TokenType::KEYWORD_TRY:       return "KEYWORD_TRY";
        case TokenType::KEYWORD_IMPORT:    return "KEYWORD_IMPORT";
        case TokenType::KEYWORD_IN:        return "KEYWORD_IN";
        case TokenType::KEYWORD_SWITCH:    return "KEYWORD_SWITCH";
        case TokenType::KEYWORD_CASE:      return "KEYWORD_CASE";
        case TokenType::KEYWORD_DEFAULT:   return "KEYWORD_DEFAULT";
        case TokenType::KEYWORD_CONST:     return "KEYWORD_CONST";
        case TokenType::KEYWORD_AND:       return "KEYWORD_AND";
        case TokenType::KEYWORD_OR:        return "KEYWORD_OR";
        case TokenType::KEYWORD_NULL:      return "KEYWORD_NULL";
        case TokenType::KEYWORD_ENUM:      return "KEYWORD_ENUM";
        case TokenType::KEYWORD_STRUCT:    return "KEYWORD_STRUCT";
        case TokenType::KEYWORD_NS:        return "KEYWORD_NS";
        case TokenType::KEYWORD_MATCH:     return "KEYWORD_MATCH";
        case TokenType::KEYWORD_YIELD:     return "KEYWORD_YIELD";
        case TokenType::KEYWORD_USING:     return "KEYWORD_USING";
        case TokenType::KEYWORD_STATIC:    return "KEYWORD_STATIC";
        case TokenType::KEYWORD_OVERRIDE:  return "KEYWORD_OVERRIDE";
        case TokenType::KEYWORD_FINAL:     return "KEYWORD_FINAL";
        case TokenType::KEYWORD_WITH:      return "KEYWORD_WITH";
        case TokenType::KEYWORD_DEFER:     return "KEYWORD_DEFER";
        case TokenType::KEYWORD_AS:        return "KEYWORD_AS";
        case TokenType::KEYWORD_AUTO:      return "KEYWORD_AUTO";
        case TokenType::KEYWORD_CONSTEXPR: return "KEYWORD_CONSTEXPR";
        case TokenType::KEYWORD_INLINE:    return "KEYWORD_INLINE";
        case TokenType::KEYWORD_FRIEND:    return "KEYWORD_FRIEND";
        case TokenType::KEYWORD_MOVE:      return "KEYWORD_MOVE";
        case TokenType::KEYWORD_SOME:      return "KEYWORD_SOME";
        case TokenType::KEYWORD_NONE:      return "KEYWORD_NONE";
        case TokenType::KEYWORD_EITHER:    return "KEYWORD_EITHER";
        case TokenType::KEYWORD_FOLD:      return "KEYWORD_FOLD";
        case TokenType::KEYWORD_CASCADE:   return "KEYWORD_CASCADE";
        case TokenType::KEYWORD_RETRO:     return "KEYWORD_RETRO";
        case TokenType::KEYWORD_COMMIT:    return "KEYWORD_COMMIT";
        case TokenType::KEYWORD_UNSAFE:    return "KEYWORD_UNSAFE";
        case TokenType::AT:                return "AT";
        case TokenType::SPACESHIP:         return "SPACESHIP";
        case TokenType::KW_TRUE:           return "KW_TRUE";
        case TokenType::KW_FALSE:          return "KW_FALSE";
        case TokenType::IDENTIFIER:        return "IDENTIFIER";
        case TokenType::STRING_LITERAL:    return "STRING_LITERAL";
        case TokenType::F_STRING:          return "F_STRING";
        case TokenType::NUMBER:            return "NUMBER";
        case TokenType::FLOAT:             return "FLOAT";
        case TokenType::PLUS:              return "PLUS";
        case TokenType::MINUS:             return "MINUS";
        case TokenType::STAR:              return "STAR";
        case TokenType::SLASH:             return "SLASH";
        case TokenType::SLASH_SLASH:       return "SLASH_SLASH";
        case TokenType::SLASH_SLASH_EQUAL: return "SLASH_SLASH_EQUAL";
        case TokenType::PERCENT:           return "PERCENT";
        case TokenType::EQUAL_EQUAL:       return "EQUAL_EQUAL";
        case TokenType::BANG_EQUAL:        return "BANG_EQUAL";
        case TokenType::GREATER:           return "GREATER";
        case TokenType::GREATER_EQUAL:     return "GREATER_EQUAL";
        case TokenType::LESS:              return "LESS";
        case TokenType::LESS_EQUAL:        return "LESS_EQUAL";
        case TokenType::PLUS_EQUAL:        return "PLUS_EQUAL";
        case TokenType::MINUS_EQUAL:       return "MINUS_EQUAL";
        case TokenType::STAR_EQUAL:        return "STAR_EQUAL";
        case TokenType::SLASH_EQUAL:       return "SLASH_EQUAL";
        case TokenType::PERCENT_EQUAL:     return "PERCENT_EQUAL";
        case TokenType::PLUS_PLUS:         return "PLUS_PLUS";
        case TokenType::MINUS_MINUS:       return "MINUS_MINUS";
        case TokenType::AMPERSAND:         return "AMPERSAND";
        case TokenType::PIPE:              return "PIPE";
        case TokenType::CARET:             return "CARET";
        case TokenType::TILDE:             return "TILDE";
        case TokenType::LESS_LESS:         return "LESS_LESS";
        case TokenType::GREATER_GREATER:   return "GREATER_GREATER";
        case TokenType::QUESTION:          return "QUESTION";
        case TokenType::BANG:              return "BANG";
        case TokenType::EQUALS:            return "EQUALS";
        case TokenType::LEFT_PAREN:        return "LEFT_PAREN";
        case TokenType::RIGHT_PAREN:       return "RIGHT_PAREN";
        case TokenType::COMMA:             return "COMMA";
        case TokenType::COLON:             return "COLON";
        case TokenType::LEFT_BRACE:        return "LEFT_BRACE";
        case TokenType::RIGHT_BRACE:       return "RIGHT_BRACE";
        case TokenType::LEFT_BRACKET:      return "LEFT_BRACKET";
        case TokenType::RIGHT_BRACKET:     return "RIGHT_BRACKET";
        case TokenType::DOT:               return "DOT";
        case TokenType::STREAM_IN:         return "STREAM_IN";
        case TokenType::END_OF_FILE:       return "END_OF_FILE";
        case TokenType::UNKNOWN:           return "UNKNOWN";
        default: throw std::logic_error("Unhandled TokenType");
    }
}

std::string tokenTypeToString(TokenType type) { return tokenTypeName(type); }

bool tokenTypeFromString(const std::string& name, TokenType& out) {
    static std::unordered_map<std::string, TokenType> table;
    if (table.empty()) {
        for (int v = 0; v <= static_cast<int>(TokenType::SLASH_SLASH_EQUAL); ++v) {
            try {
                TokenType t = static_cast<TokenType>(v);
                table[tokenTypeName(t)] = t;
            } catch (const std::logic_error&) { /* gap in numbering */ }
        }
    }
    auto it = table.find(name);
    if (it == table.end()) return false;
    out = it->second;
    return true;
}

std::string Token::toString() const {
    return "[line " + std::to_string(line) + "] " + tokenTypeName(type) +
           " '" + lexeme + "'";
}

std::ostream& operator<<(std::ostream& os, const Token& token) {
    os << token.toString();
    return os;
}

} // namespace luin
