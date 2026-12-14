#include "common/diagnostic.hpp"
#include "common/source.hpp"
#include "scanner/scanner.hpp"
#include "tokens/token.hpp"

#include <exception>
#include <functional>
#include <iostream>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct ExpectedToken {
    TokenKind kind;
    std::string_view lexeme;
};

[[noreturn]] void Fail(const char* expression, int line) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + expression);
}

#define CHECK(expression) \
    do { \
        if (!(expression)) Fail(#expression, __LINE__); \
    } while (false)

Position Pos(size_t line, size_t column) {
    return {line, column};
}

void CheckTokens(const Source& source, std::initializer_list<ExpectedToken> expected) {
    const auto actual = Tokenize(source);
    CHECK(actual.size() == expected.size());

    size_t i = 0;
    for (const auto& wanted : expected) {
        CHECK(actual[i].kind == wanted.kind);
        CHECK(actual[i].lexeme == wanted.lexeme);
        ++i;
    }
    CHECK(actual.back().kind == TokenKind::End);
}

void ExpectLexError(const std::string& text, Position position) {
    const Source source{"<scanner-test>", text};
    try {
        (void)Tokenize(source);
    } catch (const MFYError& error) {
        CHECK(error.item.stage == Stage::Lex);
        CHECK(error.item.pos == position);
        return;
    }
    Fail("expected MFYError", __LINE__);
}

void TestEmptyInputAndEofPosition() {
    const Source source{"empty.mfy", ""};
    const auto tokens = Tokenize(source);
    CHECK(tokens.size() == 1);
    CHECK(tokens[0].kind == TokenKind::End);
    CHECK(tokens[0].lexeme.empty());
    CHECK(tokens[0].range.start == Pos(1, 1));
    CHECK(tokens[0].range.end == Pos(1, 1));
}

void TestBasicTokensAndRanges() {
    const Source source{"basic.mfy", "let x: int = 42;"};
    const auto tokens = Tokenize(source);

    CHECK(tokens.size() == 8);
    CHECK(tokens[0].kind == TokenKind::Let);
    CHECK(tokens[0].lexeme == "let");
    CHECK(tokens[0].range.start == Pos(1, 1));
    CHECK(tokens[0].range.end == Pos(1, 3));
    CHECK(tokens[1].kind == TokenKind::Ident);
    CHECK(tokens[1].range.start == Pos(1, 5));
    CHECK(tokens[1].range.end == Pos(1, 5));
    CHECK(tokens[5].kind == TokenKind::IntLit);
    CHECK(tokens[5].lexeme == "42");
    CHECK(tokens[5].range.start == Pos(1, 14));
    CHECK(tokens[5].range.end == Pos(1, 15));
    CHECK(tokens.back().kind == TokenKind::End);
    CHECK(tokens.back().range.start == Pos(1, 17));
    CHECK(tokens.back().range.end == Pos(1, 17));
}

void TestKeywordsAndWholeIdentifiers() {
    const Source source{"words.mfy", "let whilex true counter_2 pc pcp pca"};
    CheckTokens(source, {
        {TokenKind::Let, "let"},
        {TokenKind::Ident, "whilex"},
        {TokenKind::True, "true"},
        {TokenKind::Ident, "counter_2"},
        {TokenKind::Modword, "pc"},
        {TokenKind::Modword, "pcp"},
        {TokenKind::Ident, "pca"},
        {TokenKind::End, ""},
    });
}

void TestLongestOperatorsAndArrowSpacing() {
    const Source source{"operators.mfy", "++ + <= < a->b a -> b"};
    CheckTokens(source, {
        {TokenKind::Inc, "++"},
        {TokenKind::Plus, "+"},
        {TokenKind::Le, "<="},
        {TokenKind::Lt, "<"},
        {TokenKind::Ident, "a"},
        {TokenKind::PtrArrow, "->"},
        {TokenKind::Ident, "b"},
        {TokenKind::Ident, "a"},
        {TokenKind::CondArrow, "->"},
        {TokenKind::Ident, "b"},
        {TokenKind::End, ""},
    });
}

void TestIntegerBoundariesAndLeadingZeros() {
    const Source source{
        "integers.mfy",
        "0 00042 9223372036854775807 0009223372036854775807"
    };
    CheckTokens(source, {
        {TokenKind::IntLit, "0"},
        {TokenKind::IntLit, "00042"},
        {TokenKind::IntLit, "9223372036854775807"},
        {TokenKind::IntLit, "0009223372036854775807"},
        {TokenKind::End, ""},
    });
}

void TestIntegerOverflowReportsStartPosition() {
    ExpectLexError("x 9223372036854775808", Pos(1, 3));
}

void TestRealNumbersAndIncompleteExponentFallback() {
    const Source source{"reals.mfy", "3.14 2e-3 1.0E+4 1e 1. .5"};
    CheckTokens(source, {
        {TokenKind::RealLit, "3.14"},
        {TokenKind::RealLit, "2e-3"},
        {TokenKind::RealLit, "1.0E+4"},
        {TokenKind::IntLit, "1"},
        {TokenKind::Ident, "e"},
        {TokenKind::IntLit, "1"},
        {TokenKind::Dot, "."},
        {TokenKind::Dot, "."},
        {TokenKind::IntLit, "5"},
        {TokenKind::End, ""},
    });
}

void TestStringEscapes() {
    const Source source{"strings.mfy", R"(print "a\nb\t\\\"";)"};
    CheckTokens(source, {
        {TokenKind::Print, "print"},
        {TokenKind::StrLit, R"("a\nb\t\\\"")"},
        {TokenKind::Semi, ";"},
        {TokenKind::End, ""},
    });
}

void TestCommentsWhitespaceAndCrLfPositions() {
    const Source source{
        "comments.mfy",
        "// line comment\r\nlet x: int = 1; /* block */\r\n"
    };
    const auto tokens = Tokenize(source);
    CHECK(tokens.front().kind == TokenKind::Let);
    CHECK(tokens.front().range.start == Pos(2, 1));
    CHECK(tokens.front().space_before);
    CHECK(tokens.back().kind == TokenKind::End);
    CHECK(tokens.back().range.start == Pos(3, 1));
    CHECK(tokens.back().range.end == Pos(3, 1));
}

void TestWhitespaceOnlyAndLineCommentAtEof() {
    const Source whitespace{"whitespace.mfy", " \t\r\n"};
    const auto whitespace_tokens = Tokenize(whitespace);
    CHECK(whitespace_tokens.size() == 1);
    CHECK(whitespace_tokens[0].range.start == Pos(2, 1));

    const Source comment{"comment.mfy", "// comment without final newline"};
    const auto comment_tokens = Tokenize(comment);
    CHECK(comment_tokens.size() == 1);
    CHECK(comment_tokens[0].kind == TokenKind::End);
    CHECK(comment_tokens[0].range.start == Pos(1, 33));
}

void TestLexicalErrors() {
    ExpectLexError("#", Pos(1, 1));
    ExpectLexError(R"("a\q")", Pos(1, 3));
    ExpectLexError(std::string("\"abc\\"), Pos(1, 1));
    ExpectLexError("/* unclosed", Pos(1, 1));
    ExpectLexError("\"line\nbreak\"", Pos(1, 1));
}

void TestUtf8InsideStringAndOutsideString() {
    const Source valid{"utf8.mfy", "print \"é\";"};
    const auto tokens = Tokenize(valid);
    CHECK(tokens[1].kind == TokenKind::StrLit);
    CHECK(tokens[1].range.start == Pos(1, 7));
    CHECK(tokens[1].range.end == Pos(1, 9));

    const Source invalid{"utf8-invalid.mfy", std::string("\xC3\xA9", 2)};
    ExpectLexError(invalid.text, Pos(1, 1));
}

void RunTest(std::string_view name, const std::function<void()>& test, int& failures) {
    try {
        test();
        std::cout << "PASS " << name << '\n';
    } catch (const std::exception& error) {
        ++failures;
        std::cerr << "FAIL " << name << ": " << error.what() << '\n';
    }
}

} // namespace

int main() {
    int failures = 0;
    RunTest("empty input and EOF", TestEmptyInputAndEofPosition, failures);
    RunTest("basic tokens and ranges", TestBasicTokensAndRanges, failures);
    RunTest("keywords and identifiers", TestKeywordsAndWholeIdentifiers, failures);
    RunTest("longest operators and arrows", TestLongestOperatorsAndArrowSpacing, failures);
    RunTest("integer boundaries", TestIntegerBoundariesAndLeadingZeros, failures);
    RunTest("integer overflow position", TestIntegerOverflowReportsStartPosition, failures);
    RunTest("real numbers", TestRealNumbersAndIncompleteExponentFallback, failures);
    RunTest("string escapes", TestStringEscapes, failures);
    RunTest("comments and CRLF", TestCommentsWhitespaceAndCrLfPositions, failures);
    RunTest("trivia at EOF", TestWhitespaceOnlyAndLineCommentAtEof, failures);
    RunTest("lexical errors", TestLexicalErrors, failures);
    RunTest("UTF-8 handling", TestUtf8InsideStringAndOutsideString, failures);

    std::cout << (failures == 0 ? "All scanner API tests passed\n" : "Scanner API tests failed\n");
    return failures == 0 ? 0 : 1;
}
