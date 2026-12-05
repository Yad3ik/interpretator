
#include "BigInteger.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>

BigInteger::BigInteger(int64_t num) : BigInteger(Abs(num)) {
    if (num > 0) {
        sign_ = 1;
    } else if (num < 0) {
        sign_ = -1;
    } else {
        sign_ = 0;
    }
}

BigInteger::BigInteger(int num) : BigInteger(static_cast<std::int64_t>(num)) {
}

BigInteger::BigInteger(uint64_t num) {
    if (num == 0) {
        sign_ = 0;
        return;
    }
    sign_ = 1;
    while (num > 0) {
        number_.push_back(static_cast<int>(num % kBase));
        num /= kBase;
    }
}

BigInteger::BigInteger(const std::string& num) {
    if (num.empty()) {
        sign_ = 0;
        return;
    }
    int i = 0;
    if (num[0] == '-') {
        sign_ = -1;
        i = 1;
    } else {
        sign_ = 1;
    }

    if (i == static_cast<int>(num.size())) {
        sign_ = 0;
        return;
    }

    int cur = 0;
    int mult = 1;
    int count = 0;

    for (int j = static_cast<int>(num.size()) - 1; j >= i; --j) {
        cur += (num[j] - '0') * mult;
        mult *= 10;
        count++;
        if (count == kNine) {
            number_.push_back(cur);
            cur = 0;
            mult = 1;
            count = 0;
        }
    }
    if (count > 0) {
        number_.push_back(cur);
    }
    Clear();
}

void BigInteger::Clear() {
    for (int i = static_cast<int>(number_.size()) - 1; i >= 0; --i) {
        if (number_[i] == 0) {
            number_.pop_back();
        } else {
            break;
        }
    }
    if (number_.empty()) {
        sign_ = 0;
    }
}

std::uint64_t BigInteger::Abs(std::int64_t num) {
    if (num >= 0) {
        return static_cast<std::uint64_t>(num);
    }
    return static_cast<std::uint64_t>(-(num + 1)) + 1;
}

bool BigInteger::Modulecompare(const BigInteger& first, const BigInteger& second) {
    if (first.number_.size() < second.number_.size()) {
        return true;
    }
    if (first.number_.size() > second.number_.size()) {
        return false;
    }
    for (int i = static_cast<int>(first.number_.size()) - 1; i >= 0; --i) {
        if (first.number_[i] < second.number_[i]) {
            return true;
        }
        if (first.number_[i] > second.number_[i]) {
            return false;
        }
    }
    return false;
}


std::strong_ordering BigInteger::operator<=>(const BigInteger& second) const {
    if ((*this) == second) {
        return std::strong_ordering::equal;
    }
    if (sign_ != second.sign_) {
        return sign_ <=> second.sign_;
    }
    if (sign_ == second.sign_) {
        if (sign_ == 1) {
            return Modulecompare(second, (*this)) <=> Modulecompare((*this), second);
        } else {
            return Modulecompare((*this), second) <=> Modulecompare(second, (*this));
        }
    }
    return std::strong_ordering::equal;
}

bool BigInteger::operator==(const BigInteger& second) const {
    if (sign_ != second.sign_ || number_.size() != second.number_.size()) {
        return false;
    }
    for (int i = static_cast<int>(number_.size()) - 1; i >= 0; --i) {
        if (number_[i] != second.number_[i]) {
            return false;
        }
    }
    return true;
}

BigInteger operator""_bi(const char* ptr, std::size_t st) {
    std::string s(ptr, st);
    BigInteger d(s);
    return d;
}

BigInteger operator""_bi(const char* ptr) {
    return BigInteger(ptr);
}