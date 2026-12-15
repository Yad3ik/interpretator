#include "ast/print.hpp"

#include "ast/ast.hpp"

#include <format>
#include <ostream>
#include <string>
#include <string_view>

namespace ast {
namespace {

std::string FormatNames(const std::vector<Identifier>& names) {
    std::string result = "[";
    for (const auto& name : names) {
        if (result.size() > 1) {
            result += ',';
        }
        result += name.text;
    }
    result += ']';
    return result;
}

std::string QuoteString(std::string_view value) {
    std::string result = "\"";
    for (unsigned char symbol : value) {
        switch (symbol) {
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            case '\\': result += "\\\\"; break;
            case '"': result += "\\\""; break;
            default:
                if (symbol < 0x20 || symbol == 0x7f) {
                    result += std::format("\\x{:02X}", static_cast<unsigned int>(symbol));
                } else {
                    result += static_cast<char>(symbol);
                }
                break;
        }
    }
    result += '"';
    return result;
}

class AstPrinter {
public:
    explicit AstPrinter(std::ostream& out) : out_(out) {}

    void Write(const Program& node) {
        WriteNode("Program", node.range, node.items);
    }

private:
    template <typename... Children>
    void WriteNode(std::string_view label, Range range, const Children&... children) {
        for (std::size_t level = 0; level < depth_; ++level) {
            out_.write("  ", 2);
        }
        const auto line = std::format("{} @{}:{}-{}:{}\n", label,
                                      range.start.line, range.start.column,
                                      range.end.line, range.end.column);
        out_.write(line.data(), static_cast<std::streamsize>(line.size()));
        if constexpr (sizeof...(Children) > 0) {
            ++depth_;
            (Write(children), ...);
            --depth_;
        }
    }

    template <typename T>
    void Write(const std::vector<T>& nodes) {
        for (const auto& node : nodes) {
            Write(node);
        }
    }

    template <typename T>
    void Write(const std::unique_ptr<T>& node) {
        if (node) {
            Write(*node);
        }
    }

    template <typename T>
    void Write(const std::optional<T>& node) {
        if (node) {
            Write(*node);
        }
    }

    template <typename... Nodes>
    void Write(const std::variant<Nodes...>& node) {
        std::visit([this](const auto& concrete) { this->Write(concrete); }, node);
    }

    void Write(const Stmt& node) { Write(node.node); }
    void Write(const Expr& node) { Write(node.node); }

    void Write(const FuncDef& node) {
        WriteNode(std::format("FuncDef name={}", node.name.text), node.range,
                  node.parameters, node.return_type, node.body);
    }

    void Write(const Param& node) {
        WriteNode(std::format("Param name={}", node.name.text), node.range, node.type);
    }

    void Write(const TypeDef& node) {
        WriteNode(std::format("TypeDef name={}", node.name.text), node.range, node.fields);
    }

    void Write(const Field& node) {
        WriteNode(std::format("Field names={}", FormatNames(node.names)), node.range, node.type);
    }

    void Write(const TypeSpec& node) {
        auto label = std::format("TypeSpec base={}", node.base);
        if (!node.modifier.empty()) {
            label += std::format(" modifier={}", node.modifier);
        }
        if (node.rank != 0) {
            label += std::format(" rank={}", node.rank);
        }
        WriteNode(label, node.range, node.sizes);
    }

    void Write(const Block& node) {
        WriteNode("Block", node.range, node.statements);
    }

    void Write(const Let& node) {
        WriteNode(std::format("Let names={}", FormatNames(node.names)), node.range,
                  node.type, node.initializer);
    }

    void Write(const Assign& node) {
        WriteNode("Assign", node.range, node.target, node.value);
    }

    void Write(const ExprStmt& node) {
        WriteNode("ExprStmt", node.range, node.expression);
    }

    void Write(const Print& node) {
        WriteNode("Print", node.range, node.expression);
    }

    void Write(const If& node) {
        WriteNode("If", node.range, node.condition, node.then_branch, node.else_branch);
    }

    void Write(const While& node) {
        WriteNode("While", node.range, node.condition, node.body);
    }

    void Write(const For& node) {
        WriteNode("For", node.range, node.init, node.condition, node.step, node.body);
    }

    void Write(const Break& node) {
        WriteNode("Break", node.range);
    }

    void Write(const Continue& node) {
        WriteNode("Continue", node.range);
    }

    void Write(const Return& node) {
        WriteNode("Return", node.range, node.value);
    }

    void Write(const IntLit& node) {
        WriteNode(std::format("IntLit {}", node.value), node.range);
    }

    void Write(const RealLit& node) {
        WriteNode(std::format("RealLit {}", node.value), node.range);
    }

    void Write(const StrLit& node) {
        WriteNode(std::format("StrLit {}", QuoteString(node.value)), node.range);
    }

    void Write(const BoolLit& node) {
        WriteNode(std::format("BoolLit {}", node.value), node.range);
    }

    void Write(const NullLit& node) {
        WriteNode("NullLit null", node.range);
    }

    void Write(const ArrayLit& node) {
        WriteNode("ArrayLit", node.range, node.elements);
    }

    void Write(const Name& node) {
        WriteNode(std::format("Name {}", node.text), node.range);
    }

    void Write(const Call& node) {
        WriteNode(std::format("Call name={}", node.name.text), node.range, node.arguments);
    }

    void Write(const Cast& node) {
        WriteNode(std::format("Cast target={}", KindLexeme(node.target_type)), node.range,
                  node.operand);
    }

    void Write(const Index& node) {
        WriteNode("Index", node.range, node.array, node.index);
    }

    void Write(const Member& node) {
        WriteNode(std::format("Member field={}", node.field.text), node.range, node.object);
    }

    void Write(const PtrMember& node) {
        WriteNode(std::format("PtrMember field={}", node.field.text), node.range, node.pointer);
    }

    void Write(const Unary& node) {
        WriteNode(std::format("Unary op={}", KindLexeme(node.op)), node.range, node.operand);
    }

    void Write(const Binary& node) {
        WriteNode(std::format("Binary op={}", KindLexeme(node.op)), node.range,
                  node.left, node.right);
    }

    void Write(const Logical& node) {
        WriteNode(std::format("Logical op={}", KindLexeme(node.op)), node.range,
                  node.left, node.right);
    }

    void Write(const Ternary& node) {
        WriteNode("Ternary", node.range, node.condition, node.then_value, node.else_value);
    }

    void Write(const AssignExpr& node) {
        WriteNode("AssignExpr", node.range, node.target, node.value);
    }

    std::ostream& out_;
    std::size_t depth_ = 0;
};

} // namespace

void PrintAst(const Program& program, std::ostream& out) {
    AstPrinter(out).Write(program);
}

} // namespace ast
