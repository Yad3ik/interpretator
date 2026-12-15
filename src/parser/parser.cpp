#include "parser/parser.hpp"

#include "common/diagnostic.hpp"
#include "parser/ast_builder.hpp"
#include "parser/grammar.hpp"

#include <cassert>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace parser {
namespace {

struct FinishProduction {
    ProductionIndex production;
    std::size_t first_value;
    std::size_t first_token;
};

using StackItem = std::variant<Symbol, FinishProduction>;

std::string DescribeKind(TokenKind kind) {
    const auto spelling = KindLexeme(kind);
    if (spelling.empty()) {
        return std::string(KindRepr(kind));
    }
    return std::format("'{}'", spelling);
}

std::string ExpectedKinds(const ParseTable::value_type& row) {
    std::string result;
    for (std::size_t index = 0; index < row.size(); ++index) {
        if (row[index]) {
            if (!result.empty()) {
                result += ", ";
            }
            result += DescribeKind(static_cast<TokenKind>(index));
        }
    }
    return result;
}

[[noreturn]] void UnexpectedToken(const Token& token, std::string_view expected) {
    const auto received = token.lexeme.empty() ? DescribeKind(token.kind)
                                               : std::format("'{}'", token.lexeme);
    throw MFYError({Stage::Syntax, token.range.start,
                    std::format("ожидалось {}, получено {}", expected, received)});
}

Range ProductionRange(std::span<const Token> consumed, Position start) {
    if (!consumed.empty() && consumed.back().kind == TokenKind::End) {
        consumed = consumed.first(consumed.size() - 1);
    }
    return {start, consumed.empty() ? start : consumed.back().range.end};
}

} // namespace

ast::Program Parse(std::span<const Token> tokens) {
    if (tokens.empty() || tokens.back().kind != TokenKind::End) {
        const auto position = tokens.empty() ? Position{1, 1} : tokens.back().range.end;
        throw MFYError({Stage::Syntax, position, "нет завершающего EOF"});
    }

    const auto& grammar = MfyGrammar();
    const auto& table = MfyParseTable();
    std::vector<StackItem> stack{Symbol{grammar.start}};
    std::vector<detail::ParseValue> values;
    std::size_t cursor = 0;

    while (!stack.empty()) {
        const auto item = stack.back();
        stack.pop_back();

        if (const auto* finish = std::get_if<FinishProduction>(&item)) {
            const auto& production = grammar.productions[finish->production];
            const auto parts = std::span(values).subspan(finish->first_value);
            assert(parts.size() == production.rhs.size());
            const auto consumed = tokens.subspan(finish->first_token, cursor - finish->first_token);
            const auto range = ProductionRange(consumed, tokens[finish->first_token].range.start);
            auto value = detail::BuildNode(production, parts, range);
            values.resize(finish->first_value);
            values.push_back(std::move(value));
            continue;
        }

        const auto symbol = std::get<Symbol>(item);
        assert(cursor < tokens.size());
        const auto& token = tokens[cursor];
        if (const auto* terminal = std::get_if<TokenKind>(&symbol)) {
            if (*terminal != token.kind) {
                UnexpectedToken(token, DescribeKind(*terminal));
            }
            values.emplace_back(&token);
            ++cursor;
            continue;
        }

        const auto& row = table[static_cast<std::size_t>(std::get<Nonterminal>(symbol))];
        const auto production_index = row.at(static_cast<std::size_t>(token.kind));
        if (!production_index) {
            UnexpectedToken(token, ExpectedKinds(row));
        }

        
        stack.emplace_back(FinishProduction{*production_index, values.size(), cursor});
        const auto& rhs = grammar.productions[*production_index].rhs;
        stack.insert(stack.end(), rhs.rbegin(), rhs.rend());
    }

    if (cursor != tokens.size()) {
        UnexpectedToken(tokens[cursor], DescribeKind(TokenKind::End));
    }
    assert(values.size() == 1);
    return std::get<ast::Program>(std::move(values.back()));
}

} // namespace parser
