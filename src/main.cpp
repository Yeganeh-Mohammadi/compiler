#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "ast/ast.hpp"
#include "common/diagnostics.hpp"
#include "highlighter/highlighter.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"

using namespace minorb;

static void usage() {
    std::cerr << "usage: minorb <file.bm> [mode] [-o <output file>]\n"
                 "modes:\n"
                 "  --tokens      print the token stream (default)\n"
                 "  --ast         print the abstract syntax tree\n"
                 "  --highlight   print the source with ANSI syntax colors\n"
                 "  --html        produce a standalone HTML page with syntax colors\n"
                 "  -o <file>     write the result to a file instead of stdout\n";
}

#ifdef _WIN32
// فعال‌کردن ANSI escape code در کنسول ویندوز
static void enableAnsiOnWindows() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode))
        SetConsoleMode(h, mode | 0x0004 /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */);
}
#endif

int main(int argc, char** argv) {
    if (argc < 2) {
        usage();
        return 2;
    }
    std::string mode = "--tokens";
    std::string outPath;
    for (int i = 2; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--tokens") || !std::strcmp(argv[i], "--ast") ||
            !std::strcmp(argv[i], "--highlight") || !std::strcmp(argv[i], "--html")) {
            mode = argv[i];
        } else if (!std::strcmp(argv[i], "-o") && i + 1 < argc) {
            outPath = argv[++i];
        } else {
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
    const std::string source = ss.str();

    Diagnostics diag;
    Lexer lexer(source, argv[1], diag);
    auto tokens = lexer.tokenize();

    std::string output;
    if (mode == "--tokens") {
        std::ostringstream os;
        for (const auto& t : tokens) {
            os << t.loc.line << ":" << t.loc.column << "\t" << tokenTypeName(t.type);
            if (t.type != TokenType::Eof) os << "(" << t.lexeme << ")";
            os << "\n";
        }
        output = os.str();
    } else {
        Parser parser(tokens, diag);
        NodePtr program = parser.parseProgram();
        if (mode == "--ast") {
            std::ostringstream os;
            printAst(*program, os);
            output = os.str();
        } else {
            auto cats = classifyTokens(tokens, *program);
            output = (mode == "--html") ? renderHtml(source, tokens, cats, argv[1])
                                        : renderAnsi(source, tokens, cats);
        }
    }

    if (!outPath.empty()) {
        std::ofstream out(outPath, std::ios::binary);
        if (!out) {
            std::cerr << "cannot write " << outPath << "\n";
            return 2;
        }
        out << output;
        std::cerr << "wrote " << outPath << "\n";
    } else {
#ifdef _WIN32
        enableAnsiOnWindows();
#endif
        std::cout << output;
        if (!output.empty() && output.back() != '\n') std::cout << "\n";
    }
    diag.print(std::cerr);
    return diag.hasErrors() ? 1 : 0;
}
