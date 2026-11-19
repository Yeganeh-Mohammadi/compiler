#pragma once
#include <string>

#include "../common/source_location.hpp"

namespace minorb {

enum class TokenType {
    // دسته‌های کلی
    Keyword,
    Identifier,
    IntLiteral,
    BoolLiteral,
    StringLiteral,
    CharLiteral,
    Operator,
    Delimiter,
    LineComment,
    BlockComment,
    Invalid,
    Eof
};

struct Token {
    TokenType type = TokenType::Eof;
    std::string lexeme;   // دقیقاً زیررشتهٔ منبع
    SourceLocation loc;   // شروع توکن
    // برای توکن‌های پشتیبان: اندیس آغاز و پایان در متن منبع (برای بازسازی خروجی رنگی)
    size_t offset = 0;
    size_t length = 0;
};

inline const char* tokenTypeName(TokenType t) {
    switch (t) {
        case TokenType::Keyword: return "KEYWORD";
        case TokenType::Identifier: return "IDENT";
        case TokenType::IntLiteral: return "INT";
        case TokenType::BoolLiteral: return "BOOL";
        case TokenType::StringLiteral: return "STRING";
        case TokenType::CharLiteral: return "CHAR";
        case TokenType::Operator: return "OP";
        case TokenType::Delimiter: return "DELIM";
        case TokenType::LineComment: return "LINE_COMMENT";
        case TokenType::BlockComment: return "BLOCK_COMMENT";
        case TokenType::Invalid: return "INVALID";
        case TokenType::Eof: return "EOF";
    }
    return "?";
}

}  // namespace minorb
