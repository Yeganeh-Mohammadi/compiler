#include <fstream>
#include <iostream>
#include <sstream>

#include "common/diagnostics.hpp"
#include "lexer/lexer.hpp"

using namespace minorb;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: minorb <file.bm> [--tokens]\n";
        return 2;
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

    for (const auto& t : tokens) {
        std::cout << t.loc.line << ":" << t.loc.column << "\t" << tokenTypeName(t.type);
        if (t.type != TokenType::Eof) std::cout << "(" << t.lexeme << ")";
        std::cout << "\n";
    }
    diag.print(std::cerr);
    return diag.hasErrors() ? 1 : 0;
}
