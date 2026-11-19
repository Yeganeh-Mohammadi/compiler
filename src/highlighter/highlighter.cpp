#include "highlighter.hpp"

#include <unordered_set>

namespace minorb {

namespace {

// جمع‌آوری آفست توکن نام همهٔ توابع از روی AST
void collectFunctionNames(const Node& n, std::unordered_set<size_t>& out) {
    if ((n.kind == NodeKind::FuncDecl || n.kind == NodeKind::CallExpr) && n.hasName())
        out.insert(n.nameOffset);
    for (const auto& c : n.children) collectFunctionNames(*c, out);
}

bool isTypeKeyword(const std::string& s) {
    return s == "integer" || s == "boolean" || s == "char" || s == "string" || s == "void" ||
           s == "array";
}

// برای هر دسته: کد ANSI و کلاس CSS
struct Style {
    const char* ansi;
    const char* css;
};

Style styleOf(Category c) {
    switch (c) {
        case Category::Keyword:   return {"\x1b[1;34m", "kw"};        // آبی پررنگ
        case Category::TypeName:  return {"\x1b[36m", "ty"};          // فیروزه‌ای
        case Category::Variable:  return {"", "var"};                 // پیش‌فرض
        case Category::Function:  return {"\x1b[33m", "fn"};          // زرد/طلایی
        case Category::Literal:   return {"\x1b[38;5;208m", "num"};   // نارنجی
        case Category::Text:      return {"\x1b[32m", "str"};         // سبز
        case Category::Operator:  return {"\x1b[37m", "op"};          // خاکستری روشن
        case Category::Delimiter: return {"", "pn"};                  // پیش‌فرض
        case Category::Comment:   return {"\x1b[3;90m", "cmt"};       // خاکستری کم‌رنگ ایتالیک
        case Category::Invalid:   return {"\x1b[4;31m", "err"};       // قرمز با زیرخط
    }
    return {"", ""};
}

const char* kReset = "\x1b[0m";

std::string htmlEscape(const std::string& s) {
    std::string r;
    r.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '&': r += "&amp;"; break;
            case '<': r += "&lt;"; break;
            case '>': r += "&gt;"; break;
            case '"': r += "&quot;"; break;
            default: r += c;
        }
    }
    return r;
}

}  // namespace

std::vector<Category> classifyTokens(const std::vector<Token>& tokens, const Node& ast) {
    std::unordered_set<size_t> funcOffsets;
    collectFunctionNames(ast, funcOffsets);

    std::vector<Category> cats;
    cats.reserve(tokens.size());
    for (const auto& t : tokens) {
        switch (t.type) {
            case TokenType::Keyword:
                cats.push_back(isTypeKeyword(t.lexeme) ? Category::TypeName : Category::Keyword);
                break;
            case TokenType::Identifier:
                cats.push_back(funcOffsets.count(t.offset) ? Category::Function
                                                           : Category::Variable);
                break;
            case TokenType::IntLiteral:
            case TokenType::BoolLiteral:
                cats.push_back(Category::Literal);
                break;
            case TokenType::StringLiteral:
            case TokenType::CharLiteral:
                cats.push_back(Category::Text);
                break;
            case TokenType::Operator:
                cats.push_back(Category::Operator);
                break;
            case TokenType::Delimiter:
                cats.push_back(Category::Delimiter);
                break;
            case TokenType::LineComment:
            case TokenType::BlockComment:
                cats.push_back(Category::Comment);
                break;
            case TokenType::Invalid:
                cats.push_back(Category::Invalid);
                break;
            case TokenType::Eof:
                cats.push_back(Category::Delimiter);
                break;
        }
    }
    return cats;
}

// فاصله‌ها و هر چیزی بین توکن‌ها عیناً از متن منبع کپی می‌شود (طبق آفست توکن‌ها)،
// پس خروجی بازنمایی دقیق کد اصلی است.
std::string renderAnsi(const std::string& source, const std::vector<Token>& tokens,
                       const std::vector<Category>& cats) {
    std::string out;
    size_t pos = 0;
    for (size_t i = 0; i < tokens.size(); ++i) {
        const Token& t = tokens[i];
        if (t.type == TokenType::Eof) break;
        if (t.offset > pos) out.append(source, pos, t.offset - pos);
        const char* code = styleOf(cats[i]).ansi;
        if (*code == '\0') {
            out.append(source, t.offset, t.length);
        } else {
            // رنگ را برای هر خط جداگانه می‌گذاریم تا توکن چندخطی (توضیح بلوکی) در
            // ترمینال‌ها درست نمایش داده شود
            size_t start = t.offset, end = t.offset + t.length;
            while (start < end) {
                size_t nl = source.find('\n', start);
                size_t stop = (nl == std::string::npos || nl >= end) ? end : nl;
                if (stop > start) {
                    out += code;
                    out.append(source, start, stop - start);
                    out += kReset;
                }
                if (stop < end) out += '\n';
                start = stop + (stop < end ? 1 : 0);
            }
        }
        pos = t.offset + t.length;
    }
    if (pos < source.size()) out.append(source, pos, std::string::npos);
    return out;
}

std::string renderHtml(const std::string& source, const std::vector<Token>& tokens,
                       const std::vector<Category>& cats, const std::string& title) {
    std::string body;
    size_t pos = 0;
    for (size_t i = 0; i < tokens.size(); ++i) {
        const Token& t = tokens[i];
        if (t.type == TokenType::Eof) break;
        if (t.offset > pos) body += htmlEscape(source.substr(pos, t.offset - pos));
        body += std::string("<span class=\"") + styleOf(cats[i]).css + "\">" +
                htmlEscape(source.substr(t.offset, t.length)) + "</span>";
        pos = t.offset + t.length;
    }
    if (pos < source.size()) body += htmlEscape(source.substr(pos));

    std::string html;
    html += "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n";
    html += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n";
    html += "<title>" + htmlEscape(title) + "</title>\n<style>\n";
    html +=
        "  body  { margin: 0; background: #1e1e1e; color: #d4d4d4; }\n"
        "  pre   { margin: 0; padding: 1.5rem; overflow-x: auto; direction: ltr; text-align: left;\n"
        "          font-family: Consolas, 'Courier New', monospace; font-size: 15px; line-height: 1.5; }\n"
        "  .kw   { color: #569cd6; font-weight: bold; }      /* کلمات کلیدی */\n"
        "  .ty   { color: #4ec9b0; }                          /* نام نوع‌ها */\n"
        "  .var  { color: #ffffff; }                          /* متغیرها */\n"
        "  .fn   { color: #e5c07b; }                          /* نام توابع */\n"
        "  .num  { color: #ff9e4a; }                          /* عدد و boolean */\n"
        "  .str  { color: #6a9955; }                          /* رشته و کاراکتر */\n"
        "  .op   { color: #b0b0b0; }                          /* عملگرها */\n"
        "  .pn   { color: #d4d4d4; }                          /* جداکننده‌ها */\n"
        "  .cmt  { color: #7a7a7a; font-style: italic; }      /* توضیحات */\n"
        "  .err  { color: #f44747; text-decoration: underline wavy #f44747; }  /* خطا */\n";
    html += "</style>\n</head>\n<body>\n<pre><code>" + body + "</code></pre>\n</body>\n</html>\n";
    return html;
}

}  // namespace minorb
