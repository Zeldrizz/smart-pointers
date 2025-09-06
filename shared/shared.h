#pragma once

#include "sw_fwd.h"  // Forward declaration

#include <cstddef>  // std::nullptr_t
#include <stdexcept>
#include <utility>

class Block {
public:
    Block() noexcept : shared_ptr_cnt_(1) {
    }

    Block(const Block&) = delete;
    Block& operator=(const Block&) = delete;

    size_t GetSharedCnt() const noexcept {
        return shared_ptr_cnt_;
    }

    Block& operator++() noexcept {
        shared_ptr_cnt_++;
        return *this;
    }

    Block& operator--() noexcept {
        shared_ptr_cnt_--;

        if (shared_ptr_cnt_ == 0) {
            Deleter();
            delete this;
        }

        return *this;
    }

    virtual ~Block() = default;

protected:
    virtual void Deleter() noexcept = 0;

private:
    size_t shared_ptr_cnt_;
};

template <typename T>
class ControlBlock : public Block {
public:
    explicit ControlBlock(T* ptr) noexcept : Block(), data_(ptr) {
    }

    ~ControlBlock() = default;

protected:
    void Deleter() noexcept override {
        delete data_;
    }

private:
    T* data_ = nullptr;
};

template <typename T>
class MakeSharedControlBlock : public Block {
public:
    template <typename... Args>
    MakeSharedControlBlock(Args&&... args) : Block() {
        try {
            ptr_ = new (&data_) T(std::forward<Args>(args)...);
        } catch (const std::bad_alloc& e) {
            throw std::runtime_error(
                "Memory allocation failed (MakeSharedControlBlock constructor)!");
        }
    }

    T* GetPointer() noexcept {
        return ptr_;
    }

    ~MakeSharedControlBlock() {
        Deleter();
    }

private:
    void Deleter() noexcept override {
        reinterpret_cast<T*>(&data_)->~T();
    }

    typename std::aligned_storage<sizeof(T), alignof(T)>::type data_;
    T* ptr_;
};

// https://en.cppreference.com/w/cpp/memory/shared_ptr
template <typename T>
class SharedPtr {
public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    SharedPtr() noexcept : ptr_(nullptr), block_(nullptr) {
    }

    SharedPtr(std::nullptr_t) noexcept : SharedPtr<T>() {
    }

    template <typename S>
    explicit SharedPtr(S* ptr) {
        try {
            ptr_ = ptr;
            block_ = new ControlBlock<S>(ptr);
        } catch (const std::bad_alloc& e) {
            ptr_ = nullptr;
            block_ = nullptr;
            throw std::runtime_error("Memory allocation failed (SharedPtr constructor)!");
        }
    }

    template <typename S>
    explicit SharedPtr(MakeSharedControlBlock<S>* block) noexcept
        : ptr_(block->GetPointer()), block_(block) {
    }

    SharedPtr(const SharedPtr& other) noexcept {
        ptr_ = other.ptr_;
        block_ = other.block_;

        if (block_) {
            ++(*block_);
        }
    }

    template <typename S>
    SharedPtr(const SharedPtr<S>& other) noexcept {
        ptr_ = other.ptr_;
        block_ = other.block_;

        if (block_) {
            ++(*block_);
        }
    }

    SharedPtr(SharedPtr&& other) noexcept
        : ptr_(std::exchange(other.ptr_, nullptr)), block_(std::exchange(other.block_, nullptr)) {
    }

    template <typename S>
    SharedPtr(SharedPtr<S>&& other) noexcept
        : ptr_(std::exchange(other.ptr_, nullptr)), block_(std::exchange(other.block_, nullptr)) {
    }

    // Aliasing constructor
    // #8 from https://en.cppreference.com/w/cpp/memory/shared_ptr/shared_ptr
    template <typename Y>
    SharedPtr(const SharedPtr<Y>& other, T* ptr) noexcept {
        ptr_ = ptr;
        block_ = other.block_;

        if (block_) {
            ++(*block_);
        }
    }

    // Promote `WeakPtr`
    // #11 from https://en.cppreference.com/w/cpp/memory/shared_ptr/shared_ptr
    explicit SharedPtr(const WeakPtr<T>& other) {
        if (!other.Expired()) {
            ptr_ = other.ptr_;
            block_ = other.block_;

            if (block_) {
                ++(*block_);
            }
        } else {
            throw BadWeakPtr();
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    SharedPtr& operator=(const SharedPtr& other) noexcept {
        if (*this != other) {
            Reset();

            ptr_ = other.ptr_;
            block_ = other.block_;

            if (block_) {
                ++(*block_);
            }
        }
        return *this;
    }

    template <typename S>
    SharedPtr& operator=(const SharedPtr<S>& other) noexcept {
        if (*this != other) {
            Reset();

            ptr_ = other.ptr_;
            block_ = other.block_;

            if (block_) {
                ++(*block_);
            }
        }

        return *this;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        if (*this != other) {
            Reset();

            std::swap(block_, other.block_);
            std::swap(ptr_, other.ptr_);
        }
        return *this;
    }

    template <typename S>
    SharedPtr& operator=(SharedPtr<S>&& other) noexcept {
        if (*this != other) {
            Reset();

            ptr_ = other.ptr_;
            block_ = other.block_;

            other.ptr_ = nullptr;
            other.block_ = nullptr;
        }

        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~SharedPtr() noexcept {
        if (block_) {
            --(*block_);
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void Reset() noexcept {
        if (block_) {
            --(*block_);
        }

        ptr_ = nullptr;
        block_ = nullptr;
    }

    template <typename S>
    void Reset(S* ptr) noexcept {
        if (block_) {
            --(*block_);
        }

        ptr_ = ptr;
        block_ = new ControlBlock<S>(ptr);
    }

    void Swap(SharedPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(block_, other.block_);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() const noexcept {
        return ptr_;
    }

    T& operator*() const noexcept {
        return *ptr_;
    }

    T* operator->() const noexcept {
        return ptr_;
    }

    size_t UseCount() const noexcept {
        return block_ ? block_->GetSharedCnt() : 0;
    }

    explicit operator bool() const noexcept {
        return ptr_ ? true : false;
    }

private:
    template <typename S>
    friend class SharedPtr;

    T* ptr_;
    Block* block_;
};

template <typename T, typename U>
inline bool operator==(const SharedPtr<T>& left, const SharedPtr<U>& right) {
    return left.Get() == right.Get();
}

// Allocate memory only once
template <typename T, typename... Args>
SharedPtr<T> MakeShared(Args&&... args) {
    return SharedPtr<T>(new MakeSharedControlBlock<T>(std::forward<Args>(args)...));
}

// Look for usage examples in tests
template <typename T>
class EnableSharedFromThis {
public:
    SharedPtr<T> SharedFromThis();
    SharedPtr<const T> SharedFromThis() const;

    WeakPtr<T> WeakFromThis() noexcept;
    WeakPtr<const T> WeakFromThis() const noexcept;
};