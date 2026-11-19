#include <iostream>
#include <string>
#include <vector>

#include "lexer/lexer.hpp"

using namespace minorb;

static int failures = 0;

static std::string dump(const std::string& src, Diagnostics& d) {
    Lexer lx(src, "t.bm", d);
    auto toks = lx.tokenize();
    std::string s;
    for (const auto& t : toks) {
        if (t.type == TokenType::Eof) break;
        if (!s.empty()) s += " ";
        s += std::string(tokenTypeName(t.type)) + "(" + t.lexeme + ")";
    }
    return s;
}

static void check(const std::string& name, const std::string& src,
                  const std::string& expected, bool expectErrors = false) {
    Diagnostics d;
    std::string got = dump(src, d);
    bool ok = (got == expected) && (d.hasErrors() == expectErrors);
    if (!ok) {
        ++failures;
        std::cout << "FAIL " << name << "\n  expected: " << expected
                  << "\n  got:      " << got << "\n  errors: " << d.hasErrors() << "\n";
    } else {
        std::cout << "ok   " << name << "\n";
    }
}

int main() {
    check("keyword priority", "return", "KEYWORD(return)");
    check("identifier prefix of keyword", "returned", "IDENT(returned)");
    check("longest match <=", "a<=b", "IDENT(a) OP(<=) IDENT(b)");
    check("longest match ==", "a==b", "IDENT(a) OP(==) IDENT(b)");
    check("single =", "a=b", "IDENT(a) OP(=) IDENT(b)");
    check("++ and --", "i++ --j", "IDENT(i) OP(++) OP(--) IDENT(j)");
    check("and/or", "a&&b||c", "IDENT(a) OP(&&) IDENT(b) OP(||) IDENT(c)");
    check("minus is operator", "n-1", "IDENT(n) OP(-) INT(1)");
    check("bool literals", "true false", "BOOL(true) BOOL(false)");
    check("int", "42 0 123", "INT(42) INT(0) INT(123)");
    check("string with escape", "\"hello\\n\"", "STRING(\"hello\\n\")");
    check("char", "'a' '\\n'", "CHAR('a') CHAR('\\n')");
    check("any escape is legal", "\"a\\qb\" '\\z'", "STRING(\"a\\qb\") CHAR('\\z')");
    check("auto is not a keyword", "auto", "IDENT(auto)");
    check("while is reserved", "while", "KEYWORD(while)");
    check("identifier too long", std::string(257, 'a'), "IDENT(" + std::string(257, 'a') + ")", true);
    check("identifier 256 ok", std::string(256, 'a'), "IDENT(" + std::string(256, 'a') + ")");
    check("line comment", "x // hi\ny", "IDENT(x) LINE_COMMENT(// hi) IDENT(y)");
    check("block comment", "x /* a\nb */ y", "IDENT(x) BLOCK_COMMENT(/* a\nb */) IDENT(y)");
    check("delimiters", "{(;,):}[]", "DELIM({) DELIM(() DELIM(;) DELIM(,) DELIM()) DELIM(:) DELIM(}) DELIM([) DELIM(])");
    check("division not comment", "a/b", "IDENT(a) OP(/) IDENT(b)");
    check("types", "integer boolean char string void array", "KEYWORD(integer) KEYWORD(boolean) KEYWORD(char) KEYWORD(string) KEYWORD(void) KEYWORD(array)");

    // خطاها
    check("invalid char recovers", "x: integer = 5@;\ny",
          "IDENT(x) DELIM(:) KEYWORD(integer) OP(=) INT(5) INVALID(@) DELIM(;) IDENT(y)", true);
    check("unterminated string", "\"abc\nx", "INVALID(\"abc) IDENT(x)", true);
    check("unterminated block comment", "a /* oops", "IDENT(a) INVALID(/* oops)", true);
    check("bad char literal", "'ab' x", "INVALID('ab') IDENT(x)", true);
    check("bad char literal keeps semicolon", "c = 'a;", "IDENT(c) OP(=) INVALID(') IDENT(a) DELIM(;)", true);

    // موقعیت‌ها
    {
        Diagnostics d;
        Lexer lx("x: integer = 5@;\ny", "t.bm", d);
        auto t = lx.tokenize();
        bool ok = false;
        for (auto& k : t)
            if (k.type == TokenType::Invalid && k.loc.line == 1 && k.loc.column == 15) ok = true;
        if (!ok) { ++failures; std::cout << "FAIL location of INVALID\n"; }
        else std::cout << "ok   location of INVALID\n";
    }

    std::cout << (failures ? "FAILURES: " : "all passed") << (failures ? std::to_string(failures) : "") << "\n";
    return failures ? 1 : 0;
}
