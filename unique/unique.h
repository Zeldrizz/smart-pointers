#pragma once

#include "unique/compressed_pair.h"
#include "unique/deleters.h"

#include <cstddef>  // std::nullptr_t
#include <utility>

template <typename T>
struct Slug {
    Slug() = default;

    void operator()(T* object) {
        static_assert(sizeof(T) > 0);
        static_assert(!std::is_void<T>::value);
        delete object;
    }

    template <typename S>
    Slug(const Slug<S>&&) noexcept {
    }

    ~Slug() = default;
};

template <typename T>
struct Slug<T[]> {
    Slug() = default;

    void operator()(T* object) {
        static_assert(sizeof(T) > 0);
        static_assert(!std::is_void<T>::value);
        delete[] object;
    }

    template <typename S>
    Slug(const Slug<S>&&) noexcept {
    }

    ~Slug() = default;
};

// Primary template
template <typename T, typename Deleter = Slug<T>>
class UniquePtr {
public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    explicit UniquePtr(T* ptr = nullptr) noexcept
        : data_(CompressedPair<T*, Deleter>(ptr, Deleter())) {
    }
    UniquePtr(T* ptr, Deleter deleter) noexcept
        : data_(CompressedPair<T*, Deleter>(ptr, std::forward<Deleter>(deleter))) {
    }

    UniquePtr(UniquePtr& other) = delete;

    template <typename A, typename B>
    UniquePtr(UniquePtr<A, B>&& other) noexcept {
        data_.GetFirst() = other.Release();
        data_.GetSecond() = std::forward<B>(other.GetDeleter());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(UniquePtr& other) = delete;

    template <typename A, typename B>
    UniquePtr& operator=(UniquePtr<A, B>&& other) noexcept {
        if (data_.GetFirst() != other.Get()) {
            GetDeleter()(data_.GetFirst());
            data_.GetFirst() = other.Release();
            data_.GetSecond() = std::forward<B>(other.GetDeleter());
        }
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) noexcept {
        GetDeleter()(data_.GetFirst());
        data_.GetFirst() = nullptr;
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    T* Release() {
        T* temp = data_.GetFirst();
        data_.GetFirst() = nullptr;
        return temp;
    }

    void Reset(T* ptr = nullptr) {
        T* old_ptr = data_.GetFirst();
        data_.GetFirst() = ptr;

        if (old_ptr) {
            GetDeleter()(old_ptr);
        }
    }

    void Swap(UniquePtr& other) {
        std::swap(data_.GetFirst(), other.data_.GetFirst());
        std::swap(data_.GetSecond(), other.data_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() const {
        return data_.GetFirst();
    }

    Deleter& GetDeleter() {
        return data_.GetSecond();
    }

    const Deleter& GetDeleter() const {
        return data_.GetSecond();
    }

    explicit operator bool() const {
        return data_.GetFirst() ? true : false;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Single-object dereference operators

    typename std::add_lvalue_reference<T>::type operator*() const {
        return *data_.GetFirst();
    }

    T* operator->() const {
        return data_.GetFirst();
    }

private:
    CompressedPair<T*, Deleter> data_;
};

// Specialization for arrays
template <typename T, typename Deleter>
class UniquePtr<T[], Deleter> {
public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    explicit UniquePtr(T* ptr = nullptr) noexcept
        : data_(CompressedPair<T*, Deleter>(ptr, Deleter())) {
    }
    UniquePtr(T* ptr, Deleter deleter) noexcept
        : data_(CompressedPair<T*, Deleter>(ptr, std::forward<Deleter>(deleter))) {
    }

    UniquePtr(UniquePtr& other) = delete;

    template <typename A, typename B>
    UniquePtr(UniquePtr<A, B>&& other) noexcept {
        data_.GetFirst() = other.Release();
        data_.GetSecond() = std::forward<B>(other.GetDeleter());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(UniquePtr& other) = delete;

    template <typename A, typename B>
    UniquePtr& operator=(UniquePtr<A, B>&& other) noexcept {
        if (data_.GetFirst() != other.Get()) {
            GetDeleter()(data_.GetFirst());
            data_.GetFirst() = other.Release();
            data_.GetSecond() = std::forward<B>(other.GetDeleter());
        }
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) noexcept {
        GetDeleter()(data_.GetFirst());
        data_.GetFirst() = nullptr;
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    T* Release() {
        T* temp = data_.GetFirst();
        data_.GetFirst() = nullptr;
        return temp;
    }

    void Reset(T* ptr = nullptr) {
        T* old_ptr = data_.GetFirst();
        data_.GetFirst() = ptr;

        if (old_ptr) {
            GetDeleter()(old_ptr);
        }
    }

    void Swap(UniquePtr& other) {
        std::swap(data_.GetFirst(), other.data_.GetFirst());
        std::swap(data_.GetSecond(), other.data_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() const {
        return data_.GetFirst();
    }

    Deleter& GetDeleter() {
        return data_.GetSecond();
    }

    const Deleter& GetDeleter() const {
        return data_.GetSecond();
    }

    explicit operator bool() const {
        return data_.GetFirst() ? true : false;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Single-object dereference operators

    typename std::add_lvalue_reference<T>::type operator*() const {
        return *data_.GetFirst();
    }

    T* operator->() const {
        return data_.GetFirst();
    }

    T& operator[](size_t position) const {
        return data_.GetFirst()[position];
    }

private:
    CompressedPair<T*, Deleter> data_;
};