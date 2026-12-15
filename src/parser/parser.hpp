#pragma once

#include "ast/ast.hpp"
#include "tokens/token.hpp"

#include <span>

namespace parser {

// MFYError при первой синтакической ошибке
ast::Program Parse(std::span<const Token> tokens); // Tokenize -> AST ))

} // namespace parser
