#include <iostream>
#include <string>

#include "lexer/lexer.hpp"
#include "parser/parser.hpp"

using namespace minorb;

static int failures = 0;

static std::string parse(const std::string& src, Diagnostics& d) {
    Lexer lx(src, "t.bm", d);
    Parser p(lx.tokenize(), d);
    NodePtr prog = p.parseProgram();
    return toSexpr(*prog);
}

static void check(const std::string& name, const std::string& src, const std::string& expected,
                  size_t expectedErrors = 0) {
    Diagnostics d;
    std::string got = parse(src, d);
    size_t errs = d.items().size();
    if (got != expected || errs != expectedErrors) {
        ++failures;
        std::cout << "FAIL " << name << "\n  expected: " << expected << "  (errors " << expectedErrors
                  << ")\n  got:      " << got << "  (errors " << errs << ")\n";
        d.print(std::cout);
    } else {
        std::cout << "ok   " << name << "\n";
    }
}

// فقط تعداد خطا و اینکه برنامه تمام می‌شود
static void checkErrors(const std::string& name, const std::string& src, size_t expectedErrors) {
    Diagnostics d;
    parse(src, d);
    if (d.items().size() != expectedErrors) {
        ++failures;
        std::cout << "FAIL " << name << ": expected " << expectedErrors << " errors, got "
                  << d.items().size() << "\n";
        d.print(std::cout);
    } else {
        std::cout << "ok   " << name << "\n";
    }
}

int main() {
    // ---- اعلان‌ها ----
    check("global var", "x: integer = 5;",
          "(Program (VarDecl x (Type integer) (IntLiteral 5)))");
    check("var without init", "b: boolean;", "(Program (VarDecl b (Type boolean)))");
    check("array with init",
          "a: array [3] integer = {1, 2, 3};",
          "(Program (VarDecl a (Type array (Type integer) (IntLiteral 3)) "
          "(InitList (IntLiteral 1) (IntLiteral 2) (IntLiteral 3))))");
    check("prototype", "puts: function void ( s: string );",
          "(Program (FuncDecl puts (Type void) (ParamList (Param s (Type string)))))");
    check("array param", "f: function void ( a: array [] integer, n: integer ) = { }",
          "(Program (FuncDecl f (Type void) (ParamList (Param a (Type array (Type integer))) "
          "(Param n (Type integer))) (Block)))");

    // ---- عبارت‌ها ----
    check("precedence * over +", "x: integer = 1 + 2 * 3;",
          "(Program (VarDecl x (Type integer) (BinaryExpr + (IntLiteral 1) "
          "(BinaryExpr * (IntLiteral 2) (IntLiteral 3)))))");
    check("left assoc minus", "x: integer = 1 - 2 - 3;",
          "(Program (VarDecl x (Type integer) (BinaryExpr - (BinaryExpr - (IntLiteral 1) "
          "(IntLiteral 2)) (IntLiteral 3))))");
    check("power right assoc", "x: integer = 2 ^ 3 ^ 2;",
          "(Program (VarDecl x (Type integer) (BinaryExpr ^ (IntLiteral 2) "
          "(BinaryExpr ^ (IntLiteral 3) (IntLiteral 2)))))");
    check("unary binds tighter than ^", "x: integer = -y ^ 2;",
          "(Program (VarDecl x (Type integer) (BinaryExpr ^ (UnaryExpr - (Identifier y)) "
          "(IntLiteral 2))))");
    check("&& over ||", "b: boolean = p || q && r;",
          "(Program (VarDecl b (Type boolean) (BinaryExpr || (Identifier p) "
          "(BinaryExpr && (Identifier q) (Identifier r)))))");
    check("parentheses", "x: integer = (1 + 2) * 3;",
          "(Program (VarDecl x (Type integer) (BinaryExpr * (BinaryExpr + (IntLiteral 1) "
          "(IntLiteral 2)) (IntLiteral 3))))");
    check("comparison", "b: boolean = a <= b;",
          "(Program (VarDecl b (Type boolean) (BinaryExpr <= (Identifier a) (Identifier b))))");

    // ---- دستورها ----
    check("factorial function",
          "f: function integer ( n: integer ) = { if (n <= 1) return 1; return n * f(n - 1); }",
          "(Program (FuncDecl f (Type integer) (ParamList (Param n (Type integer))) (Block "
          "(IfStmt (BinaryExpr <= (Identifier n) (IntLiteral 1)) (ReturnStmt (IntLiteral 1))) "
          "(ReturnStmt (BinaryExpr * (Identifier n) (CallExpr f (BinaryExpr - (Identifier n) "
          "(IntLiteral 1))))))))");
    check("assignment, index, postfix",
          "g: function void () = { a[i] = b[0]; i++; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block "
          "(ExprStmt (AssignExpr = (IndexExpr (Identifier a) (Identifier i)) "
          "(IndexExpr (Identifier b) (IntLiteral 0)))) "
          "(ExprStmt (PostfixExpr ++ (Identifier i))))))");
    check("chained assignment is right assoc", "g: function void () = { a = b = 1; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (ExprStmt (AssignExpr = "
          "(Identifier a) (AssignExpr = (Identifier b) (IntLiteral 1)))))))");
    check("for loop",
          "g: function void () = { i: integer; for (i = 0; i < 3; i++) print i, \"\\n\"; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (VarDecl i (Type integer)) "
          "(ForStmt (AssignExpr = (Identifier i) (IntLiteral 0)) "
          "(BinaryExpr < (Identifier i) (IntLiteral 3)) (PostfixExpr ++ (Identifier i)) "
          "(PrintStmt (Identifier i) (StringLiteral \"\\n\"))))))");
    check("for with empty parts", "g: function void () = { for (;;) return; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (ForStmt (Empty) (Empty) (Empty) "
          "(ReturnStmt)))))");
    check("dangling else binds to nearest if",
          "g: function void () = { if (a) if (b) x = 1; else x = 2; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (IfStmt (Identifier a) "
          "(IfStmt (Identifier b) (ExprStmt (AssignExpr = (Identifier x) (IntLiteral 1))) "
          "(ExprStmt (AssignExpr = (Identifier x) (IntLiteral 2))))))))");
    check("print list", "g: function void () = { print \"a\", 1, true; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (PrintStmt (StringLiteral \"a\") "
          "(IntLiteral 1) (BoolLiteral true)))))");
    check("local declaration vs expression", "g: function void () = { x: integer = 1; f(x); }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (VarDecl x (Type integer) "
          "(IntLiteral 1)) (ExprStmt (CallExpr f (Identifier x))))))");
    check("comments are ignored", "/* c */ x: integer = 1; // hi\n",
          "(Program (VarDecl x (Type integer) (IntLiteral 1)))");

    // ---- خطاها و بازیابی ----
    check("missing expression, next decl survives", "x: integer = ;\ny: integer = 42;",
          "(Program (VarDecl y (Type integer) (IntLiteral 42)))", 1);
    check("bad statement in block, next statement survives",
          "g: function void () = { x = ; return; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (Error) (ReturnStmt))))", 1);
    check("missing semicolon", "g: function void () = { x = 1 return; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (Error) (ReturnStmt))))", 1);
    check("invalid assignment target", "g: function void () = { 1 = 2; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (Error))))", 1);
    check("lexer error does not cascade into parser errors", "x: integer = 5@;\ny: integer = 1;",
          "(Program (VarDecl x (Type integer) (IntLiteral 5)) (VarDecl y (Type integer) "
          "(IntLiteral 1)))", 1);
    check("unterminated string does not drop the next declaration",
          "s: string = \"abc\ny: integer = 10;",
          "(Program (VarDecl y (Type integer) (IntLiteral 10)))", 1);
    check("invalid char at top level reports only the lexical error", "@\nx: integer;",
          "(Program (VarDecl x (Type integer)))", 1);
    check("missing ')' before '{' does not cascade",
          "g: function void () = { if (a > 0 { return; } x = 1; }",
          "(Program (FuncDecl g (Type void) (ParamList) (Block (Error) (ExprStmt (AssignExpr = "
          "(Identifier x) (IntLiteral 1))))))", 1);
    check("error in function header skips whole body",
          "f: function integer ( x integer ) = { return 1; }\ny: integer = 2;",
          "(Program (VarDecl y (Type integer) (IntLiteral 2)))", 1);

    // ---- پایداری: هرگز گیر نکند یا crash نکند ----
    {
        const char* garbage[] = {"}}} ;;; )))", "(((", "x: : : ;", "f: function", "{ { {",
                                 "a b c d", "x: integer = {1,2", "if if if else else",
                                 "f: function void () = { if (", "\"unterminated", "'", "/*"};
        int n = 0;
        for (const char* g : garbage) {
            Diagnostics d;
            parse(g, d);  // فقط باید برگردد
            ++n;
        }
        std::cout << "ok   garbage inputs terminate (" << n << " cases)\n";
    }
    checkErrors("two independent errors reported separately",
                "x: integer = ;\ny: integer = ;", 2);

    std::cout << (failures ? "FAILURES: " : "all passed") << (failures ? std::to_string(failures) : "")
              << "\n";
    return failures ? 1 : 0;
}
