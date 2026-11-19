#include "ast.hpp"

namespace minorb {

void printAst(const Node& n, std::ostream& os, int indent) {
    os << std::string(static_cast<size_t>(indent) * 2, ' ') << nodeKindName(n.kind);
    if (!n.text.empty()) os << "(" << n.text << ")";
    os << "  @" << n.loc.line << ":" << n.loc.column;
    if (!n.typeAnnotation.empty()) os << "  : " << n.typeAnnotation;
    os << "\n";
    for (const auto& c : n.children) printAst(*c, os, indent + 1);
}

std::string toSexpr(const Node& n) {
    std::string s = "(";
    s += nodeKindName(n.kind);
    if (!n.text.empty()) s += " " + n.text;
    for (const auto& c : n.children) s += " " + toSexpr(*c);
    s += ")";
    return s;
}

}  // namespace minorb
