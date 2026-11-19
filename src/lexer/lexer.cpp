#include "lexer.hpp"

#include <cctype>

namespace minorb {

namespace {
bool isIdentStart(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}
bool isIdentPart(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}
bool isDigit(char c) { return c >= '0' && c <= '9'; }
}  // namespace

const std::unordered_set<std::string>& Lexer::keywords() {
    // true و false هم اینجا هستند؛ بعد از تشخیص به BoolLiteral تبدیل می‌شوند
    static const std::unordered_set<std::string> kw = {
        "array",   "boolean", "char",  "else",  "false", "for",
        "function", "if",     "integer", "print", "return", "string",
        "true",    "void",    "while"};
    return kw;
}

Lexer::Lexer(std::string source, std::string filename, Diagnostics& diag)
    : src_(std::move(source)), file_(std::move(filename)), diag_(diag) {}

char Lexer::advance() {
    char c = src_[pos_++];
    if (c == '\n') {
        ++line_;
        col_ = 1;
    } else {
        ++col_;
    }
    return c;
}

Token Lexer::make(TokenType t, size_t startOff, const SourceLocation& loc) const {
    Token tok;
    tok.type = t;
    tok.lexeme = src_.substr(startOff, pos_ - startOff);
    tok.loc = loc;
    tok.offset = startOff;
    tok.length = pos_ - startOff;
    return tok;
}

void Lexer::skipWhitespace() {
    while (!atEnd()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v')
            advance();
        else
            break;
    }
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> out;
    for (;;) {
        skipWhitespace();
        if (atEnd()) break;
        char c = peek();
        if (isIdentStart(c)) {
            out.push_back(scanIdentifierOrKeyword());
        } else if (isDigit(c)) {
            out.push_back(scanNumber());
        } else if (c == '"') {
            out.push_back(scanString());
        } else if (c == '\'') {
            out.push_back(scanChar());
        } else if (c == '/' && peek(1) == '/') {
            out.push_back(scanLineComment());
        } else if (c == '/' && peek(1) == '*') {
            out.push_back(scanBlockComment());
        } else {
            Token t = scanOperatorOrDelimiter();
            out.push_back(std::move(t));
        }
    }
    Token eof;
    eof.type = TokenType::Eof;
    eof.loc = here();
    eof.offset = pos_;
    out.push_back(eof);
    return out;
}

std::vector<Token> Lexer::withoutComments(const std::vector<Token>& toks) {
    std::vector<Token> r;
    for (const auto& t : toks)
        if (t.type != TokenType::LineComment && t.type != TokenType::BlockComment)
            r.push_back(t);
    return r;
}

// [a-zA-Z_][a-zA-Z0-9_]*  ؛ سپس بررسی جدول کلمات کلیدی (اولویت کلمهٔ کلیدی)
Token Lexer::scanIdentifierOrKeyword() {
    size_t start = pos_;
    SourceLocation loc = here();
    while (!atEnd() && isIdentPart(peek())) advance();
    Token t = make(TokenType::Identifier, start, loc);
    if (t.lexeme.size() > 256)
        diag_.error(loc, "identifier longer than 256 characters");
    if (keywords().count(t.lexeme)) {
        t.type = (t.lexeme == "true" || t.lexeme == "false") ? TokenType::BoolLiteral
                                                              : TokenType::Keyword;
    }
    return t;
}

// [0-9]+  (علامت در parser به‌عنوان عملگر یونری مدیریت می‌شود)
Token Lexer::scanNumber() {
    size_t start = pos_;
    SourceLocation loc = here();
    while (!atEnd() && isDigit(peek())) advance();
    return make(TokenType::IntLiteral, start, loc);
}

Token Lexer::scanString() {
    size_t start = pos_;
    SourceLocation loc = here();
    advance();  // "
    bool closed = false;
    while (!atEnd()) {
        char c = peek();
        if (c == '"') {
            advance();
            closed = true;
            break;
        }
        if (c == '\n') break;  // رشته نباید از خط عبور کند
        if (c == '\\') {
            // در B-Minor بعد از \ هر کاراکتری مجاز است (\n خط جدید، \0 تهی،
            // و بقیه خود همان کاراکتر)
            advance();
            if (atEnd() || peek() == '\n') break;
            advance();
            continue;
        }
        advance();
    }
    if (!closed) {
        diag_.error(loc, "unterminated string literal");
        return make(TokenType::Invalid, start, loc);
    }
    Token t = make(TokenType::StringLiteral, start, loc);
    if (t.lexeme.size() > 258)  // ۲۵۶ کاراکتر به‌علاوهٔ دو گیومه
        diag_.error(loc, "string literal longer than 256 characters");
    return t;
}

// 'a'  یا  '\n'
Token Lexer::scanChar() {
    size_t start = pos_;
    SourceLocation loc = here();
    advance();  // '
    bool ok = false;
    if (!atEnd() && peek() != '\n' && peek() != '\'') {
        if (peek() == '\\') {
            advance();
            if (!atEnd() && peek() != '\n') {
                advance();
                if (peek() == '\'') {
                    advance();
                    ok = true;
                }
            }
        } else {
            advance();
            if (peek() == '\'') {
                advance();
                ok = true;
            }
        }
    }
    if (!ok) {
        diag_.error(loc, "malformed character literal");
        // بازیابی: از ابتدای literal دوباره شروع می‌کنیم. اگر در همان خط ' بسته‌کننده
        // وجود دارد، کل 'ab' یک توکن INVALID است؛ وگرنه فقط خود ' مصرف می‌شود
        // تا ; یا کاراکترهای بعدی برای parser سالم بمانند.
        size_t i = start + 1;
        while (i < src_.size() && src_[i] != '\n' && src_[i] != '\'') ++i;
        bool hasClose = i < src_.size() && src_[i] == '\'';
        size_t target = hasClose ? i + 1 : start + 1;
        while (pos_ > target) {  // برگرداندن (هیچ \n ای مصرف نشده)
            --pos_;
            --col_;
        }
        while (pos_ < target) advance();
        return make(TokenType::Invalid, start, loc);
    }
    return make(TokenType::CharLiteral, start, loc);
}

Token Lexer::scanLineComment() {
    size_t start = pos_;
    SourceLocation loc = here();
    while (!atEnd() && peek() != '\n') advance();
    return make(TokenType::LineComment, start, loc);
}

Token Lexer::scanBlockComment() {
    size_t start = pos_;
    SourceLocation loc = here();
    advance();  // /
    advance();  // *
    bool closed = false;
    while (!atEnd()) {
        if (peek() == '*' && peek(1) == '/') {
            advance();
            advance();
            closed = true;
            break;
        }
        advance();
    }
    if (!closed) {
        diag_.error(loc, "unterminated block comment");
        return make(TokenType::Invalid, start, loc);
    }
    return make(TokenType::BlockComment, start, loc);
}

// طولانی‌ترین تطبیق: اول دوکاراکتری‌ها، بعد تک‌کاراکتری‌ها
Token Lexer::scanOperatorOrDelimiter() {
    size_t start = pos_;
    SourceLocation loc = here();
    char c = peek();
    char n = peek(1);

    // عملگرهای دوکاراکتری
    if ((c == '+' && n == '+') || (c == '-' && n == '-') || (c == '&' && n == '&') ||
        (c == '|' && n == '|') || (c == '<' && n == '=') || (c == '>' && n == '=') ||
        (c == '=' && n == '=') || (c == '!' && n == '=')) {
        advance();
        advance();
        return make(TokenType::Operator, start, loc);
    }
    switch (c) {
        case '+': case '-': case '*': case '/': case '%': case '^':
        case '!': case '<': case '>': case '=':
            advance();
            return make(TokenType::Operator, start, loc);
        case '(': case ')': case '[': case ']': case '{': case '}':
        case ',': case ';': case ':':
            advance();
            return make(TokenType::Delimiter, start, loc);
        default:
            return scanInvalidChar();
    }
}

// کاراکتر ناشناس: INVALID می‌سازد، خطا ثبت می‌کند و از آن رد می‌شود
Token Lexer::scanInvalidChar() {
    size_t start = pos_;
    SourceLocation loc = here();
    advance();
    Token t = make(TokenType::Invalid, start, loc);
    diag_.error(loc, "invalid character '" + t.lexeme + "'");
    return t;
}

}  // namespace minorb
