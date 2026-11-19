#include <iostream>
#include <string>

#include "highlighter/highlighter.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"

using namespace minorb;

static int failures = 0;

struct Result {
    std::string source;
    std::vector<Token> tokens;
    std::vector<Category> cats;
};

static Result run(const std::string& src) {
    Diagnostics d;
    Lexer lx(src, "t.bm", d);
    Result r;
    r.source = src;
    r.tokens = lx.tokenize();
    Parser p(r.tokens, d);
    NodePtr ast = p.parseProgram();
    r.cats = classifyTokens(r.tokens, *ast);
    return r;
}

static Category catOf(const Result& r, const std::string& lexeme, int occurrence = 1) {
    int seen = 0;
    for (size_t i = 0; i < r.tokens.size(); ++i)
        if (r.tokens[i].lexeme == lexeme && ++seen == occurrence) return r.cats[i];
    std::cout << "token not found: " << lexeme << "\n";
    return Category::Invalid;
}

static void expect(const std::string& name, bool cond) {
    if (cond) {
        std::cout << "ok   " << name << "\n";
    } else {
        ++failures;
        std::cout << "FAIL " << name << "\n";
    }
}

// حذف کدهای ANSI برای بررسی بازنمایی دقیق
static std::string stripAnsi(const std::string& s) {
    std::string r;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\x1b' && i + 1 < s.size() && s[i + 1] == '[') {
            while (i < s.size() && s[i] != 'm') ++i;
        } else {
            r += s[i];
        }
    }
    return r;
}

// حذف تگ‌های HTML و برگرداندن entity ها؛ فقط محتوای <code> را برمی‌گرداند
static std::string stripHtml(const std::string& s) {
    size_t a = s.find("<code>"), b = s.rfind("</code>");
    std::string in = s.substr(a + 6, b - (a + 6)), r;
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '<') {
            while (i < in.size() && in[i] != '>') ++i;
        } else if (in.compare(i, 4, "&lt;") == 0) { r += '<'; i += 3; }
        else if (in.compare(i, 4, "&gt;") == 0) { r += '>'; i += 3; }
        else if (in.compare(i, 5, "&amp;") == 0) { r += '&'; i += 4; }
        else if (in.compare(i, 6, "&quot;") == 0) { r += '"'; i += 5; }
        else r += in[i];
    }
    return r;
}

int main() {
    const std::string prog =
        "// comment\n"
        "square: function integer ( x: integer ) = {\n"
        "    return x ^ 2;\n"
        "}\n"
        "main: function integer () = {\n"
        "    s: string = \"a<b&c\";\n"
        "    c: char = 'q';\n"
        "    b: boolean = true;\n"
        "    y: integer = square(3) + 4;\n"
        "    /* multi\n"
        "       line */\n"
        "    return 0;\n"
        "}\n";
    Result r = run(prog);

    expect("keyword", catOf(r, "function") == Category::Keyword);
    expect("keyword return", catOf(r, "return") == Category::Keyword);
    expect("type name", catOf(r, "integer") == Category::TypeName);
    expect("type string", catOf(r, "string") == Category::TypeName);
    expect("function declaration name", catOf(r, "square", 1) == Category::Function);
    expect("function call name", catOf(r, "square", 2) == Category::Function);
    expect("main is a function", catOf(r, "main") == Category::Function);
    expect("variable", catOf(r, "y") == Category::Variable);
    expect("parameter", catOf(r, "x", 1) == Category::Variable);
    expect("variable use", catOf(r, "x", 2) == Category::Variable);
    expect("integer literal", catOf(r, "4") == Category::Literal);
    expect("bool literal", catOf(r, "true") == Category::Literal);
    expect("string literal", catOf(r, "\"a<b&c\"") == Category::Text);
    expect("char literal", catOf(r, "'q'") == Category::Text);
    expect("operator", catOf(r, "+") == Category::Operator);
    expect("power operator", catOf(r, "^") == Category::Operator);
    expect("delimiter", catOf(r, ";") == Category::Delimiter);

    // همنام بودن: متغیر و تابع با اسم متفاوت؛ اما شناسه‌ای که فقط متغیر است Function نشود
    Result r2 = run("f: function void () = { g: integer; g = 1; }");
    expect("non-called identifier stays variable", catOf(r2, "g", 2) == Category::Variable);

    // بازنمایی دقیق
    std::string ansi = renderAnsi(r.source, r.tokens, r.cats);
    expect("ansi contains escape codes", ansi.find("\x1b[") != std::string::npos);
    expect("ansi round trip equals source", stripAnsi(ansi) == prog);

    std::string html = renderHtml(r.source, r.tokens, r.cats, "t.bm");
    expect("html round trip equals source", stripHtml(html) == prog);
    expect("html escapes < & >", html.find("a&lt;b&amp;c") != std::string::npos);
    expect("html has no script tag", html.find("<script") == std::string::npos);
    expect("html is standalone page", html.find("<!DOCTYPE html>") == 0 &&
                                      html.find("<style>") != std::string::npos);

    // ورودی دارای خطا هم باید دقیقاً بازنمایی شود و خطا قرمز شود
    const std::string bad = "x: integer = 5@;\n/* open";
    Result rb = run(bad);
    expect("invalid char is Invalid", catOf(rb, "@") == Category::Invalid);
    expect("unterminated comment is Invalid", catOf(rb, "/* open") == Category::Invalid);
    expect("ansi round trip with errors", stripAnsi(renderAnsi(rb.source, rb.tokens, rb.cats)) == bad);
    expect("html round trip with errors",
           stripHtml(renderHtml(rb.source, rb.tokens, rb.cats, "t")) == bad);

    // متن فارسی در توضیحات حفظ می‌شود
    const std::string fa = "// سلام دنیا\nx: integer;\n";
    Result rf = run(fa);
    expect("utf-8 comment round trip",
           stripAnsi(renderAnsi(rf.source, rf.tokens, rf.cats)) == fa &&
               stripHtml(renderHtml(rf.source, rf.tokens, rf.cats, "t")) == fa);

    std::cout << (failures ? "FAILURES: " : "all passed") << (failures ? std::to_string(failures) : "")
              << "\n";
    return failures ? 1 : 0;
}
