#include "parser/ast_builder.hpp"

#include <algorithm>
#include <charconv>
#include <stdexcept>
#include <utility>

namespace parser::detail {
namespace {

using Parts = std::span<ParseValue>;

template <typename T>
T Take(Parts parts, std::size_t index) {
    return std::get<T>(std::move(parts[index]));
}

const Token& ReadToken(Parts parts, std::size_t index) {
    return *std::get<const Token*>(parts[index]);
}

ast::Identifier ReadIdentifier(const Token& token) {
    return {token.range, token.lexeme};
}

template <typename T>
std::vector<T> AppendReversed(Parts parts, std::size_t item, std::size_t tail) {
    auto list = Take<std::vector<T>>(parts, tail);
    list.push_back(Take<T>(parts, item));
    return list;
}

template <typename T>
std::vector<T> InSourceOrder(std::vector<T> reversed) {
    std::ranges::reverse(reversed);
    return reversed;
}

template <typename T>
ast::ExprPtr MakeExpr(T node) {
    return std::make_unique<ast::Expr>(ast::Expr{std::move(node)});
}

template <typename T>
void SetRange(T& wrapped, Range range) {
    std::visit([range](auto& node) { node.range = range; }, wrapped.node);
}

Range ExprRange(const ast::Expr& expr) {
    return std::visit([](const auto& node) { return node.range; }, expr.node);
}

template <typename T>
T ReadNumber(const Token& token) {
    T value{};
    const auto* begin = token.lexeme.data();
    const auto* end = begin + token.lexeme.size();
    std::from_chars(begin, end, value);
    return value;
}

char DecodeEscape(char symbol) {
    switch (symbol) {
        case 'n': return '\n';
        case 't': return '\t';
        case 'r': return '\r';
        default: return symbol;
    }
}

std::string ReadString(const Token& token) {
    const auto& text = token.lexeme;
    std::string value;
    value.reserve(text.size() - 2);
    for (std::size_t index = 1; index < text.size() - 1; ++index) {
        char symbol = text[index];
        if (symbol == '\\') {
            symbol = DecodeEscape(text[++index]);
        }
        value.push_back(symbol);
    }
    return value;
}

ast::Stmt BuildStatement(const Production& production, Parts parts, Range range) {
    if (const auto* terminal = std::get_if<TokenKind>(&production.rhs.front())) {
        switch (*terminal) {
            case TokenKind::Break: return {ast::Break{range}};
            case TokenKind::Continue: return {ast::Continue{range}};
            case TokenKind::Return: return {ast::Return{range, Take<ast::ExprPtr>(parts, 1)}};
            case TokenKind::Print: return {ast::Print{range, Take<ast::ExprPtr>(parts, 1)}};
            default: throw std::logic_error("неизвестное правило инструкции");
        }
    }
    if (auto* block = std::get_if<ast::Block>(&parts[0])) {
        return {std::move(*block)};
    }
    auto statement = Take<ast::Stmt>(parts, 0);
    SetRange(statement, range);
    return statement;
}

ast::ExprPtr BuildPrimary(Parts parts, Range range) {
    if (auto* name = std::get_if<ast::Identifier>(&parts[0])) {
        auto args = Take<std::optional<std::vector<ast::Expr>>>(parts, 1);
        if (args) {
            return MakeExpr(ast::Call{range, std::move(*name), std::move(*args)});
        }
        return MakeExpr(ast::Name{range, std::move(name->text)});
    }

    const auto& token = ReadToken(parts, 0);
    switch (token.kind) {
        case TokenKind::IntLit:
            return MakeExpr(ast::IntLit{range, ReadNumber<std::int64_t>(token)});
        case TokenKind::RealLit:
            return MakeExpr(ast::RealLit{range, ReadNumber<double>(token)});
        case TokenKind::StrLit:
            return MakeExpr(ast::StrLit{range, ReadString(token)});
        case TokenKind::True:
        case TokenKind::False:
            return MakeExpr(ast::BoolLit{range, token.kind == TokenKind::True});
        case TokenKind::Null:
            return MakeExpr(ast::NullLit{range});
        case TokenKind::Int:
        case TokenKind::Real:
        case TokenKind::Bool:
        case TokenKind::Str:
            return MakeExpr(ast::Cast{range, token.kind, Take<ast::ExprPtr>(parts, 2)});
        case TokenKind::LParen: {
            auto expr = Take<ast::ExprPtr>(parts, 1);
            SetRange(*expr, range);
            return expr;
        }
        case TokenKind::LBracket:
            return MakeExpr(ast::ArrayLit{range, Take<std::vector<ast::Expr>>(parts, 1)});
        default:
            throw std::logic_error("неизвестное правило");
    }
}

ast::ExprPtr FoldBinary(Parts parts) {
    auto left = Take<ast::ExprPtr>(parts, 0);
    auto reversed = Take<std::vector<BinaryOperand>>(parts, 1);
    for (auto operand = reversed.rbegin(); operand != reversed.rend(); ++operand) {
        const Range range{ExprRange(*left).start, ExprRange(*operand->right).end};
        if (operand->op == TokenKind::And || operand->op == TokenKind::Or) {
            left = MakeExpr(ast::Logical{range, operand->op, std::move(left),
                                         std::move(operand->right)});
        } else {
            left = MakeExpr(ast::Binary{range, operand->op, std::move(left),
                                        std::move(operand->right)});
        }
    }
    return left;
}

std::vector<BinaryOperand> BuildBinaryTail(Parts parts) {
    if (parts.empty()) {
        return {};
    }
    auto tail = parts.size() == 3 ? Take<std::vector<BinaryOperand>>(parts, 2)
                                  : std::vector<BinaryOperand>{};
    tail.push_back({ReadToken(parts, 0).kind, Take<ast::ExprPtr>(parts, 1)});
    return tail;
}

ast::ExprPtr FoldPostfix(Parts parts) {
    auto expr = Take<ast::ExprPtr>(parts, 0);
    auto reversed = Take<std::vector<PostfixOperation>>(parts, 1);
    for (auto operation = reversed.rbegin(); operation != reversed.rend(); ++operation) {
        const auto start = ExprRange(*expr).start;
        if (auto* subscript = std::get_if<Subscript>(&*operation)) {
            expr = MakeExpr(ast::Index{{start, subscript->end}, std::move(expr),
                                       std::move(subscript->index)});
            continue;
        }

        auto& access = std::get<FieldAccess>(*operation);
        const Range range{start, access.field.range.end};
        if (access.op == TokenKind::Dot) {
            expr = MakeExpr(ast::Member{range, std::move(expr), std::move(access.field)});
        } else {
            expr = MakeExpr(ast::PtrMember{range, std::move(expr), std::move(access.field)});
        }
    }
    return expr;
}

std::vector<PostfixOperation> BuildPostfixTail(Parts parts) {
    if (parts.empty()) {
        return {};
    }
    const auto op = ReadToken(parts, 0).kind;
    if (op == TokenKind::LBracket) {
        auto tail = Take<std::vector<PostfixOperation>>(parts, 3);
        tail.emplace_back(Subscript{Take<ast::ExprPtr>(parts, 1), ReadToken(parts, 2).range.end});
        return tail;
    }
    auto tail = Take<std::vector<PostfixOperation>>(parts, 2);
    tail.emplace_back(FieldAccess{op, Take<ast::Identifier>(parts, 1)});
    return tail;
}

} // namespace

ParseValue BuildNode(const Production& production, Parts parts, Range range) {
    using enum Nonterminal;

    switch (production.lhs) {
        case Program:
            return ast::Program{range, InSourceOrder(Take<std::vector<ast::TopItem>>(parts, 0))};
        case TopItems:
            return parts.empty() ? std::vector<ast::TopItem>{}
                                 : AppendReversed<ast::TopItem>(parts, 0, 1);
        case TopItem:
            if (auto* function = std::get_if<ast::FuncDef>(&parts[0])) {
                return ast::TopItem{std::move(*function)};
            }
            if (auto* type = std::get_if<ast::TypeDef>(&parts[0])) {
                return ast::TopItem{std::move(*type)};
            }
            return ast::TopItem{Take<ast::Stmt>(parts, 0)};

        case FuncDef:
            return ast::FuncDef{range, Take<ast::Identifier>(parts, 1),
                                Take<std::vector<ast::Param>>(parts, 3),
                                Take<std::optional<ast::TypeSpec>>(parts, 5),
                                Take<ast::Block>(parts, 6)};
        case Params:
            return parts.empty() ? std::vector<ast::Param>{}
                                 : InSourceOrder(AppendReversed<ast::Param>(parts, 0, 1));
        case ParamsTail:
            return parts.empty() ? std::vector<ast::Param>{}
                                 : AppendReversed<ast::Param>(parts, 1, 2);
        case Param:
            return ast::Param{range, Take<ast::Identifier>(parts, 0), Take<ast::TypeSpec>(parts, 2)};
        case ReturnType:
            return parts.empty() ? std::optional<ast::TypeSpec>{}
                                 : std::optional{Take<ast::TypeSpec>(parts, 1)};
        case TypeDef:
            return ast::TypeDef{range, ReadIdentifier(ReadToken(parts, 1)),
                                InSourceOrder(Take<std::vector<ast::Field>>(parts, 3))};
        case FieldDecls:
            return parts.empty() ? std::vector<ast::Field>{}
                                 : AppendReversed<ast::Field>(parts, 0, 1);
        case FieldDecl:
            return ast::Field{range, Take<std::vector<ast::Identifier>>(parts, 0),
                              Take<ast::TypeSpec>(parts, 2)};

        case TypeSpec: {
            const auto* modifier = Take<const Token*>(parts, 0);
            auto dimensions = Take<Dimensions>(parts, 2);
            return ast::TypeSpec{range, modifier ? modifier->lexeme : std::string{},
                                 ReadToken(parts, 1).lexeme, dimensions.rank,
                                 std::move(dimensions.sizes)};
        }
        case TypeModifier:
            return parts.empty() ? nullptr : Take<const Token*>(parts, 0);
        case BaseType:
        case CastType:
            return Take<const Token*>(parts, 0);
        case OptionalDims:
            return parts.empty() ? Dimensions{0, {}} : Take<Dimensions>(parts, 0);
        case Dims:
            return Take<Dimensions>(parts, 1);
        case DimsBody: {
            if (parts.empty()) {
                return Dimensions{1, {}};
            }
            if (parts.size() == 2) {
                return Dimensions{2 + Take<std::size_t>(parts, 1), {}};
            }
            auto sizes = Take<std::vector<ast::Expr>>(parts, 0);
            return Dimensions{sizes.size(), std::move(sizes)};
        }
        case DimsCommas:
            return parts.empty() ? std::size_t{0} : 1 + Take<std::size_t>(parts, 1);

        case Statement:
            return BuildStatement(production, parts, range);
        case Block:
            return ast::Block{range, InSourceOrder(Take<std::vector<ast::Stmt>>(parts, 1))};
        case Statements:
            return parts.empty() ? std::vector<ast::Stmt>{}
                                 : AppendReversed<ast::Stmt>(parts, 0, 1);
        case LetDecl:
            return ast::Stmt{ast::Let{range, Take<std::vector<ast::Identifier>>(parts, 1),
                                      Take<ast::TypeSpec>(parts, 3),
                                      Take<ast::ExprPtr>(parts, 4)}};
        case LetInitializer:
        case SimpleAssignTail:
        case AssignExprTail:
            return parts.empty() ? ast::ExprPtr{} : Take<ast::ExprPtr>(parts, 1);
        case NameList:
            return InSourceOrder(AppendReversed<ast::Identifier>(parts, 0, 1));
        case NameListTail:
            return parts.empty() ? std::vector<ast::Identifier>{}
                                 : AppendReversed<ast::Identifier>(parts, 1, 2);
        case SimpleStmt: {
            auto target = Take<ast::ExprPtr>(parts, 0);
            auto value = Take<ast::ExprPtr>(parts, 1);
            if (value) {
                return ast::Stmt{ast::Assign{range, std::move(target), std::move(value)}};
            }
            return ast::Stmt{ast::ExprStmt{range, std::move(target)}};
        }
        case OptionalExpr:
            return parts.empty() ? ast::ExprPtr{} : Take<ast::ExprPtr>(parts, 0);
        case IfStmt:
            return ast::Stmt{ast::If{range, Take<ast::ExprPtr>(parts, 1),
                                     Take<ast::Block>(parts, 2), Take<ast::StmtPtr>(parts, 3)}};
        case ElseClause:
            return parts.empty() ? ast::StmtPtr{}
                                 : std::make_unique<ast::Stmt>(Take<ast::Stmt>(parts, 1));
        case ElseBranch:
            if (auto* block = std::get_if<ast::Block>(&parts[0])) {
                return ast::Stmt{std::move(*block)};
            }
            return Take<ast::Stmt>(parts, 0);
        case WhileStmt:
            return ast::Stmt{ast::While{range, Take<ast::ExprPtr>(parts, 1),
                                        Take<ast::Block>(parts, 2)}};
        case ForStmt: {
            auto clauses = Take<ForClauses>(parts, 1);
            return ast::Stmt{ast::For{range, std::move(clauses.init), std::move(clauses.condition),
                                      std::move(clauses.step), Take<ast::Block>(parts, 2)}};
        }
        case ForHeaderForm:
            return Take<ForClauses>(parts, parts.size() == 1 ? 0 : 1);
        case ForHeader:
            return ForClauses{Take<ast::StmtPtr>(parts, 0), Take<ast::ExprPtr>(parts, 2),
                              Take<ast::StmtPtr>(parts, 4)};
        case ForInit:
            return Take<ast::Stmt>(parts, 0);
        case OptionalForInit:
        case ForStep:
            return parts.empty() ? ast::StmtPtr{}
                                 : std::make_unique<ast::Stmt>(Take<ast::Stmt>(parts, 0));

        case Expr: {
            auto target = Take<ast::ExprPtr>(parts, 0);
            auto value = Take<ast::ExprPtr>(parts, 1);
            if (value) {
                return MakeExpr(ast::AssignExpr{range, std::move(target), std::move(value)});
            }
            return target;
        }
        case Ternary: {
            auto condition = Take<ast::ExprPtr>(parts, 0);
            auto branches = Take<TernaryBranches>(parts, 1);
            if (branches.then_value) {
                return MakeExpr(ast::Ternary{range, std::move(condition),
                                             std::move(branches.then_value),
                                             std::move(branches.else_value)});
            }
            return condition;
        }
        case TernaryTail:
            return parts.empty() ? TernaryBranches{}
                                 : TernaryBranches{Take<ast::ExprPtr>(parts, 1),
                                                   Take<ast::ExprPtr>(parts, 3)};
        case OrExpr:
        case AndExpr:
        case EqExpr:
        case RelExpr:
        case AddExpr:
        case MulExpr:
            return FoldBinary(parts);
        case OrTail:
        case AndTail:
        case EqTail:
        case RelTail:
        case AddTail:
        case MulTail:
            return BuildBinaryTail(parts);
        case Unary:
            if (parts.size() == 1) {
                return Take<ast::ExprPtr>(parts, 0);
            }
            return MakeExpr(ast::Unary{range, ReadToken(parts, 0).kind,
                                        Take<ast::ExprPtr>(parts, 1)});
        case Postfix:
            return FoldPostfix(parts);
        case PostfixTail:
            return BuildPostfixTail(parts);
        case Primary:
            return BuildPrimary(parts, range);
        case OptionalArgs:
            return parts.empty() ? std::optional<std::vector<ast::Expr>>{}
                                 : std::optional{Take<std::vector<ast::Expr>>(parts, 0)};
        case Args:
            return Take<std::vector<ast::Expr>>(parts, 1);
        case OptionalExprList:
            return parts.empty() ? std::vector<ast::Expr>{}
                                 : Take<std::vector<ast::Expr>>(parts, 0);
        case ExprList: {
            auto list = Take<std::vector<ast::Expr>>(parts, 1);
            list.push_back(std::move(*Take<ast::ExprPtr>(parts, 0)));
            return InSourceOrder(std::move(list));
        }
        case ExprListTail: {
            if (parts.empty()) {
                return std::vector<ast::Expr>{};
            }
            auto tail = Take<std::vector<ast::Expr>>(parts, 2);
            tail.push_back(std::move(*Take<ast::ExprPtr>(parts, 1)));
            return tail;
        }
        case Name:
            return ReadIdentifier(ReadToken(parts, 0));
        case Count:
            break;
    }

    // для себя проверка
    throw std::logic_error("неизвестный нетерминал");
}

} // namespace parser::detail
