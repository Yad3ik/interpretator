#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <sys/wait.h>

namespace fs = std::filesystem;

std::string describe_symbol(char symbol) {
    switch (symbol) {
        case '\t': return "табуляция";
        case '\n': return "перевод строки";
        case '\r': return "возврат каретки";
        case ' ':  return "пробел";
    }

    if (std::isalpha(static_cast<unsigned char>(symbol))) {
        return std::string("буква '") + symbol + "'";
    }
    if (std::isdigit(static_cast<unsigned char>(symbol))) {
        return std::string("цифра '") + symbol + "'";
    }
    if (!std::isprint(static_cast<unsigned char>(symbol))) {
        return "байт " + std::to_string(static_cast<unsigned char>(symbol));
    }
    return std::string("символ '") + symbol + "'";
}

int check_scanner(const fs::path& input, bool expect_error) {
    const auto name = input.string();
    std::string command = "./build/mfy tokens " + name;
    command += expect_error ? " 2> build/actual.txt" : " > build/actual.txt";
    int status = std::system(command.c_str());
    if (status == -1 || !WIFEXITED(status)) {
        std::cerr << name << ": ошибка запуска сканера\n";
        return 1;
    }
    int expected_code = expect_error ? 1 : 0;
    if (WEXITSTATUS(status) != expected_code) {
        std::cerr << name << ": ожидался код " << expected_code
                  << ", получен " << WEXITSTATUS(status) << '\n';
        return 1;
    }

    auto expected_path = input;
    expected_path.replace_extension(".txt");
    std::ifstream actual("build/actual.txt", std::ios::binary);
    std::ifstream expected(expected_path, std::ios::binary);
    if (!actual || !expected) {
        std::cerr << name << ": не удалось открыть файлы для сравнения\n";
        return 1;
    }

    while (true) {
        char actual_symbol, expected_symbol;
        bool has_actual = static_cast<bool>(actual.get(actual_symbol));
        bool has_expected = static_cast<bool>(expected.get(expected_symbol));

        if (actual.bad() or expected.bad()) {
            std::cerr << name << ": ошибка чтения файла\n";
            return 1;
        }

        if (!has_actual and !has_expected) {
            std::cout << name << ": обработано корректно\n";
            return 0;
        }

        if (!has_actual or !has_expected or actual_symbol != expected_symbol) {
            std::cerr << name
                      << ": ожидалось: "
                      << (has_expected ? describe_symbol(expected_symbol) : "конец файла")
                      << ", получено: "
                      << (has_actual ? describe_symbol(actual_symbol) : "конец файла")
                      << '\n';
            return 1;
        }
    }
}

int run_directory(const fs::path& directory, bool expect_error) {
    std::vector<fs::path> inputs;
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (entry.is_regular_file() && entry.path().extension() == ".mfy") {
            inputs.push_back(entry.path());
        }
    }
    if (inputs.empty()) {
        std::cerr << directory << ": нет файлов .mfy\n";
        return 1;
    }

    std::sort(inputs.begin(), inputs.end());
    int failures = 0;
    for (const auto& input : inputs) {
        failures += check_scanner(input, expect_error);
    }
    std::cout << directory << ": пройдено " << inputs.size() - failures
              << " из " << inputs.size() << '\n';
    return failures;
}

int main() {
    try {
        int failures = run_directory("target_tokens", false);
        failures += run_directory("target_tokens/errors", true);
        return failures == 0 ? 0 : 1;
    } catch (const fs::filesystem_error& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
