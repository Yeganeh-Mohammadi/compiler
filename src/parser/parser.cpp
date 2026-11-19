#include "parser.hpp"

#include <algorithm>

namespace minorb {

// ============================ ابزارهای کمکی ============================

Parser::Parser(std::vector<Token> tokens, Diagnostics& diag) : diag_(diag) {
    for (auto& t : tokens) {
        if (t.type == TokenType::LineComment || t.type == TokenType::BlockComment) continue;
        toks_.push_back(std::move(t));
    }
    if (toks_.empty() || toks_.back().type != TokenType::Eof) {
        Token eof;
        eof.type = TokenType::Eof;
        if (!toks_.empty()) eof.loc = toks_.back().loc;
        toks_.push_back(eof);
    }
}

const Token& Parser::peek(size_t ahead) const {
    size_t i = std::min(pos_ + ahead, toks_.size() - 1);
    return toks_[i];
}

Token Parser::advance() {
    Token t = peek();
    if (!atEnd()) ++pos_;
    return t;
}

bool Parser::checkSym(const char* s, size_t ahead) const {
    const Token& t = peek(ahead);
    return (t.type == TokenType::Operator || t.type == TokenType::Delimiter) && t.lexeme == s;
}

bool Parser::checkKw(const char* s) const {
    const Token& t = peek();
    return t.type == TokenType::Keyword && t.lexeme == s;
}

bool Parser::matchSym(const char* s) {
    if (checkSym(s)) {
        advance();
        return true;
    }
    return false;
}

bool Parser::matchKw(const char* s) {
    if (checkKw(s)) {
        advance();
        return true;
    }
    return false;
}

std::string Parser::describe(const Token& t) {
    if (t.type == TokenType::Eof) return "end of file";
    return "'" + t.lexeme + "'";
}

void Parser::fail(const std::string& msg) {
    // اگر توکن فعلی یا توکن قبلی INVALID باشد، علت واقعی خطای لغوی است که لکسر
    // قبلاً گزارش کرده؛ خطای نحوی زنجیره‌ای تکراری گزارش نمی‌شود
    bool lexicalCause = peek().type == TokenType::Invalid ||
                        (pos_ > 0 && toks_[pos_ - 1].type == TokenType::Invalid);
    if (!lexicalCause) diag_.error(peek().loc, msg);
    throw ParseError{};
}

Token Parser::expectSym(const char* s, const std::string& context) {
    while (peek().type == TokenType::Invalid) advance();  // قبلاً توسط لکسر گزارش شده
    if (checkSym(s)) return advance();
    fail(std::string("expected '") + s + "' " + context + ", got " + describe(peek()));
}

Token Parser::expectIdent(const std::string& context) {
    while (peek().type == TokenType::Invalid) advance();
    if (peek().type == TokenType::Identifier) return advance();
    fail("expected identifier " + context + ", got " + describe(peek()));
}

NodePtr Parser::make(NodeKind k, std::string text, const SourceLocation& loc) {
    return std::make_unique<Node>(k, std::move(text), loc);
}

// ============================ بازیابی خطا (panic mode) ============================
// نقاط همگام‌سازی: بعد از ';' ، قبل از '}' ، قبل از کلمات کلیدی دستورها،
// و قبل از شروع یک اعلان (IDENT ':')

namespace {
bool isStmtKeyword(const Token& t) {
    if (t.type != TokenType::Keyword) return false;
    return t.lexeme == "if" || t.lexeme == "for" || t.lexeme == "return" ||
           t.lexeme == "print";
}
}  // namespace

void Parser::synchronizeStmt() {
    while (!atEnd()) {
        if (checkSym(";")) {
            advance();
            return;
        }
        // به یک '{' رسیدیم (مثلاً بعد از ')' جاافتاده): کل بلوک را با تطبیق
        // آکولادها رد می‌کنیم تا '}' آن با '}' تابع اشتباه گرفته نشود
        if (checkSym("{")) {
            int depth = 0;
            while (!atEnd()) {
                if (checkSym("{")) ++depth;
                else if (checkSym("}")) --depth;
                advance();
                if (depth == 0) break;
            }
            return;
        }
        if (checkSym("}") || isStmtKeyword(peek())) return;
        if (peek().type == TokenType::Identifier && checkSym(":", 1)) return;
        advance();
    }
}

void Parser::synchronizeTop() {
    while (!atEnd()) {
        if (checkSym(";")) {
            advance();
            return;
        }
        // خطا در سرایند تابع: کل بدنهٔ تابع را (با تطبیق آکولادها) رد کن
        if (checkSym("{")) {
            int depth = 0;
            while (!atEnd()) {
                if (checkSym("{")) ++depth;
                else if (checkSym("}")) --depth;
                advance();
                if (depth == 0) break;
            }
            return;
        }
        if (peek().type == TokenType::Identifier && checkSym(":", 1)) return;
        advance();
    }
}

// ============================ برنامه و اعلان‌ها ============================

NodePtr Parser::parseProgram() {
    auto prog = make(NodeKind::Program, "", peek().loc);
    while (!atEnd()) {
        size_t start = pos_;
        try {
            prog->children.push_back(parseDeclaration());
        } catch (const ParseError&) {
            synchronizeTop();
            if (pos_ == start) advance();  // تضمین پیشرفت
        }
    }
    return prog;
}

// declaration ::= IDENT ":" ( function_rest | var_rest )
NodePtr Parser::parseDeclaration() {
    if (peek().type != TokenType::Identifier)
        fail("expected a declaration (name ':' ...), got " + describe(peek()));
    Token name = advance();
    expectSym(":", "after declaration name");
    if (checkKw("function")) return parseFunctionRest(name);
    return parseVarRest(name);
}

// var_rest ::= type [ "=" initializer ] ";"      (نام و ':' قبلاً خوانده شده‌اند)
NodePtr Parser::parseVarRest(const Token& name) {
    auto node = make(NodeKind::VarDecl, name.lexeme, name.loc);
    node->nameOffset = name.offset;
    node->nameLength = name.length;
    node->children.push_back(parseType());
    if (matchSym("=")) node->children.push_back(parseInitializer());
    expectSym(";", "after variable declaration");
    return node;
}

// initializer ::= expr | "{" expr { "," expr } "}"
NodePtr Parser::parseInitializer() {
    if (!checkSym("{")) return parseExpr();
    Token open = advance();
    auto list = make(NodeKind::InitList, "", open.loc);
    list->children.push_back(parseExpr());
    while (matchSym(",")) list->children.push_back(parseExpr());
    expectSym("}", "to close initializer list");
    return list;
}

// type ::= integer | boolean | char | string | array "[" [expr] "]" type
NodePtr Parser::parseType() {
    const Token& t = peek();
    if (t.type == TokenType::Keyword &&
        (t.lexeme == "integer" || t.lexeme == "boolean" || t.lexeme == "char" ||
         t.lexeme == "string")) {
        Token k = advance();
        return make(NodeKind::Type, k.lexeme, k.loc);
    }
    if (checkKw("array")) {
        Token a = advance();
        auto node = make(NodeKind::Type, "array", a.loc);
        expectSym("[", "after 'array'");
        NodePtr size;
        if (!checkSym("]")) size = parseExpr();
        expectSym("]", "after array size");
        node->children.push_back(parseType());  // نوع عنصر
        if (size) node->children.push_back(std::move(size));
        return node;
    }
    fail("expected a type, got " + describe(t));
}

NodePtr Parser::parseReturnType() {
    if (checkKw("void")) {
        Token v = advance();
        return make(NodeKind::Type, "void", v.loc);
    }
    return parseType();
}

// function_rest ::= "function" return_type "(" [params] ")" ( ";" | "=" block )
NodePtr Parser::parseFunctionRest(const Token& name) {
    advance();  // function
    auto fn = make(NodeKind::FuncDecl, name.lexeme, name.loc);
    fn->nameOffset = name.offset;
    fn->nameLength = name.length;
    fn->children.push_back(parseReturnType());

    Token open = expectSym("(", "after function return type");
    auto params = make(NodeKind::ParamList, "", open.loc);
    if (!checkSym(")")) {
        do {
            Token pname = expectIdent("for parameter name");
            expectSym(":", "after parameter name");
            auto p = make(NodeKind::Param, pname.lexeme, pname.loc);
            p->nameOffset = pname.offset;
            p->nameLength = pname.length;
            p->children.push_back(parseType());
            params->children.push_back(std::move(p));
        } while (matchSym(","));
    }
    expectSym(")", "to close parameter list");
    fn->children.push_back(std::move(params));

    if (matchSym(";")) return fn;  // prototype
    expectSym("=", "or ';' after function header");
    fn->children.push_back(parseBlock());
    return fn;
}

// ============================ دستورها ============================

// block ::= "{" { statement } "}"
NodePtr Parser::parseBlock() {
    Token open = expectSym("{", "to start a block");
    auto block = make(NodeKind::Block, "", open.loc);
    while (!checkSym("}") && !atEnd()) {
        size_t start = pos_;
        try {
            block->children.push_back(parseStatement());
        } catch (const ParseError&) {
            block->children.push_back(make(NodeKind::Error, "", toks_[start].loc));
            synchronizeStmt();
            if (pos_ == start) advance();  // تضمین پیشرفت
        }
    }
    expectSym("}", "to close block");
    return block;
}

NodePtr Parser::parseStatement() {
    if (checkSym("{")) return parseBlock();
    if (checkKw("if")) return parseIf();
    if (checkKw("for")) return parseFor();
    if (checkKw("return")) return parseReturn();
    if (checkKw("print")) return parsePrint();
    // اعلان محلی: IDENT ':'  (تنها نقطهٔ lookahead دوتوکنی)
    if (peek().type == TokenType::Identifier && checkSym(":", 1)) {
        Token name = advance();
        advance();  // ':'
        return parseVarRest(name);
    }
    return parseExprStmt();
}

// if_stmt ::= "if" "(" expr ")" statement [ "else" statement ]
// else به نزدیک‌ترین if می‌چسبد (حریصانه)
NodePtr Parser::parseIf() {
    Token kw = advance();
    auto node = make(NodeKind::IfStmt, "", kw.loc);
    expectSym("(", "after 'if'");
    node->children.push_back(parseExpr());
    expectSym(")", "after if condition");
    node->children.push_back(parseStatement());
    if (matchKw("else")) node->children.push_back(parseStatement());
    return node;
}

// for_stmt ::= "for" "(" [expr] ";" [expr] ";" [expr] ")" statement
NodePtr Parser::parseFor() {
    Token kw = advance();
    auto node = make(NodeKind::ForStmt, "", kw.loc);
    expectSym("(", "after 'for'");
    auto part = [&](const char* terminator, const char* context) {
        if (checkSym(terminator)) {
            node->children.push_back(make(NodeKind::Empty, "", peek().loc));
        } else {
            node->children.push_back(parseExpr());
        }
        expectSym(terminator, context);
    };
    part(";", "after for-loop initializer");
    part(";", "after for-loop condition");
    part(")", "to close for-loop header");
    node->children.push_back(parseStatement());
    return node;
}

NodePtr Parser::parseReturn() {
    Token kw = advance();
    auto node = make(NodeKind::ReturnStmt, "", kw.loc);
    if (!checkSym(";")) node->children.push_back(parseExpr());
    expectSym(";", "after return statement");
    return node;
}

NodePtr Parser::parsePrint() {
    Token kw = advance();
    auto node = make(NodeKind::PrintStmt, "", kw.loc);
    if (!checkSym(";")) {
        node->children.push_back(parseExpr());
        while (matchSym(",")) node->children.push_back(parseExpr());
    }
    expectSym(";", "after print statement");
    return node;
}

NodePtr Parser::parseExprStmt() {
    auto node = make(NodeKind::ExprStmt, "", peek().loc);
    node->children.push_back(parseExpr());
    expectSym(";", "after expression");
    return node;
}

// ============================ عبارت‌ها ============================

NodePtr Parser::parseExpr() { return parseAssignment(); }

// assignment ::= logic_or [ "=" assignment ]   (راست‌شرکت‌پذیر)
NodePtr Parser::parseAssignment() {
    NodePtr left = parseLogicOr();
    if (checkSym("=")) {
        if (left->kind != NodeKind::Identifier && left->kind != NodeKind::IndexExpr)
            fail("invalid assignment target (expected a variable or array element)");
        advance();
        NodePtr right = parseAssignment();
        auto node = make(NodeKind::AssignExpr, "=", left->loc);
        node->children.push_back(std::move(left));
        node->children.push_back(std::move(right));
        return node;
    }
    return left;
}

#define MINORB_LEFT_ASSOC(NAME, NEXT, COND)                                    \
    NodePtr Parser::NAME() {                                                   \
        NodePtr left = NEXT();                                                 \
        while (COND) {                                                         \
            Token op = advance();                                              \
            NodePtr right = NEXT();                                            \
            auto node = make(NodeKind::BinaryExpr, op.lexeme, left->loc);      \
            node->children.push_back(std::move(left));                         \
            node->children.push_back(std::move(right));                        \
            left = std::move(node);                                            \
        }                                                                      \
        return left;                                                           \
    }

// logic_or ::= logic_and { "||" logic_and }
MINORB_LEFT_ASSOC(parseLogicOr, parseLogicAnd, checkSym("||"))
// logic_and ::= comparison { "&&" comparison }
MINORB_LEFT_ASSOC(parseLogicAnd, parseComparison, checkSym("&&"))
// comparison ::= additive { (< <= > >= == !=) additive }
MINORB_LEFT_ASSOC(parseComparison, parseAdditive,
                  checkSym("<") || checkSym("<=") || checkSym(">") || checkSym(">=") ||
                      checkSym("==") || checkSym("!="))
// additive ::= multiplicative { (+ -) multiplicative }
MINORB_LEFT_ASSOC(parseAdditive, parseMultiplicative, checkSym("+") || checkSym("-"))
// multiplicative ::= power { (* / %) power }
MINORB_LEFT_ASSOC(parseMultiplicative, parsePower,
                  checkSym("*") || checkSym("/") || checkSym("%"))

#undef MINORB_LEFT_ASSOC

// power ::= unary [ "^" power ]   (راست‌شرکت‌پذیر)
NodePtr Parser::parsePower() {
    NodePtr base = parseUnary();
    if (checkSym("^")) {
        Token op = advance();
        NodePtr exp = parsePower();
        auto node = make(NodeKind::BinaryExpr, op.lexeme, base->loc);
        node->children.push_back(std::move(base));
        node->children.push_back(std::move(exp));
        return node;
    }
    return base;
}

// unary ::= ( "-" | "!" ) unary | postfix
NodePtr Parser::parseUnary() {
    if (checkSym("-") || checkSym("!")) {
        Token op = advance();
        auto node = make(NodeKind::UnaryExpr, op.lexeme, op.loc);
        node->children.push_back(parseUnary());
        return node;
    }
    return parsePostfix();
}

// postfix ::= primary { "++" | "--" | "[" expr "]" | "(" [expr_list] ")" }
NodePtr Parser::parsePostfix() {
    NodePtr e = parsePrimary();
    for (;;) {
        if (checkSym("++") || checkSym("--")) {
            Token op = advance();
            auto node = make(NodeKind::PostfixExpr, op.lexeme, e->loc);
            node->children.push_back(std::move(e));
            e = std::move(node);
        } else if (checkSym("[")) {
            advance();
            NodePtr index = parseExpr();
            expectSym("]", "after array index");
            auto node = make(NodeKind::IndexExpr, "", e->loc);
            node->children.push_back(std::move(e));
            node->children.push_back(std::move(index));
            e = std::move(node);
        } else if (checkSym("(")) {
            if (e->kind != NodeKind::Identifier)
                fail("only a function name can be called");
            advance();
            auto call = make(NodeKind::CallExpr, e->text, e->loc);
            call->nameOffset = e->nameOffset;
            call->nameLength = e->nameLength;
            if (!checkSym(")")) {
                call->children.push_back(parseExpr());
                while (matchSym(",")) call->children.push_back(parseExpr());
            }
            expectSym(")", "after call arguments");
            e = std::move(call);
        } else {
            return e;
        }
    }
}

// primary ::= IDENT | INT | CHAR | STRING | BOOL | "(" expr ")"
NodePtr Parser::parsePrimary() {
    const Token& t = peek();
    switch (t.type) {
        case TokenType::Identifier: {
            Token id = advance();
            auto n = make(NodeKind::Identifier, id.lexeme, id.loc);
            n->nameOffset = id.offset;
            n->nameLength = id.length;
            return n;
        }
        case TokenType::IntLiteral: {
            Token k = advance();
            return make(NodeKind::IntLiteral, k.lexeme, k.loc);
        }
        case TokenType::CharLiteral: {
            Token k = advance();
            return make(NodeKind::CharLiteral, k.lexeme, k.loc);
        }
        case TokenType::StringLiteral: {
            Token k = advance();
            return make(NodeKind::StringLiteral, k.lexeme, k.loc);
        }
        case TokenType::BoolLiteral: {
            Token k = advance();
            return make(NodeKind::BoolLiteral, k.lexeme, k.loc);
        }
        case TokenType::Invalid: {
            Token bad = advance();  // خطایش قبلاً توسط لکسر گزارش شده است
            return make(NodeKind::Error, bad.lexeme, bad.loc);
        }
        default:
            break;
    }
    if (checkSym("(")) {
        advance();
        NodePtr inner = parseExpr();
        expectSym(")", "to close parenthesized expression");
        return inner;
    }
    fail("expected expression, got " + describe(t));
}

}  // namespace minorb
