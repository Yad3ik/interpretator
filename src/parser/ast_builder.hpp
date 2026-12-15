#pragma once

#include "ast/ast.hpp"
#include "parser/grammar.hpp"

#include <span>

namespace parser::detail {

struct Dimensions {
    std::size_t rank;
    std::vector<ast::Expr> sizes;
};

struct ForClauses {
    ast::StmtPtr init;
    ast::ExprPtr condition;
    ast::StmtPtr step;
};

struct TernaryBranches {
    ast::ExprPtr then_value;
    ast::ExprPtr else_value;
};

struct BinaryOperand {
    TokenKind op;
    ast::ExprPtr right;
};

struct Subscript {
    ast::ExprPtr index;
    Position end;
};

struct FieldAccess {
    TokenKind op;
    ast::Identifier field;
};

using PostfixOperation = std::variant<Subscript, FieldAccess>;

using ParseValue = std::variant<
    const Token*, ast::Program, ast::TopItem, std::vector<ast::TopItem>,
    ast::FuncDef, ast::TypeDef, ast::Param, std::vector<ast::Param>, ast::Field,
    std::vector<ast::Field>, ast::Identifier, std::vector<ast::Identifier>,
    ast::TypeSpec, std::optional<ast::TypeSpec>, Dimensions, std::size_t,
    ast::Block, ast::Stmt, ast::StmtPtr, std::vector<ast::Stmt>, ForClauses,
    ast::ExprPtr, std::vector<ast::Expr>, std::optional<std::vector<ast::Expr>>,
    TernaryBranches, std::vector<BinaryOperand>, std::vector<PostfixOperation>>;

ParseValue BuildNode(const Production& production, std::span<ParseValue> parts, Range range);

} // namespace parser::detail
