#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>

#include "ast/ast.hpp"
#include "common/diagnostics.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"

using namespace minorb;

static void usage() {
    std::cerr << "usage: minorb <file.bm> [--tokens | --ast]\n"
                 "  --tokens   print the token stream (default)\n"
                 "  --ast      print the abstract syntax tree\n";
}

int main(int argc, char** argv) {
    if (argc < 2) {
        usage();
        return 2;
    }
    bool wantAst = false;
    for (int i = 2; i < argc; ++i) {
        if (std::strcmp(argv[i], "--ast") == 0) wantAst = true;
        else if (std::strcmp(argv[i], "--tokens") == 0) wantAst = false;
        else {
            usage();
            return 2;
        }
    }

    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::cerr << "cannot open " << argv[1] << "\n";
        return 2;
    }
    std::stringstream ss;
    ss << in.rdbuf();

    Diagnostics diag;
    Lexer lexer(ss.str(), argv[1], diag);
    auto tokens = lexer.tokenize();

    if (!wantAst) {
        for (const auto& t : tokens) {
            std::cout << t.loc.line << ":" << t.loc.column << "\t" << tokenTypeName(t.type);
            if (t.type != TokenType::Eof) std::cout << "(" << t.lexeme << ")";
            std::cout << "\n";
        }
    } else {
        Parser parser(tokens, diag);
        NodePtr program = parser.parseProgram();
        printAst(*program, std::cout);
    }
    diag.print(std::cerr);
    return diag.hasErrors() ? 1 : 0;
}
