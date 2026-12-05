#pragma once

#include <compare>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

class BigInteger {
public:
    BigInteger() = default;
    BigInteger(int64_t num);
    BigInteger(int num);
    BigInteger(std::uint64_t num);
    BigInteger(const std::string& num);
    std::strong_ordering operator<=>(const BigInteger& second) const;
    bool operator==(const BigInteger& second) const;

private:
    static const int kBase = 1e9;
    int sign_ = 0;
    std::vector<int> number_;
    static const int kNine = 9;
    void Clear();
    static std::uint64_t Abs(std::int64_t num);
    static bool Modulecompare(const BigInteger& first, const BigInteger& second);
};

BigInteger operator""_bi(const char* ptr, std::size_t st);
BigInteger operator""_bi(const char* ptr);
