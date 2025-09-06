#pragma once

#include <utility>
#include "sw_fwd.h"  // Forward declaration
#include "shared.h"

// https://en.cppreference.com/w/cpp/memory/weak_ptr
template <typename T>
class WeakPtr {
public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructors

    WeakPtr() noexcept : ptr_(nullptr), block_(nullptr) {
    }

    WeakPtr(const WeakPtr& other) noexcept : ptr_(other.ptr_), block_(other.block_) {
        if (block_) {
            block_->IncreaseWeakAmount();
        }
    }

    template <typename S>
    WeakPtr(const WeakPtr<S>& other) noexcept : ptr_(other.ptr_), block_(other.block_) {
        if (block_) {
            block_->IncreaseWeakAmount();
        }
    }

    WeakPtr(WeakPtr&& other) noexcept
        : ptr_(std::exchange(other.ptr_, nullptr)), block_(std::exchange(other.block_, nullptr)) {
    }

    // Demote `SharedPtr`
    // #2 from https://en.cppreference.com/w/cpp/memory/weak_ptr/weak_ptr
    WeakPtr(const SharedPtr<T>& other) noexcept : ptr_(other.ptr_), block_(other.block_) {
        if (block_) {
            block_->IncreaseWeakAmount();
        }
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    WeakPtr& operator=(const WeakPtr& other) noexcept {
        if (this->ptr_ != other.ptr_) {
            if (block_) {
                block_->DecreaseWeakAmount();
            }

            ptr_ = other.ptr_;
            block_ = other.block_;

            if (block_) {
                block_->IncreaseWeakAmount();
            }
        }
        return *this;
    }

    template <typename S>
    WeakPtr& operator=(const WeakPtr<S>& other) noexcept {
        if (this->ptr_ != other.ptr_) {
            if (block_) {
                block_->DecreaseWeakAmount();
            }

            ptr_ = other.ptr_;
            block_ = other.block_;

            if (block_) {
                block_->IncreaseWeakAmount();
            }
        }
        return *this;
    }

    WeakPtr& operator=(WeakPtr&& other) noexcept {
        if (this->ptr_ != other.ptr_) {
            if (block_) {
                block_->DecreaseWeakAmount();
            }

            ptr_ = std::exchange(other.ptr_, nullptr);
            block_ = std::exchange(other.block_, nullptr);
        }
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~WeakPtr() noexcept {
        Reset();
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    void Reset() noexcept {
        if (block_) {
            block_->DecreaseWeakAmount();
        }
        block_ = nullptr;
        ptr_ = nullptr;
    }

    void Swap(WeakPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(block_, other.block_);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    size_t UseCount() const noexcept {
        return block_ ? block_->GetSharedCnt() : 0;
    }

    bool Expired() const noexcept {
        return block_ == nullptr || block_->GetSharedCnt() == 0;
    }

    SharedPtr<T> Lock() const noexcept {
        return Expired() ? SharedPtr<T>() : SharedPtr<T>(*this);
    }

private:
    template <typename S>
    friend class SharedPtr;

    template <typename S>
    friend class WeakPtr;

    T* ptr_;
    Block* block_;
};