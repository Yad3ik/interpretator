#include "common/source.hpp"
#include "scanner/scanner.hpp"
#include "tokens/token.hpp"
#include "common/diagnostic.hpp"
#include "parser/parser.hpp"
#include "ast/print.hpp"
#include <iostream>
#include <optional>
#include <string_view>

enum class ExitCode { 
    Ok = 0, 
    CompileError = 1, 
    RuntimeError = 2, 
    UsageError = 3 
};

void PrintUsage(std::ostream& out) {
  out << "использование: mfy tokens <файл> | mfy ast <файл>\n";
}

int RunTokens(const Source& source, std::ostream& out){
    std::vector<Token> tokens;
    try{
        tokens = Tokenize(source);
    } catch(const MFYError& err) {
        Diagnostics diag(source);
        diag.report(err.item.stage, err.item.pos, err.item.description);
        diag.print(std::cerr);
        return static_cast<int>(ExitCode::CompileError);
    }
    out << StringCodeParse(tokens);
    return static_cast<int>(ExitCode::Ok);
}

int RunAst(const Source& source, std::ostream& out){
    try{
        const auto tokens = Tokenize(source);
        const auto program = parser::Parse(tokens);
        ast::PrintAst(program, out);
    } catch(const MFYError& err) {
        Diagnostics diag(source);
        diag.report(err.item.stage, err.item.pos, err.item.description);
        diag.print(std::cerr);
        return static_cast<int>(ExitCode::CompileError);
    }
    return static_cast<int>(ExitCode::Ok);
}

int main(int argc, char** argv){
    const std::string_view command = argc > 1 ? argv[1] : "";
    if (argc < 2){
        PrintUsage(std::cerr);
        return static_cast<int>(ExitCode::UsageError);
    } else if(argc == 2 and (command == "tokens" or command == "ast")){
        std::cerr << "команде " << command << " нужен файл" << "\n";
        PrintUsage(std::cerr);
        return static_cast<int>(ExitCode::UsageError);
    } else if (argc > 3 and (command == "tokens" or command == "ast")){
        PrintUsage(std::cerr);
        return static_cast<int>(ExitCode::UsageError);
    } else if(command != "tokens" and command != "ast"){
        std::cerr << "неизвестная команда" << " '" << argv[1] <<"'" << "\n";
        PrintUsage(std::cerr);
        return static_cast<int>(ExitCode::UsageError);
    } else if (argc == 3){
        auto source = ReadSource(argv[2]);
        if (source == std::nullopt){
            std::cerr << "не удалось открыть файл '" << argv[2] << "'" << "\n";
            return static_cast<int>(ExitCode::UsageError);
        } else if (command == "tokens") {
            return RunTokens(*source, std::cout);
        } else {
            return RunAst(*source, std::cout);
        }
    }



}
