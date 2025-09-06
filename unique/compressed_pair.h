#pragma once

#include <type_traits>
#include <utility>

// Me think, why waste time write lot code, when few code do trick.
template <typename F, typename S,
          bool isF = std::is_empty_v<F> && !std::is_base_of_v<S, F> && !std::is_base_of_v<F, S> &&
                     !std::is_final_v<F>,
          bool isS = std::is_empty_v<S> && !std::is_base_of_v<S, F> && !std::is_base_of_v<F, S> &&
                     !std::is_final_v<S>>
class CompressedPair {};

template <typename F, typename S>
class CompressedPair<F, S, true, true> : private F, private S {
public:
    CompressedPair() = default;

    ~CompressedPair() = default;

    CompressedPair(const F& first, const S& second) : F(first), S(second) {
    }

    CompressedPair(F&& first, S&& second) : F(std::move(first)), S(std::move(second)) {
    }

    CompressedPair(const F& first, S&& second) : F(first), S(std::move(second)) {
    }

    CompressedPair(F&& first, const S& second) : F(std::move(first)), S(second) {
    }

    F& GetFirst() {
        return *this;
    }

    const F& GetFirst() const {
        return *this;
    }

    S& GetSecond() {
        return *this;
    }

    const S& GetSecond() const {
        return *this;
    }

    CompressedPair& operator=(const CompressedPair& other) {
        if (this != &other) {
            static_cast<F&>(*this) = static_cast<const F&>(other);
            static_cast<S&>(*this) = static_cast<const S&>(other);
        }
        return *this;
    }

    CompressedPair& operator=(CompressedPair&& other) noexcept {
        if (this != &other) {
            static_cast<F&>(*this) = std::move(static_cast<F&>(other));
            static_cast<S&>(*this) = std::move(static_cast<S&>(other));
        }
        return *this;
    }
};

template <typename F, typename S>
class CompressedPair<F, S, false, false> {
public:
    CompressedPair() : first_(), second_(){};

    ~CompressedPair() = default;

    CompressedPair(const F& first, const S& second) : first_(first), second_(second) {
    }

    CompressedPair(F&& first, S&& second) : first_(std::move(first)), second_(std::move(second)) {
    }

    CompressedPair(const F& first, S&& second) : first_(first), second_(std::move(second)) {
    }

    CompressedPair(F&& first, const S& second) : first_(std::move(first)), second_(second) {
    }

    F& GetFirst() {
        return first_;
    }

    const F& GetFirst() const {
        return first_;
    }

    S& GetSecond() {
        return second_;
    }

    const S& GetSecond() const {
        return second_;
    }

    CompressedPair& operator=(const CompressedPair& other) {
        if (this != &other) {
            first_ = other.first_;
            second_ = other.second_;
        }
        return *this;
    }

    CompressedPair& operator=(const CompressedPair&& other) noexcept {
        if (this != &other) {
            first_ = std::move(other.first_);
            second_ = std::move(other.second_);
        }
        return *this;
    }

private:
    F first_;
    S second_;
};

template <typename F, typename S>
class CompressedPair<F, S, false, true> : private S {
public:
    CompressedPair() = default;

    ~CompressedPair() = default;

    CompressedPair(const F& first, const S& second) : first_(first) {
    }

    CompressedPair(F&& first, S&& second) : first_(std::move(first)) {
    }

    CompressedPair(const F& first, S&& second) : first_(first) {
    }

    CompressedPair(F&& first, const S& second) : first_(std::move(first)) {
    }

    F& GetFirst() {
        return first_;
    }

    const F& GetFirst() const {
        return first_;
    }

    S& GetSecond() {
        return *this;
    }

    const S& GetSecond() const {
        return *this;
    }

    CompressedPair& operator=(const CompressedPair& other) {
        if (this != &other) {
            first_ = other.first_;
        }
        return *this;
    }

    CompressedPair& operator=(const CompressedPair&& other) noexcept {
        if (this != &other) {
            first_ = std::move(other.first_);
        }
        return *this;
    }

private:
    F first_;
};

template <typename F, typename S>
class CompressedPair<F, S, true, false> : private F {
public:
    CompressedPair() = default;

    ~CompressedPair() = default;

    CompressedPair(const F& first, const S& second) : second_(second) {
    }

    CompressedPair(F&& first, S&& second) : second_(std::move(second)) {
    }

    CompressedPair(const F& first, S&& second) : second_(std::move(second)) {
    }

    CompressedPair(F&& first, const S& second) : second_(second) {
    }

    F& GetFirst() {
        return *this;
    }

    const F& GetFirst() const {
        return *this;
    }

    S& GetSecond() {
        return second_;
    }

    const S& GetSecond() const {
        return second_;
    }

    CompressedPair& operator=(const CompressedPair& other) {
        if (this != &other) {
            second_ = other.second_;
        }
        return *this;
    }

    CompressedPair& operator=(const CompressedPair&& other) noexcept {
        if (this != &other) {
            second_ = std::move(other.second_);
        }
        return *this;
    }

private:
    S second_;
};