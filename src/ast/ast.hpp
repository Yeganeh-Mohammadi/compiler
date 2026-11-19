#pragma once
#include <cstddef>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "../common/source_location.hpp"

namespace minorb {

// انواع گره‌های AST
enum class NodeKind {
    // سطح بالا
    Program,
    VarDecl,     // text=نام؛ فرزندان: [Type, initializer?]
    FuncDecl,    // text=نام؛ فرزندان: [Type(بازگشتی), ParamList, Block?]  (بدون Block = prototype)
    ParamList,
    Param,       // text=نام؛ فرزندان: [Type]
    Type,        // text= integer|boolean|char|string|void|array
                 // برای array: [نوع عنصر، عبارت اندازه؟]
    // دستورها
    Block,
    IfStmt,      // [شرط، then، else?]
    ForStmt,     // [init، cond، step، body]  (بخش‌های حذف‌شده = Empty)
    ReturnStmt,  // [expr?]
    PrintStmt,   // [expr...]
    ExprStmt,    // [expr]
    Empty,
    // عبارت‌ها
    AssignExpr,   // text="="؛ [lhs، rhs]
    BinaryExpr,   // text=عملگر؛ [چپ، راست]
    UnaryExpr,    // text= - یا !؛ [operand]
    PostfixExpr,  // text= ++ یا --؛ [operand]
    CallExpr,     // text=نام تابع؛ [آرگومان‌ها...]
    IndexExpr,    // [آرایه، اندیس]
    InitList,     // {a, b, c}
    // برگ‌ها
    Identifier,
    IntLiteral,
    CharLiteral,
    StringLiteral,
    BoolLiteral,
    // بازیابی خطا
    Error
};

inline const char* nodeKindName(NodeKind k) {
    switch (k) {
        case NodeKind::Program: return "Program";
        case NodeKind::VarDecl: return "VarDecl";
        case NodeKind::FuncDecl: return "FuncDecl";
        case NodeKind::ParamList: return "ParamList";
        case NodeKind::Param: return "Param";
        case NodeKind::Type: return "Type";
        case NodeKind::Block: return "Block";
        case NodeKind::IfStmt: return "IfStmt";
        case NodeKind::ForStmt: return "ForStmt";
        case NodeKind::ReturnStmt: return "ReturnStmt";
        case NodeKind::PrintStmt: return "PrintStmt";
        case NodeKind::ExprStmt: return "ExprStmt";
        case NodeKind::Empty: return "Empty";
        case NodeKind::AssignExpr: return "AssignExpr";
        case NodeKind::BinaryExpr: return "BinaryExpr";
        case NodeKind::UnaryExpr: return "UnaryExpr";
        case NodeKind::PostfixExpr: return "PostfixExpr";
        case NodeKind::CallExpr: return "CallExpr";
        case NodeKind::IndexExpr: return "IndexExpr";
        case NodeKind::InitList: return "InitList";
        case NodeKind::Identifier: return "Identifier";
        case NodeKind::IntLiteral: return "IntLiteral";
        case NodeKind::CharLiteral: return "CharLiteral";
        case NodeKind::StringLiteral: return "StringLiteral";
        case NodeKind::BoolLiteral: return "BoolLiteral";
        case NodeKind::Error: return "Error";
    }
    return "?";
}

struct Node;
using NodePtr = std::unique_ptr<Node>;

// یک گرهٔ عمومی AST. هر گره موقعیت اولین توکنش و یک فیلد type annotation دارد
// (خالی = null؛ در تحلیل معنایی پر می‌شود).
struct Node {
    NodeKind kind;
    std::string text;                 // نام، عملگر یا lexeme
    SourceLocation loc;               // موقعیت اولین توکن
    std::string typeAnnotation;       // فاز معنایی؛ در parser خالی است
    // موقعیت توکنِ «نام» در متن منبع (برای رنگ‌آمیزی و ناوبری)؛ npos یعنی ندارد
    size_t nameOffset = static_cast<size_t>(-1);
    size_t nameLength = 0;
    std::vector<NodePtr> children;

    Node(NodeKind k, std::string t, SourceLocation l)
        : kind(k), text(std::move(t)), loc(std::move(l)) {}

    bool hasName() const { return nameOffset != static_cast<size_t>(-1); }
};

// چاپ درختی خوانا (با موقعیت‌ها)
void printAst(const Node& n, std::ostream& os, int indent = 0);
// چاپ فشردهٔ S-expression (برای تست)
std::string toSexpr(const Node& n);

}  // namespace minorb
