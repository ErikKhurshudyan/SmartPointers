#pragma once

#include "headers/weak_ptr.hpp"

/// Copy constructors

template<class T>
WeakPtr<T>::WeakPtr(
    const WeakPtr& other
) noexcept
    : pointer_(other.pointer_),
      control_block_(other.control_block_)
{
    addWeak();
}


template<class T>
template<class U>
requires std::convertible_to<U*, T*>
WeakPtr<T>::WeakPtr(
    const WeakPtr<U>& other
) noexcept
    : pointer_(other.pointer_),
      control_block_(other.control_block_)
{
    addWeak();
}


/// Move constructors

template<class T>
WeakPtr<T>::WeakPtr(
WeakPtr&& other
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
WeakPtr<T>::WeakPtr(
    WeakPtr<U>&& other
) noexcept
    : pointer_(other.pointer_),
      control_block_(other.control_block_)
{
    other.pointer_ = nullptr;
    other.control_block_ = nullptr;
}


/// Constructor from SharedPtr

template<class T>
template<class U>
    requires std::convertible_to<U*, T*>
WeakPtr<T>::WeakPtr(
    const SharedPtr<U>& owner
) noexcept
    : pointer_(owner.pointer_),
      control_block_(owner.control_block_)
{
    addWeak();
}


/// Destructor

template<class T>
WeakPtr<T>::~WeakPtr()
{
    releaseWeak();
}


/// Copy assignment

template<class T>
WeakPtr<T>& WeakPtr<T>::operator=(
    const WeakPtr& other
) noexcept
{
    if (this != &other) {
        WeakPtr temporary(other);
        swap(temporary);
    }

    return *this;
}


template<class T>
template<class U>
requires std::convertible_to<U*, T*>
WeakPtr<T>& WeakPtr<T>::operator=(
    const WeakPtr<U>& other
) noexcept
{
    WeakPtr temporary(other);
    swap(temporary);

    return *this;
}


/// Move assignment

template<class T>
WeakPtr<T>& WeakPtr<T>::operator=(
    WeakPtr&& other
) noexcept
{
    if (this != &other) {
        WeakPtr temporary(std::move(other));
        swap(temporary);
    }

    return *this;
}

template<class T>
template<class U>
    requires std::convertible_to<U*, T*>
WeakPtr<T>& WeakPtr<T>::operator=(
    WeakPtr<U>&& other
) noexcept
{
    WeakPtr temporary(std::move(other));
    swap(temporary);

    return *this;
}


/// Assignment from SharedPtr

template<class T>
template<class U>
    requires std::convertible_to<U*, T*>
WeakPtr<T>& WeakPtr<T>::operator=(
    const SharedPtr<U>& owner
) noexcept
{
    WeakPtr temporary(owner);
    swap(temporary);

    return *this;
}

/// reset

template<class T>
void
WeakPtr<T>::reset() noexcept
{
    WeakPtr temporary;
    swap(temporary);
}



/// swap

template<class T>
void WeakPtr<T>::swap(
    WeakPtr& other
) noexcept
{
    std::swap(pointer_, other.pointer_);
    std::swap(control_block_, other.control_block_);
}


/// use_count

template<class T>
std::size_t
WeakPtr<T>::use_count() const noexcept
{
    if (control_block_ == nullptr) {
        return 0;
    }

    return control_block_->useCount();
}


/// expired

template<class T>
bool
WeakPtr<T>::expired() const noexcept
{
    return use_count() == 0;
}


/// lock

template<class T>
SharedPtr<T>
WeakPtr<T>::lock() const noexcept
{
    SharedPtr<T> result;

    if (control_block_ == nullptr) {
        return result;
    }

    if (!control_block_->tryAddOwner()) {
        return result;
    }

    result.pointer_ = pointer_;
    result.control_block_ = control_block_;

    return result;
}


/// owner_before

template<class T>
template<class U>
bool
WeakPtr<T>::owner_before(
    const WeakPtr<U>& other
) const noexcept
{
    return std::less<
        shared_ptr_detail::ControlBlockBase*
    >{}(
        control_block_,
        other.control_block_
    );
}


template<class T>
template<class U>
bool
WeakPtr<T>::owner_before(
    const SharedPtr<U>& other
) const noexcept
{
    return std::less<
        shared_ptr_detail::ControlBlockBase*
    >{}(
        control_block_,
        other.control_block_
    );
}


/// Internal helper functions

template<class T>
void
WeakPtr<T>::addWeak() noexcept
{
    if (control_block_ != nullptr) {
        control_block_->addWeak();
    }
}


template<class T>
void
WeakPtr<T>::releaseWeak() noexcept
{
    if (control_block_ == nullptr) {
        pointer_ = nullptr;
        return;
    }

    auto* block = control_block_;

    pointer_ = nullptr;
    control_block_ = nullptr;

    if (block->releaseWeak()) {
        delete block;
    }
}


/// Free swap

template<class T>
void
swap(
    WeakPtr<T>& left,
    WeakPtr<T>& right
) noexcept
{
    left.swap(right);
}
