#pragma once

#include "shared_ptr.hpp"

#include <concepts>
#include <cstddef>
#include <functional>
#include <utility>

template<class T>
class WeakPtr {
public:
    using element_type = T;

    constexpr WeakPtr() noexcept = default;

    WeakPtr(const WeakPtr& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    WeakPtr(const WeakPtr<U>& other) noexcept;

    WeakPtr(WeakPtr&& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    WeakPtr(WeakPtr<U>&& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    WeakPtr(const SharedPtr<U>& owner) noexcept;

    ~WeakPtr();

    WeakPtr& operator=(const WeakPtr& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    WeakPtr& operator=(const WeakPtr<U>& other) noexcept;

    WeakPtr& operator=(WeakPtr&& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    WeakPtr& operator=(WeakPtr<U>&& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    WeakPtr& operator=(const SharedPtr<U>& owner) noexcept;

    void reset() noexcept;

    void swap(WeakPtr& other) noexcept;

    [[nodiscard]]
    std::size_t use_count() const noexcept;

    [[nodiscard]]
    bool expired() const noexcept;

    [[nodiscard]]
    SharedPtr<T> lock() const noexcept;

    template<class U>
    [[nodiscard]]
    bool owner_before(const WeakPtr<U>& other) const noexcept;

    template<class U>
    [[nodiscard]]
    bool owner_before(const SharedPtr<U>& other) const noexcept;

private:
    template<class U>
    friend class WeakPtr;

    void addWeak() noexcept;
    void releaseWeak() noexcept;

private:
    T* pointer_ = nullptr;

    shared_ptr_detail::ControlBlockBase* control_block_ = nullptr;
};


template<class T>
void swap(
    WeakPtr<T>& left,
    WeakPtr<T>& right
) noexcept;


#include "templates/weak_ptr.cpp"
