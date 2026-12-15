#pragma once

#include "tokens/token.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

namespace parser {

enum class Nonterminal : std::uint8_t {
    Program,
    TopItems,
    TopItem,

    FuncDef,
    Params,
    ParamsTail,
    Param,
    ReturnType,
    TypeDef,
    FieldDecls,
    FieldDecl,

    TypeSpec,
    TypeModifier,
    BaseType,
    OptionalDims,
    Dims,
    DimsBody,
    DimsCommas,

    Statement,
    Statements,
    Block,
    LetDecl,
    LetInitializer,
    NameList,
    NameListTail,
    SimpleStmt,
    SimpleAssignTail,
    OptionalExpr,
    IfStmt,
    ElseClause,
    ElseBranch,
    WhileStmt,
    ForStmt,
    ForHeaderForm,
    ForHeader,
    OptionalForInit,
    ForInit,
    ForStep,

    Expr,
    AssignExprTail,
    Ternary,
    TernaryTail,
    OrExpr,
    OrTail,
    AndExpr,
    AndTail,
    EqExpr,
    EqTail,
    RelExpr,
    RelTail,
    AddExpr,
    AddTail,
    MulExpr,
    MulTail,
    Unary,
    Postfix,
    PostfixTail,
    Primary,
    OptionalArgs,
    Args,
    OptionalExprList,
    ExprList,
    ExprListTail,
    CastType,
    Name,

    Count
};

inline constexpr std::size_t kNonterminalCount = static_cast<std::size_t>(Nonterminal::Count);

using Symbol = std::variant<TokenKind, Nonterminal>;

struct Production {
    Nonterminal lhs;
    std::vector<Symbol> rhs; // эпсилон = empty rhs
};

struct Grammar {
    Nonterminal start;
    std::vector<Production> productions;
};

using ProductionIndex = std::size_t;

// [нетерминал][текущий TokenKind] - индекс правила грамматики
// сложная штука пиздец
using ParseTable = std::array<std::array<std::optional<ProductionIndex>, kTokenKindCount>, kNonterminalCount>; // парсер по ней и токенам построит ast

const Grammar& MfyGrammar(); // отдает нашу грамматику будет одно создание


ParseTable BuildParseTable(const Grammar& grammar);
const ParseTable& MfyParseTable(); // LL разбор
} // namespace parser
