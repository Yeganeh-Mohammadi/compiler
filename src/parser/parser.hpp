#pragma once
#include <string>
#include <vector>

#include "../ast/ast.hpp"
#include "../common/diagnostics.hpp"
#include "../lexer/token.hpp"

namespace minorb {

// تحلیلگر نحوی بازگشتی نزولی (LL(1) به‌علاوهٔ یک lookahead محلی برای اعلان محلی)
// بازیابی خطا: panic mode با نقاط همگام‌سازی ; } if for return print و شروع اعلان
class Parser {
public:
    // توضیحات و توکن‌های INVALID (که لکسر قبلاً گزارش کرده) فیلتر می‌شوند
    Parser(std::vector<Token> tokens, Diagnostics& diag);

    // همیشه یک Program برمی‌گرداند، حتی اگر خطا باشد
    NodePtr parseProgram();

private:
    struct ParseError {};  // برای پرش به نقطهٔ بازیابی

    std::vector<Token> toks_;
    size_t pos_ = 0;
    Diagnostics& diag_;

    // ---- ابزارهای کمکی توکن ----
    const Token& peek(size_t ahead = 0) const;
    bool atEnd() const { return peek().type == TokenType::Eof; }
    Token advance();
    bool checkSym(const char* s, size_t ahead = 0) const;
    bool checkKw(const char* s) const;
    bool matchSym(const char* s);
    bool matchKw(const char* s);
    Token expectSym(const char* s, const std::string& context);
    Token expectIdent(const std::string& context);
    [[noreturn]] void fail(const std::string& msg);
    static std::string describe(const Token& t);
    static NodePtr make(NodeKind k, std::string text, const SourceLocation& loc);

    // ---- بازیابی خطا ----
    void synchronizeStmt();
    void synchronizeTop();

    // ---- گرامر ----
    NodePtr parseDeclaration();
    NodePtr parseVarRest(const Token& name);
    NodePtr parseFunctionRest(const Token& name);
    NodePtr parseInitializer();
    NodePtr parseType();
    NodePtr parseReturnType();
    NodePtr parseBlock();
    NodePtr parseStatement();
    NodePtr parseIf();
    NodePtr parseFor();
    NodePtr parseReturn();
    NodePtr parsePrint();
    NodePtr parseExprStmt();

    NodePtr parseExpr();
    NodePtr parseAssignment();
    NodePtr parseLogicOr();
    NodePtr parseLogicAnd();
    NodePtr parseComparison();
    NodePtr parseAdditive();
    NodePtr parseMultiplicative();
    NodePtr parsePower();
    NodePtr parseUnary();
    NodePtr parsePostfix();
    NodePtr parsePrimary();
};

}  // namespace minorb
