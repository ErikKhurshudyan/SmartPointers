#ifndef __UNIQUE_PTR_HPP__
#define __UNIQUE_PTR_HPP__

#include <cstddef>
#include <type_traits>
#include <utility>
#include <functional>

namespace my {

/// default_delete for a single object

template <typename T>
struct default_delete {
    constexpr default_delete() noexcept = default;

    template <typename U,
              typename = std::enable_if_t<std::is_convertible_v<U*, T*>> >
    constexpr default_delete(const default_delete<U>&) noexcept;

    void operator()(T* pointer) const noexcept;
};


/// default_delete specialization for arrays

template <typename T>
struct default_delete<T[]> {
    constexpr default_delete() noexcept = default;

    template <typename U,
              typename = std::enable_if_t<std::is_convertible_v<U(*)[], T(*)[]>> >
    constexpr default_delete(const default_delete<U[]>&) noexcept;

    template <typename U, 
              typename = std::enable_if_t<std::is_convertible_v<U(*)[], T(*)[]>> >
    void operator()(U* pointer) const noexcept;
};

template <typename T, typename Deleter = default_delete<T>>
class unique_ptr;

template <typename T, typename Deleter>
class unique_ptr {
public:
    using pointer      = T*;
    using element_type = T;
    using deleter_type = Deleter;

    /// Constructors
    constexpr unique_ptr()                                         noexcept;
    constexpr unique_ptr(std::nullptr_t)                           noexcept;
    explicit  unique_ptr(pointer pointer_value)                    noexcept;
    unique_ptr(pointer pointer_value, const deleter_type& deleter) noexcept;
    unique_ptr(pointer pointer_value, deleter_type&& deleter)      noexcept;
    unique_ptr(unique_ptr&& other)                                 noexcept;
    template <typename U, typename E>
    unique_ptr(unique_ptr<U, E>&& other)                           noexcept;
    unique_ptr(const unique_ptr&) = delete;
    ~unique_ptr();

    // Assignment operators

    unique_ptr& operator=(unique_ptr&& other)       noexcept;
    template <typename U, typename E>
    unique_ptr& operator=(unique_ptr<U, E>&& other) noexcept;
    unique_ptr& operator=(std::nullptr_t)           noexcept;
    unique_ptr& operator=(const unique_ptr&) = delete;

    // Observers

    pointer get()                     const noexcept;
    deleter_type& get_deleter()             noexcept;
    const deleter_type& get_deleter() const noexcept;
    explicit operator bool()          const noexcept;
    element_type& operator*()         const;
    pointer operator->()              const noexcept;

    // Modifiers

    pointer release() noexcept;
    void reset(pointer new_pointer = pointer()) noexcept;
    void swap(unique_ptr& other)                noexcept;

private:
    pointer pointer_;
    deleter_type deleter_;
};


// unique_ptr specialization for arrays

template <typename T, typename Deleter>
class unique_ptr<T[], Deleter> {
public:
    using pointer      = T*;
    using element_type = T;
    using deleter_type = Deleter;

    // Constructors

    constexpr unique_ptr()                                         noexcept;
    constexpr unique_ptr(std::nullptr_t)                           noexcept;
    explicit unique_ptr(pointer pointer_value)                     noexcept;
    unique_ptr(pointer pointer_value, const deleter_type& deleter) noexcept;
    unique_ptr(pointer pointer_value, deleter_type&& deleter)      noexcept;
    unique_ptr(unique_ptr&& other)                                 noexcept;
    template <typename U, typename E>
    unique_ptr(unique_ptr<U, E>&& other) noexcept;
    unique_ptr(const unique_ptr&) = delete;
    ~unique_ptr();

    // Assignment operators

    unique_ptr& operator=(unique_ptr&& other)       noexcept;
    template <typename U, typename E>
    unique_ptr& operator=(unique_ptr<U, E>&& other) noexcept;
    unique_ptr& operator=(std::nullptr_t)           noexcept;
    unique_ptr& operator=(const unique_ptr&) = delete;

    
    pointer get()                     const noexcept;
    deleter_type& get_deleter()             noexcept;
    const deleter_type& get_deleter() const noexcept;
    explicit operator bool()          const noexcept;
    element_type& operator[](std::size_t index) const;

    // Modifiers

    pointer release()                           noexcept;
    void reset(pointer new_pointer = pointer()) noexcept;
    void swap(unique_ptr& other)                noexcept;

private:
    pointer pointer_;
    deleter_type deleter_;
};




template <typename T, typename Deleter>
void swap(unique_ptr<T, Deleter>& lhs, unique_ptr<T, Deleter>& rhs) noexcept;

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator==(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
) noexcept;

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator!=(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
) noexcept;

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator<(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
);

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator<=(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
);

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator>(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
);

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator>=(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
);


// Comparisons with nullptr

template <typename T, typename Deleter>
bool operator==(
    const unique_ptr<T, Deleter>& pointer,
    std::nullptr_t
) noexcept;

template <typename T, typename Deleter>
bool operator==(
    std::nullptr_t,
    const unique_ptr<T, Deleter>& pointer
) noexcept;

template <typename T, typename Deleter>
bool operator!=(
    const unique_ptr<T, Deleter>& pointer,
    std::nullptr_t
) noexcept;

template <typename T, typename Deleter>
bool operator!=(
    std::nullptr_t,
    const unique_ptr<T, Deleter>& pointer
) noexcept;

// make_unique for single objects

template <typename T, typename... Args>
std::enable_if_t<!std::is_array_v<T>, unique_ptr<T>>
make_unique(Args&&... args);

template <typename T>
std::enable_if_t<std::is_unbounded_array_v<T>, unique_ptr<T>>
make_unique(std::size_t size);

template <typename T, typename... Args>
std::enable_if_t<std::is_bounded_array_v<T>, void>
make_unique(Args&&...) = delete;


} // namespace my

#include "templates/unique_ptr.cpp"

#endif /// __UNIQUE_PTR_HPP__