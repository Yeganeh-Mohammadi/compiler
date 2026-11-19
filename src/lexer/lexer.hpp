#pragma once
#include <string>
#include <unordered_set>
#include <vector>

#include "../common/diagnostics.hpp"
#include "token.hpp"

namespace minorb {

// تحلیلگر لغوی دستی (scanner مبتنی بر حالت‌ها = DFA دستی)
// خروجی شامل توضیحات هم هست (برای رنگ‌آمیزی)؛ parser آن‌ها را فیلتر می‌کند.
class Lexer {
public:
    Lexer(std::string source, std::string filename, Diagnostics& diag);

    // همهٔ توکن‌ها را تا EOF تولید می‌کند. هرگز متوقف نمی‌شود.
    std::vector<Token> tokenize();

    // حذف توضیحات برای parser
    static std::vector<Token> withoutComments(const std::vector<Token>& toks);

private:
    std::string src_;
    std::string file_;
    Diagnostics& diag_;
    size_t pos_ = 0;
    int line_ = 1;
    int col_ = 1;

    bool atEnd() const { return pos_ >= src_.size(); }
    char peek(size_t ahead = 0) const {
        return pos_ + ahead < src_.size() ? src_[pos_ + ahead] : '\0';
    }
    char advance();
    SourceLocation here() const { return {file_, line_, col_}; }
    Token make(TokenType t, size_t startOff, const SourceLocation& loc) const;

    void skipWhitespace();
    Token scanIdentifierOrKeyword();
    Token scanNumber();
    Token scanString();
    Token scanChar();
    Token scanLineComment();
    Token scanBlockComment();
    Token scanOperatorOrDelimiter();
    Token scanInvalidChar();
    static const std::unordered_set<std::string>& keywords();
};

}  // namespace minorb
