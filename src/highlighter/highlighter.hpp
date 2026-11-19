#pragma once
#include <string>
#include <vector>

#include "../ast/ast.hpp"
#include "../lexer/token.hpp"

namespace minorb {

enum class Category {
    Keyword,    // function if else for return print while
    TypeName,   // integer boolean char string void array
    Variable,   // شناسهٔ متغیر و پارامتر
    Function,   // نام تابع (اعلان، پروتوتایپ و فراخوانی)
    Literal,    // عدد و boolean
    Text,       // رشته و کاراکتر
    Operator,
    Delimiter,
    Comment,
    Invalid
};

// رنگ‌آمیزی مبتنی بر AST:
// شناسه‌هایی که در AST به‌عنوان نام تابع (FuncDecl یا CallExpr) آمده‌اند Function می‌شوند،
// بقیهٔ شناسه‌ها Variable. بدون AST نمی‌شود نام تابع را از متغیر تشخیص داد.
// tokens باید خروجی کامل لکسر (شامل توضیحات و INVALID) باشد.
std::vector<Category> classifyTokens(const std::vector<Token>& tokens, const Node& ast);

// خروجی ترمینال با ANSI escape code
std::string renderAnsi(const std::string& source, const std::vector<Token>& tokens,
                       const std::vector<Category>& cats);

// خروجی HTML مستقل با CSS داخلی (بدون JavaScript)
std::string renderHtml(const std::string& source, const std::vector<Token>& tokens,
                       const std::vector<Category>& cats, const std::string& title);

}  // namespace minorb
