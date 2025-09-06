#pragma once

#include "sw_fwd.h"  // Forward declaration

#include <cstddef>  // std::nullptr_t
#include <stdexcept>
#include <type_traits>
#include <utility>

class Block {
public:
    Block() noexcept : shared_ptr_cnt_(1), weak_ptr_cnt_(0) {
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

    size_t GetWeakCnt() const noexcept {
        return weak_ptr_cnt_;
    }

    void IncreaseWeakAmount() noexcept {
        weak_ptr_cnt_++;
    }

    virtual Block& operator--() noexcept = 0;

    virtual void DecreaseWeakAmount() noexcept = 0;

    virtual ~Block() noexcept = default;

protected:
    size_t shared_ptr_cnt_;
    size_t weak_ptr_cnt_;
};

template <typename T>
class ControlBlock : public Block {
public:
    explicit ControlBlock(T* ptr) noexcept : Block(), data_(ptr) {
    }

    ~ControlBlock() noexcept = default;

protected:
    Block& operator--() noexcept override {
        shared_ptr_cnt_--;

        if (shared_ptr_cnt_ == 0) {
            delete data_;

            if (weak_ptr_cnt_ == 0) {
                delete this;
            }
        }

        return *this;
    }

    void DecreaseWeakAmount() noexcept override {
        weak_ptr_cnt_--;

        if (shared_ptr_cnt_ == 0 && weak_ptr_cnt_ == 0) {
            delete this;
        };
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

    ~MakeSharedControlBlock() noexcept = default;

protected:
    Block& operator--() noexcept override {
        if (--shared_ptr_cnt_ == 0) {
            reinterpret_cast<T*>(&data_)->~T();

            if (weak_ptr_cnt_ == 0) {
                delete this;
            }
        }
        return *this;
    }

    void DecreaseWeakAmount() noexcept override {
        if (--weak_ptr_cnt_ == 0 && shared_ptr_cnt_ == 0) {
            delete this;
        }
    }

private:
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
            MakeEnabledForSharedFromThis(ptr_);
        } catch (const std::bad_alloc& e) {
            ptr_ = nullptr;
            block_ = nullptr;
            throw std::runtime_error("Memory allocation failed (SharedPtr constructor)!");
        }
    }

    template <typename S>
    explicit SharedPtr(MakeSharedControlBlock<S>* block) noexcept
        : ptr_(block->GetPointer()), block_(block) {
        MakeEnabledForSharedFromThis(ptr_);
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

            ptr_ = std::exchange(other.ptr_, nullptr);
            block_ = std::exchange(other.block_, nullptr);
        }

        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~SharedPtr() noexcept {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void Reset() noexcept {
        if (block_) {
            block_->IncreaseWeakAmount();
            --(*block_);
            block_->DecreaseWeakAmount();
        }
        ptr_ = nullptr;
        block_ = nullptr;
    }

    template <typename S>
    void Reset(S* ptr) noexcept {
        Reset();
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

    template <typename S>
    friend class WeakPtr;

    template <typename S>
    void MakeEnabledForSharedFromThis(S* ptr) {
        if constexpr (std::is_convertible_v<S*, ESFTBase*>) {
            ptr->weak_this_ = WeakPtr<T>(*this);
        }
    }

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
class EnableSharedFromThis : public ESFTBase {
public:
    SharedPtr<T> SharedFromThis() {
        return weak_this_.Lock();
    }

    SharedPtr<const T> SharedFromThis() const {
        return weak_this_.Lock();
    }

    WeakPtr<T> WeakFromThis() noexcept {
        return weak_this_;
    }

    WeakPtr<const T> WeakFromThis() const noexcept {
        return weak_this_;
    }

private:
    template <typename S>
    friend class SharedPtr;

    WeakPtr<T> weak_this_;
};