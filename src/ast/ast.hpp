#pragma once

#include "common/source.hpp"
#include "tokens/token.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace ast {

struct Identifier {
    Range range;
    std::string text;
};

struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct IntLit {
    Range range;
    std::int64_t value;
};

struct RealLit {
    Range range;
    double value;
};

struct StrLit {
    Range range;
    std::string value;
};

struct BoolLit {
    Range range;
    bool value;
};

struct NullLit {
    Range range;
};

struct ArrayLit {
    Range range;
    std::vector<Expr> elements;
};

struct Name {
    Range range;
    std::string text;
};

struct Call {
    Range range;
    Identifier name;
    std::vector<Expr> arguments;
};

struct Cast {
    Range range;
    TokenKind target_type;
    ExprPtr operand;
};

struct Index {
    Range range;
    ExprPtr array;
    ExprPtr index;
};

struct Member {
    Range range;
    ExprPtr object;
    Identifier field;
};

struct PtrMember {
    Range range;
    ExprPtr pointer;
    Identifier field;
};

struct Unary {
    Range range;
    TokenKind op;
    ExprPtr operand;
};

struct Binary {
    Range range;
    TokenKind op;
    ExprPtr left;
    ExprPtr right;
};

struct Logical {
    Range range;
    TokenKind op;
    ExprPtr left;
    ExprPtr right;
};

struct Ternary {
    Range range;
    ExprPtr condition;
    ExprPtr then_value;
    ExprPtr else_value;
};

struct AssignExpr {
    Range range;
    ExprPtr target;
    ExprPtr value;
};

struct Expr {
    std::variant<IntLit, RealLit, StrLit, BoolLit, NullLit, ArrayLit, Name, Call,
                 Cast, Index, Member, PtrMember, Unary, Binary, Logical,
                 Ternary, AssignExpr> node;
};

struct TypeSpec {
    Range range;
    std::string modifier;
    std::string base;
    // у скаляров rank=0
    std::size_t rank;
    std::vector<Expr> sizes;
};

struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;

struct Block {
    Range range;
    std::vector<Stmt> statements;
};

struct Let {
    Range range;
    std::vector<Identifier> names;
    TypeSpec type;
    ExprPtr initializer;
};

struct Assign {
    Range range;
    ExprPtr target;
    ExprPtr value;
};

struct ExprStmt {
    Range range;
    ExprPtr expression;
};

struct Print {
    Range range;
    ExprPtr expression;
};

struct If {
    Range range;
    ExprPtr condition;
    Block then_branch;
    StmtPtr else_branch;
};

struct While {
    Range range;
    ExprPtr condition;
    Block body;
};

struct For {
    Range range;
    StmtPtr init;
    ExprPtr condition;
    StmtPtr step;
    Block body;
};

struct Break {
    Range range;
};

struct Continue {
    Range range;
};

struct Return {
    Range range;
    ExprPtr value;
};

struct Stmt {
    std::variant<Block, Let, Assign, ExprStmt, Print, If, While, For, Break,
                 Continue, Return> node;
};

struct Param {
    Range range;
    Identifier name;
    TypeSpec type;
};

struct FuncDef {
    Range range;
    Identifier name;
    std::vector<Param> parameters;
    std::optional<TypeSpec> return_type;
    Block body;
};

struct Field {
    Range range;
    std::vector<Identifier> names;
    TypeSpec type;
};

struct TypeDef {
    Range range;
    Identifier name;
    std::vector<Field> fields;
};

using TopItem = std::variant<FuncDef, TypeDef, Stmt>;

struct Program {
    Range range;
    std::vector<TopItem> items;
};

} // namespace ast
