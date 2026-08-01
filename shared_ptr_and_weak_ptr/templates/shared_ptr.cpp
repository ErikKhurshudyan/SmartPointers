#pragma once

#include "headers/shared_ptr.hpp"

namespace shared_ptr_detail {

/// ControlBlockBase inline methods
inline
void ControlBlockBase::addOwner() noexcept
{
    owner_count_.fetch_add(
        1,
        std::memory_order_relaxed
    );
}

inline void ControlBlockBase::addWeak() noexcept
{
    weak_count_.fetch_add(
        1,
        std::memory_order_relaxed
    );
}

inline
bool ControlBlockBase::releaseOwner() noexcept
{
    return owner_count_.fetch_sub(
        1,
        std::memory_order_acq_rel
    ) == 1;
}

inline
bool ControlBlockBase::tryAddOwner() noexcept
{
    std::size_t count = owner_count_.load(
        std::memory_order_acquire
    );

    while (count != 0) {
        if (owner_count_.compare_exchange_weak(
                count,
                count + 1,
                std::memory_order_acq_rel,
                std::memory_order_acquire
            )) {
            return true;
        }
    }

    return false;
}

inline
bool ControlBlockBase::releaseWeak() noexcept
{
    return weak_count_.fetch_sub(
        1,
        std::memory_order_acq_rel
    ) == 1;
}

inline
std::size_t ControlBlockBase::useCount() const noexcept
{
    return owner_count_.load(
        std::memory_order_acquire
    );
}

/// PointerControlBlock 
template<class U, class Deleter>
PointerControlBlock<U, Deleter>::PointerControlBlock(
    U* pointer,
    Deleter deleter
)
    : pointer_(pointer),
      deleter_(std::move(deleter))
{
}


template<class U, class Deleter>
void
PointerControlBlock<U, Deleter>::destroyObject() noexcept
{
    deleter_(pointer_);
    pointer_ = nullptr;
}

} // namespace shared_ptr_detail




/// ========== SharedPtr

template<class T>
constexpr SharedPtr<T>::SharedPtr(std::nullptr_t) noexcept
{
}


template<class T>
template<class U>
requires std::convertible_to<U*, T*>
SharedPtr<T>::SharedPtr(U* pointer)
{
    using Deleter =
        shared_ptr_detail::DefaultDelete<U>;

    using ControlBlock =
        shared_ptr_detail::PointerControlBlock<U, Deleter>;

    try {
        control_block_ = new ControlBlock(
            pointer,
            Deleter{}
        );

        pointer_ = pointer;
    }
    catch (...) {
        Deleter{}(pointer);
        throw;
    }
}


template<class T>
template<class U, class Deleter>
requires std::convertible_to<U*, T*>
SharedPtr<T>::SharedPtr(
    U* pointer,
    Deleter deleter
)
{
    using ControlBlock =
        shared_ptr_detail::PointerControlBlock<U, Deleter>;

    try {
        control_block_ = new ControlBlock(
            pointer,
            deleter
        );

        pointer_ = pointer;
    }
    catch (...) {
        deleter(pointer);
        throw;
    }
}

// Copy constructors

template<class T>
SharedPtr<T>::SharedPtr(
    const SharedPtr& other
) noexcept
    : pointer_(other.pointer_),
      control_block_(other.control_block_)
{
    addOwner();
}


template<class T>
template<class U>
requires std::convertible_to<U*, T*>
SharedPtr<T>::SharedPtr(const SharedPtr<U>& other) noexcept
    : pointer_(other.pointer_),
      control_block_(other.control_block_)
{
    addOwner();
}


/// Move constructors

template<class T>
SharedPtr<T>::SharedPtr(
    SharedPtr&& other
) noexcept
    : pointer_(other.pointer_),
      control_block_(other.control_block_)
{
    other.pointer_ = nullptr;
    other.control_block_ = nullptr;
}


template<class T>
template<class U>
requires std::convertible_to<U*, T*>
SharedPtr<T>::SharedPtr(
    SharedPtr<U>&& other
) noexcept
    : pointer_(other.pointer_),
      control_block_(other.control_block_)
{
    other.pointer_ = nullptr;
    other.control_block_ = nullptr;
}


/// Aliasing constructors

template<class T>
template<class U>
SharedPtr<T>::SharedPtr(const SharedPtr<U>& owner, T* aliasPointer) noexcept
    : pointer_(aliasPointer),
      control_block_(owner.control_block_)
{
    addOwner();
}


template<class T>
template<class U>
SharedPtr<T>::SharedPtr(
    SharedPtr<U>&& owner,
    T* aliasPointer
) noexcept
    : pointer_(aliasPointer),
      control_block_(owner.control_block_)
{
    owner.pointer_ = nullptr;
    owner.control_block_ = nullptr;
}


/// Destructor

template<class T>
SharedPtr<T>::~SharedPtr()
{
    releaseOwner();
}


/// Copy assignment

template<class T>
SharedPtr<T>& SharedPtr<T>::operator=(
    const SharedPtr& other
) noexcept
{
    if (this != &other) {
        SharedPtr temporary(other);
        swap(temporary);
    }

    return *this;
}

template<class T>
template<class U>
requires std::convertible_to<U*, T*>
SharedPtr<T>& SharedPtr<T>::operator=(
    const SharedPtr<U>& other
) noexcept
{
    SharedPtr temporary(other);
    swap(temporary);

    return *this;
}



/// Move assignment

template<class T>
SharedPtr<T>& SharedPtr<T>::operator=(
    SharedPtr&& other
) noexcept
{
    if (this != &other) {
        SharedPtr temporary(std::move(other));
        swap(temporary);
    }

    return *this;
}


template<class T>
template<class U>
requires std::convertible_to<U*, T*>
SharedPtr<T>& SharedPtr<T>::operator=(
    SharedPtr<U>&& other
) noexcept
{
    SharedPtr temporary(std::move(other));
    swap(temporary);

    return *this;
}


/// nullptr assignment

template<class T>
SharedPtr<T>& SharedPtr<T>::operator=(
    std::nullptr_t
) noexcept
{
    reset();
    return *this;
}


/// reset

template<class T>
void
SharedPtr<T>::reset() noexcept
{
    SharedPtr temporary;
    swap(temporary);
}


template<class T>
template<class U>
requires std::convertible_to<U*, T*>
void
SharedPtr<T>::reset(U* pointer)
{
    SharedPtr temporary(pointer);
    swap(temporary);
}


template<class T>
template<class U, class Deleter>
requires std::convertible_to<U*, T*>
void
SharedPtr<T>::reset(
    U* pointer,
    Deleter deleter
)
{
    SharedPtr temporary(
        pointer,
        std::move(deleter)
    );

    swap(temporary);
}


/// swap

template<class T>
void
SharedPtr<T>::swap(
    SharedPtr& other
) noexcept
{
    std::swap(pointer_, other.pointer_);
    std::swap(control_block_, other.control_block_);
}


/// Access functions

template<class T>
T*
SharedPtr<T>::get() const noexcept
{
    return pointer_;
}


template<class T>
std::add_lvalue_reference_t<T>
SharedPtr<T>::operator*() const noexcept
requires (!std::is_void_v<T>)
{
    return *pointer_;
}


template<class T>
T*
SharedPtr<T>::operator->() const noexcept
{
    return pointer_;
}


template<class T>
SharedPtr<T>::operator bool() const noexcept
{
    return pointer_ != nullptr;
}


/// Ownership information

template<class T>
std::size_t
SharedPtr<T>::use_count() const noexcept
{
    if (control_block_ == nullptr) {
        return 0;
    }

    return control_block_->useCount();
}


template<class T>
bool
SharedPtr<T>::unique() const noexcept
{
    return use_count() == 1;
}


template<class T>
template<class U>
bool
SharedPtr<T>::owner_before(const SharedPtr<U>& other) const noexcept
{
    return std::less<shared_ptr_detail::ControlBlockBase*>{}(control_block_, other.control_block_);
}


/// Internal helper functions

template<class T>
void
SharedPtr<T>::addOwner() noexcept
{
    if (control_block_ != nullptr) {
        control_block_->addOwner();
    }
}


template<class T>
void
SharedPtr<T>::releaseOwner() noexcept
{
    if (control_block_ == nullptr) {
        pointer_ = nullptr;
        return;
    }

    auto* block = control_block_;

    pointer_ = nullptr;
    control_block_ = nullptr;

    if (block->releaseOwner()) {
        block->destroyObject();

        if (block->releaseWeak()) {
            delete block;
        }
    }
}

/// Comparison operators

template<class T, class U>
bool operator==(
    const SharedPtr<T>& left,
    const SharedPtr<U>& right
) noexcept
{
    return static_cast<const void*>(left.get())
        == static_cast<const void*>(right.get());
}

template<class T, class U>
bool operator!=(
    const SharedPtr<T>& left,
    const SharedPtr<U>& right
) noexcept
{
    return !(left == right);
}

template<class T>
bool operator==(
    const SharedPtr<T>& pointer,
    std::nullptr_t
) noexcept
{
    return pointer.get() == nullptr;
}

template<class T>
bool operator==(
    std::nullptr_t,
    const SharedPtr<T>& pointer
) noexcept
{
    return pointer.get() == nullptr;
}

template<class T>
bool operator!=(
    const SharedPtr<T>& pointer,
    std::nullptr_t
) noexcept
{
    return pointer.get() != nullptr;
}

template<class T>
bool operator!=(
    std::nullptr_t,
    const SharedPtr<T>& pointer
) noexcept
{
    return pointer.get() != nullptr;
}


/// Free swap

template<class T>
void swap(
    SharedPtr<T>& left,
    SharedPtr<T>& right
) noexcept
{
    left.swap(right);
}


/// makeShared

template<class T, class... Args>
requires (!std::is_array_v<T>)
SharedPtr<T> makeShared(Args&&... args)
{
    return SharedPtr<T>(new T(std::forward<Args>(args)...)
    );
}
