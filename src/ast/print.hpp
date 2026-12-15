#pragma once

#include <iosfwd>

namespace ast {

struct Program;

void PrintAst(const Program& program, std::ostream& out);

} // namespace ast
