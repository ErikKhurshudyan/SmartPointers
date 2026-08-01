#pragma once

#include <atomic>
#include <concepts>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>



namespace shared_ptr_detail {

template<class U>
struct DefaultDelete {
    void operator()(U* pointer) const noexcept
    {
        static_assert(
            sizeof(U) > 0,
            "Cannot delete an incomplete type."
        );

        delete pointer;
    }
};

class ControlBlockBase {
public:
    ControlBlockBase() noexcept = default;

    ControlBlockBase(const ControlBlockBase&) = delete;
    ControlBlockBase& operator=(const ControlBlockBase&) = delete;

    virtual ~ControlBlockBase() = default;

    void addOwner() noexcept;

    [[nodiscard]]
    bool tryAddOwner() noexcept;

    [[nodiscard]]
    bool releaseOwner() noexcept;

    void addWeak() noexcept;

    [[nodiscard]]
    bool releaseWeak() noexcept;

    [[nodiscard]]
    std::size_t useCount() const noexcept;

    virtual void destroyObject() noexcept = 0;

private:
    std::atomic_size_t owner_count_{1};
    std::atomic_size_t weak_count_{1};
};


template<class U, class Deleter>
class PointerControlBlock final : public ControlBlockBase {
public:
    PointerControlBlock(U* pointer, Deleter deleter);

    void destroyObject() noexcept override;

private:
    U* pointer_;

    [[no_unique_address]]
    Deleter deleter_;
};

} // namespace shared_ptr_detail

template<class T>
class WeakPtr;

template <class T>
class SharedPtr {
    static_assert(
        !std::is_array_v<T>,
        "This SharedPtr version does not support arrays yet."
    );

public:
    using element_type = T;

    constexpr SharedPtr() noexcept = default;

    constexpr SharedPtr(std::nullptr_t) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    explicit SharedPtr(U* pointer);

    template<class U, class Deleter>
        requires std::convertible_to<U*, T*>
    SharedPtr(U* pointer, Deleter deleter);

    SharedPtr(const SharedPtr& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    SharedPtr(const SharedPtr<U>& other) noexcept;

    SharedPtr(SharedPtr&& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    SharedPtr(SharedPtr<U>&& other) noexcept;

    template<class U>
    SharedPtr(
        const SharedPtr<U>& owner,
        T* aliasPointer
    ) noexcept;

    template<class U>
    SharedPtr(
        SharedPtr<U>&& owner,
        T* aliasPointer
    ) noexcept;

    ~SharedPtr();

    SharedPtr& operator=(const SharedPtr& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    SharedPtr& operator=(const SharedPtr<U>& other) noexcept;

    SharedPtr& operator=(SharedPtr&& other) noexcept;

    template<class U>
        requires std::convertible_to<U*, T*>
    SharedPtr& operator=(SharedPtr<U>&& other) noexcept;

    SharedPtr& operator=(std::nullptr_t) noexcept;

    void reset() noexcept;

    template<class U>
    requires std::convertible_to<U*, T*>
    void reset(U* pointer);

    template<class U, class Deleter>
    requires std::convertible_to<U*, T*>
    void reset(U* pointer, Deleter deleter);

    void swap(SharedPtr& other) noexcept;

    [[nodiscard]]
    T* get() const noexcept;

    [[nodiscard]]
    std::add_lvalue_reference_t<T> operator*() const noexcept
        requires (!std::is_void_v<T>);

    [[nodiscard]]
    T* operator->() const noexcept;

    [[nodiscard]]
    explicit operator bool() const noexcept;

    [[nodiscard]]
    std::size_t use_count() const noexcept;

    [[nodiscard]]
    bool unique() const noexcept;

    template<class U>
    [[nodiscard]]
    bool owner_before(const SharedPtr<U>& other) const noexcept;

private:
    template<class U>
    friend class SharedPtr;
    template<class U>
    friend class WeakPtr;

    void addOwner() noexcept;
    void releaseOwner() noexcept;

private:
    T* pointer_ = nullptr;

    shared_ptr_detail::ControlBlockBase* control_block_ = nullptr;
};


template<class T, class U>
[[nodiscard]]
bool operator==(
    const SharedPtr<T>& left,
    const SharedPtr<U>& right
) noexcept;


template<class T, class U>
[[nodiscard]]
bool operator!=(
    const SharedPtr<T>& left,
    const SharedPtr<U>& right
) noexcept;


template<class T>
[[nodiscard]]
bool operator==(
    const SharedPtr<T>& pointer,
    std::nullptr_t
) noexcept;


template<class T>
[[nodiscard]]
bool operator==(
    std::nullptr_t,
    const SharedPtr<T>& pointer
) noexcept;


template<class T>
[[nodiscard]]
bool operator!=(
    const SharedPtr<T>& pointer,
    std::nullptr_t
) noexcept;


template<class T>
[[nodiscard]]
bool operator!=(
    std::nullptr_t,
    const SharedPtr<T>& pointer
) noexcept;


template<class T>
void swap(
    SharedPtr<T>& left,
    SharedPtr<T>& right
) noexcept;


template<class T, class... Args>
    requires (!std::is_array_v<T>)
[[nodiscard]]
SharedPtr<T> makeShared(Args&&... args);


#include "templates/shared_ptr.cpp"
