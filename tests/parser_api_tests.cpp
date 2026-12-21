#include "common/diagnostic.hpp"
#include "common/source.hpp"
#include "parser/parser.hpp"
#include "scanner/scanner.hpp"

#include <exception>
#include <iostream>
#include <variant>

int check_print_expression(const std::string& text, TokenKind outer_op,
                           TokenKind inner_op, bool inner_on_left) {
    const Source source{"<parser-test>", text};
    const auto tokens = Tokenize(source);
    const auto program = parser::Parse(tokens);

    if (program.items.size() != 1) {
        std::cerr << "Ожидалась одна команда print\n";
        return 1;
    }

    const auto* statement = std::get_if<ast::Stmt>(&program.items.front());
    const auto* print = statement ? std::get_if<ast::Print>(&statement->node) : nullptr;
    if (!print || !print->expression) {
        std::cerr << "Ожидалась команда print с выражением\n";
        return 1;
    }

    const auto* outer = std::get_if<ast::Binary>(&print->expression->node);
    if (!outer || outer->op != outer_op) {
        std::cerr << text << " ожидалась внешняя операция " << KindLexeme(outer_op) << '\n';
        return 1;
    }

    const auto& operand = inner_on_left ? outer->left : outer->right;
    const auto* inner = operand ? std::get_if<ast::Binary>(&operand->node) : nullptr;
    if (!inner || inner->op != inner_op) {
        std::cerr << text << " ожидалась вложенная операция " << KindLexeme(inner_op)
                  << (inner_on_left ? " слева\n" : " справа\n");
        return 1;
    }

    return 0;
}

int check_let_declaration() {
    const Source source{"<parser-test>", "let x: int = 1;"};
    const auto tokens = Tokenize(source);
    const auto program = parser::Parse(tokens);

    if (program.items.size() != 1) {
        std::cerr << "Ожидалось одно объявление let\n";
        return 1;
    }

    const auto* statement = std::get_if<ast::Stmt>(&program.items.front());
    const auto* let = statement ? std::get_if<ast::Let>(&statement->node) : nullptr;
    if (!let || let->names.size() != 1 || let->names.front().text != "x" ||
        let->type.base != "int" || let->type.rank != 0 || !let->initializer) {
        std::cerr << "Ожидалось объявление переменной x типа int с начальным значением\n";
        return 1;
    }

    const auto* value = std::get_if<ast::IntLit>(&let->initializer->node);
    if (!value || value->value != 1) {
        std::cerr << "Ожидалось целое начальное значение 1\n";
        return 1;
    }

    return 0;
}

int check_missing_semicolon() {
    const Source source{"<parser-test>", "print 1"};
    const auto tokens = Tokenize(source);

    try {
        parser::Parse(tokens);
    } catch (const MFYError& error) {
        if (error.item.stage == Stage::Syntax &&
            error.item.pos == Position{1, 8} &&
            error.item.description.find("';'") != std::string::npos) {
            return 0;
        }

        std::cerr << "Ожидалась синтаксическая ошибка на 1:8 с указанием ';', получено: "
                  << error.what() << '\n';
        return 1;
    }

    std::cerr << "Парсер принял print без точки с запятой\n";
    return 1;
}

int main() {
    try {
        int failures = check_print_expression("print 1 + 2 * 3;", TokenKind::Plus,
                                              TokenKind::Star, false);
        failures += check_print_expression("print (1 + 2) * 3;", TokenKind::Star,
                                           TokenKind::Plus, true);
        failures += check_let_declaration();
        failures += check_missing_semicolon();
        return failures == 0 ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка при проверке парсера: " << error.what() << '\n';
        return 1;
    }
}
