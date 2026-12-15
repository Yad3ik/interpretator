#include "parser/grammar.hpp"

#include <algorithm>
#include <bitset>
#include <format>
#include <span>
#include <stdexcept>
#include <string_view>

namespace parser {

const Grammar& MfyGrammar() {
    using enum Nonterminal;

    static const Grammar kGrammar{
        .start = Program,
        .productions = {
            // Программа
            {Program, {TopItems, TokenKind::End}},
            {TopItems, {TopItem, TopItems}},
            {TopItems, {}},
            {TopItem, {FuncDef}},
            {TopItem, {TypeDef}},
            {TopItem, {Statement}},

            // Определения
            {FuncDef, {TokenKind::Def, Name, TokenKind::LParen, Params,
                       TokenKind::RParen, ReturnType, Block}},
            {Params, {Param, ParamsTail}},
            {Params, {}},
            {ParamsTail, {TokenKind::Comma, Param, ParamsTail}},
            {ParamsTail, {}},
            {Param, {Name, TokenKind::Colon, TypeSpec}},
            {ReturnType, {TokenKind::Colon, TypeSpec}},
            {ReturnType, {}},
            {TypeDef, {TokenKind::Type, TokenKind::Ident, TokenKind::LBrace,
                       FieldDecls, TokenKind::RBrace}},
            {FieldDecls, {FieldDecl, FieldDecls}},
            {FieldDecls, {}},
            {FieldDecl, {NameList, TokenKind::Colon, TypeSpec, TokenKind::Semi}},

            // Типы
            {TypeSpec, {TypeModifier, BaseType, OptionalDims}},
            {TypeModifier, {TokenKind::Modword}},
            {TypeModifier, {}},
            {BaseType, {TokenKind::Int}},
            {BaseType, {TokenKind::Real}},
            {BaseType, {TokenKind::Bool}},
            {BaseType, {TokenKind::Str}},
            {BaseType, {TokenKind::Void}},
            {BaseType, {TokenKind::Ident}},
            {OptionalDims, {Dims}},
            {OptionalDims, {}},
            {Dims, {TokenKind::LBracket, DimsBody, TokenKind::RBracket}},
            {DimsBody, {ExprList}},
            {DimsBody, {TokenKind::Comma, DimsCommas}},
            {DimsBody, {}},
            {DimsCommas, {TokenKind::Comma, DimsCommas}},
            {DimsCommas, {}},

            // Инструкции
            {Statement, {Block}},
            {Statement, {LetDecl, TokenKind::Semi}},
            {Statement, {IfStmt}},
            {Statement, {WhileStmt}},
            {Statement, {ForStmt}},
            {Statement, {TokenKind::Break, TokenKind::Semi}},
            {Statement, {TokenKind::Continue, TokenKind::Semi}},
            {Statement, {TokenKind::Return, OptionalExpr, TokenKind::Semi}},
            {Statement, {TokenKind::Print, Expr, TokenKind::Semi}},
            {Statement, {SimpleStmt, TokenKind::Semi}},
            {Block, {TokenKind::LBrace, Statements, TokenKind::RBrace}},
            {Statements, {Statement, Statements}},
            {Statements, {}},
            {LetDecl, {TokenKind::Let, NameList, TokenKind::Colon, TypeSpec, LetInitializer}},
            {LetInitializer, {TokenKind::Assign, Expr}},
            {LetInitializer, {}},
            {NameList, {Name, NameListTail}},
            {NameListTail, {TokenKind::Comma, Name, NameListTail}},
            {NameListTail, {}},
            {SimpleStmt, {Expr, SimpleAssignTail}},
            {SimpleAssignTail, {TokenKind::Assign, Expr}},
            {SimpleAssignTail, {}},
            {OptionalExpr, {Expr}},
            {OptionalExpr, {}},
            {IfStmt, {TokenKind::If, Expr, Block, ElseClause}},
            {ElseClause, {TokenKind::Else, ElseBranch}},
            {ElseClause, {}},
            {ElseBranch, {IfStmt}},
            {ElseBranch, {Block}},
            {WhileStmt, {TokenKind::While, Expr, Block}},
            {ForStmt, {TokenKind::For, ForHeaderForm, Block}},
            // обрабатываю '('
            {ForHeaderForm, {TokenKind::LParen, ForHeader, TokenKind::RParen}},
            {ForHeaderForm, {ForHeader}},
            {ForHeader, {OptionalForInit, TokenKind::Semi, OptionalExpr, TokenKind::Semi, ForStep}},
            {OptionalForInit, {ForInit}},
            {OptionalForInit, {}},
            {ForInit, {LetDecl}},
            {ForInit, {SimpleStmt}},
            {ForStep, {SimpleStmt}},
            {ForStep, {}},

            // Выражения от низшего приоритета к высшему
            {Expr, {Ternary, AssignExprTail}},
            {AssignExprTail, {TokenKind::Walrus, Expr}},
            {AssignExprTail, {}},
            {Ternary, {OrExpr, TernaryTail}},
            {TernaryTail, {TokenKind::CondArrow, Expr, TokenKind::Pipe, Ternary}},
            {TernaryTail, {}},
            {OrExpr, {AndExpr, OrTail}},
            {OrTail, {TokenKind::Or, AndExpr, OrTail}},
            {OrTail, {}},
            {AndExpr, {EqExpr, AndTail}},
            {AndTail, {TokenKind::And, EqExpr, AndTail}},
            {AndTail, {}},
            {EqExpr, {RelExpr, EqTail}},
            {EqTail, {TokenKind::Eq, RelExpr}},
            {EqTail, {TokenKind::Ne, RelExpr}},
            {EqTail, {}},
            {RelExpr, {AddExpr, RelTail}},
            {RelTail, {TokenKind::Lt, AddExpr}},
            {RelTail, {TokenKind::Le, AddExpr}},
            {RelTail, {TokenKind::Gt, AddExpr}},
            {RelTail, {TokenKind::Ge, AddExpr}},
            {RelTail, {}},
            {AddExpr, {MulExpr, AddTail}},
            {AddTail, {TokenKind::Plus, MulExpr, AddTail}},
            {AddTail, {TokenKind::Minus, MulExpr, AddTail}},
            {AddTail, {}},
            {MulExpr, {Unary, MulTail}},
            {MulTail, {TokenKind::Star, Unary, MulTail}},
            {MulTail, {TokenKind::Slash, Unary, MulTail}},
            {MulTail, {TokenKind::Percent, Unary, MulTail}},
            {MulTail, {}},
            {Unary, {TokenKind::Inc, Unary}},
            {Unary, {TokenKind::Dec, Unary}},
            {Unary, {TokenKind::Plus, Unary}},
            {Unary, {TokenKind::Minus, Unary}},
            {Unary, {TokenKind::Not, Unary}},
            {Unary, {TokenKind::Dollar, Unary}},
            {Unary, {TokenKind::Amp, Unary}},
            {Unary, {Postfix}},
            {Postfix, {Primary, PostfixTail}},
            {PostfixTail, {TokenKind::LBracket, Expr, TokenKind::RBracket, PostfixTail}},
            {PostfixTail, {TokenKind::Dot, Name, PostfixTail}},
            {PostfixTail, {TokenKind::PtrArrow, Name, PostfixTail}},
            {PostfixTail, {}},
            {Primary, {Name, OptionalArgs}},
            {Primary, {CastType, TokenKind::LParen, Expr, TokenKind::RParen}},
            {Primary, {TokenKind::LParen, Expr, TokenKind::RParen}},
            {Primary, {TokenKind::LBracket, OptionalExprList, TokenKind::RBracket}},
            {Primary, {TokenKind::IntLit}},
            {Primary, {TokenKind::RealLit}},
            {Primary, {TokenKind::StrLit}},
            {Primary, {TokenKind::True}},
            {Primary, {TokenKind::False}},
            {Primary, {TokenKind::Null}},
            {OptionalArgs, {Args}},
            {OptionalArgs, {}},
            {Args, {TokenKind::LParen, OptionalExprList, TokenKind::RParen}},
            {OptionalExprList, {ExprList}},
            {OptionalExprList, {}},
            {ExprList, {Expr, ExprListTail}},
            {ExprListTail, {TokenKind::Comma, Expr, ExprListTail}},
            {ExprListTail, {}},
            {CastType, {TokenKind::Int}},
            {CastType, {TokenKind::Real}},
            {CastType, {TokenKind::Bool}},
            {CastType, {TokenKind::Str}},
            {Name, {TokenKind::Ident}},
            {Name, {TokenKind::Modword}},
        },
    };
    return kGrammar;
}

namespace {

using NullableSet = std::array<bool, kNonterminalCount>;
using TokenSet = std::bitset<kTokenKindCount>;
using TokenSets = std::array<TokenSet, kNonterminalCount>;

struct SequenceFirst {
    TokenSet tokens;
    bool nullable;
};

constexpr std::size_t Index(Nonterminal symbol) {
    return static_cast<std::size_t>(symbol);
}

bool AddTokens(TokenSet& destination, const TokenSet& source) {
    const TokenSet combined = destination | source;
    if (combined == destination) {
        return false;
    }
    destination = combined;
    return true;
}

NullableSet ComputeNullable(const Grammar& grammar) {
    NullableSet nullable{};
    const auto is_nullable = [&nullable](const Symbol& symbol) {
        const auto* nonterminal = std::get_if<Nonterminal>(&symbol);
        return nonterminal && nullable.at(Index(*nonterminal));
    };

    bool changed;
    do {
        changed = false;
        for (const auto& production : grammar.productions) {
            auto& can_be_empty = nullable.at(Index(production.lhs));
            if (!can_be_empty && std::ranges::all_of(production.rhs, is_nullable)) {
                can_be_empty = true;
                changed = true;
            }
        }
    } while (changed);

    return nullable;
}

SequenceFirst FirstOf(std::span<const Symbol> sequence,
                      const NullableSet& nullable, const TokenSets& first) {
    TokenSet tokens;
    for (const Symbol& symbol : sequence) {
        if (const auto* terminal = std::get_if<TokenKind>(&symbol)) {
            tokens.set(static_cast<std::size_t>(*terminal));
            return {tokens, false};
        }

        const auto index = Index(std::get<Nonterminal>(symbol));
        tokens |= first.at(index);
        if (!nullable.at(index)) {
            return {tokens, false};
        }
    }
    return {tokens, true};
}

TokenSets ComputeFirst(const Grammar& grammar, const NullableSet& nullable) {
    TokenSets first{};
    bool changed;
    do {
        changed = false;
        for (const auto& production : grammar.productions) {
            const auto rhs = FirstOf(production.rhs, nullable, first);
            changed |= AddTokens(first.at(Index(production.lhs)), rhs.tokens);
        }
    } while (changed);

    return first;
}

TokenSets ComputeFollow(const Grammar& grammar, const NullableSet& nullable,
                        const TokenSets& first) {
    TokenSets follow{};
    follow.at(Index(grammar.start)).set(static_cast<std::size_t>(TokenKind::End));

    bool changed;
    do {
        changed = false;
        for (const auto& production : grammar.productions) {
            TokenSet after = follow.at(Index(production.lhs)); // возможные после текущего символа токены

            for (auto symbol = production.rhs.rbegin(); symbol != production.rhs.rend(); ++symbol) {
                if (const auto* terminal = std::get_if<TokenKind>(&*symbol)) {
                    after.reset();
                    after.set(static_cast<std::size_t>(*terminal));
                    continue;
                }

                const auto index = Index(std::get<Nonterminal>(*symbol));
                changed |= AddTokens(follow.at(index), after);
                if (!nullable.at(index)) {
                    after.reset();
                }
                after |= first.at(index);
            }
        }
    } while (changed);

    return follow;
}

std::optional<ProductionIndex> PreferParenthesizedFor(
    const Grammar& grammar, TokenKind lookahead, ProductionIndex previous, ProductionIndex current) {
    const auto& previous_rule = grammar.productions[previous];
    const auto& current_rule = grammar.productions[current];
    if (lookahead != TokenKind::LParen || current_rule.lhs != Nonterminal::ForHeaderForm) {
        return std::nullopt;
    }

    // обработка '(' после for 
    constexpr std::array<Symbol, 3> parenthesized{
        TokenKind::LParen, Nonterminal::ForHeader, TokenKind::RParen};
    constexpr std::array<Symbol, 1> bare{Nonterminal::ForHeader};
    if (std::ranges::equal(previous_rule.rhs, parenthesized) &&
        std::ranges::equal(current_rule.rhs, bare)) {
        return previous;
    }
    if (std::ranges::equal(current_rule.rhs, parenthesized) &&
        std::ranges::equal(previous_rule.rhs, bare)) {
        return current;
    }
    return std::nullopt;
}

std::string_view LookaheadSource(const SequenceFirst& rhs, const TokenSet& follow,
                                 std::size_t token) {
    if (!rhs.tokens.test(token)) {
        return "FOLLOW";
    }
    return rhs.nullable && follow.test(token) ? "FIRST и FOLLOW" : "FIRST";
}

} // namespace

ParseTable BuildParseTable(const Grammar& grammar) {
    const auto nullable = ComputeNullable(grammar);
    const auto first = ComputeFirst(grammar, nullable);
    const auto follow = ComputeFollow(grammar, nullable, first);

    ParseTable table{};
    for (ProductionIndex index = 0; index < grammar.productions.size(); ++index) {
        const auto& production = grammar.productions[index];
        const auto row = Index(production.lhs);
        const auto rhs = FirstOf(production.rhs, nullable, first);
        TokenSet lookaheads = rhs.tokens;
        if (rhs.nullable) {
            lookaheads |= follow.at(row);
        }

        for (std::size_t token = 0; token < kTokenKindCount; ++token) {
            if (!lookaheads.test(token)) {
                continue;
            }

            auto& cell = table.at(row)[token];
            if (!cell) {
                cell = index;
                continue;
            }

            const auto kind = static_cast<TokenKind>(token);
            if (const auto preferred = PreferParenthesizedFor(grammar, kind, *cell, index)) {
                cell = preferred;
                continue;
            }
            /* ну если ошибок нет в правилах то не дойдем сюда, потом можно обработку написать нормальную (мне лень) */
            throw std::logic_error("Some error in LL(1)");
        }
    }
    return table;
}

const ParseTable& MfyParseTable() {
    static const ParseTable kTable = BuildParseTable(MfyGrammar());
    return kTable;
}

} // namespace parser
