#ifndef __UNIQUE_PTR_HEADERS_CPP__
#define __UNIQUE_PTR_HEADERS_CPP__

namespace my {

/// Single 
template <typename T>
template <typename U, typename>
constexpr default_delete<T>::default_delete(
    const default_delete<U>&
) noexcept
{
}

template <typename T>
void
default_delete<T>::operator()(T* pointer) const noexcept
{
    static_assert(
        sizeof(T) > 0,
        "Cannot delete an incomplete type"
    );

    delete pointer;
}

/// Array 
template <typename T>
template <typename U, typename>
constexpr default_delete<T[]>::default_delete(
    const default_delete<U[]>&
) noexcept
{
}

template <typename T>
template <typename U, typename>
void
default_delete<T[]>::operator()(U* pointer) const noexcept
{
    static_assert(
        sizeof(U) > 0,
        "Cannot delete an array of incomplete type"
    );

    delete[] pointer;
}

// unique_ptr<T, Deleter> constructors

template <typename T, typename Deleter>
constexpr unique_ptr<T, Deleter>::unique_ptr() noexcept
    : pointer_(nullptr),
      deleter_()
{
}

template <typename T, typename Deleter>
constexpr unique_ptr<T, Deleter>::unique_ptr(
    std::nullptr_t
) noexcept
    : unique_ptr()
{
}

template <typename T, typename Deleter>
unique_ptr<T, Deleter>::unique_ptr(
    pointer pointer_value
) noexcept
    : pointer_(pointer_value),
      deleter_()
{
}

template <typename T, typename Deleter>
unique_ptr<T, Deleter>::unique_ptr(
    pointer pointer_value,
    const deleter_type& deleter
) noexcept
    : pointer_(pointer_value),
      deleter_(deleter)
{
}

template <typename T, typename Deleter>
unique_ptr<T, Deleter>::unique_ptr(
    pointer pointer_value,
    deleter_type&& deleter
) noexcept
    : pointer_(pointer_value),
      deleter_(std::move(deleter))
{
}

template <typename T, typename Deleter>
unique_ptr<T, Deleter>::unique_ptr(
    unique_ptr&& other
) noexcept
    : pointer_(other.release()),
      deleter_(std::move(other.get_deleter()))
{
}

template <typename T, typename Deleter>
template <typename U, typename E>
unique_ptr<T, Deleter>::unique_ptr(
    unique_ptr<U, E>&& other
) noexcept
    : pointer_(other.release()),
      deleter_(std::move(other.get_deleter()))
{
}

template <typename T, typename Deleter>
unique_ptr<T, Deleter>::~unique_ptr()
{
    if (pointer_ != nullptr) {
        deleter_(pointer_);
    }
}

// Assignment operators

template <typename T, typename Deleter>
unique_ptr<T, Deleter>&
unique_ptr<T, Deleter>::operator=(unique_ptr&& other) noexcept
{
    if (this != &other) {
        reset(other.release());
        deleter_ = std::move(other.get_deleter());
    }

    return *this;
}

template <typename T, typename Deleter>
template <typename U, typename E>
unique_ptr<T, Deleter>&
unique_ptr<T, Deleter>::operator=(
    unique_ptr<U, E>&& other
) noexcept
{
    reset(other.release());
    deleter_ = std::move(other.get_deleter());

    return *this;
}

template <typename T, typename Deleter>
unique_ptr<T, Deleter>&
unique_ptr<T, Deleter>::operator=(std::nullptr_t) noexcept
{
    reset();

    return *this;
}

// Observers

template <typename T, typename Deleter>
typename unique_ptr<T, Deleter>::pointer
unique_ptr<T, Deleter>::get() const noexcept
{
    return pointer_;
}

template <typename T, typename Deleter>
typename unique_ptr<T, Deleter>::deleter_type&
unique_ptr<T, Deleter>::get_deleter() noexcept
{
    return deleter_;
}

template <typename T, typename Deleter>
const typename unique_ptr<T, Deleter>::deleter_type&
unique_ptr<T, Deleter>::get_deleter() const noexcept
{
    return deleter_;
}

template <typename T, typename Deleter>
unique_ptr<T, Deleter>::operator bool() const noexcept
{
    return pointer_ != nullptr;
}

template <typename T, typename Deleter>
typename unique_ptr<T, Deleter>::element_type&
unique_ptr<T, Deleter>::operator*() const
{
    return *pointer_;
}

template <typename T, typename Deleter>
typename unique_ptr<T, Deleter>::pointer
unique_ptr<T, Deleter>::operator->() const noexcept
{
    return pointer_;
}


// Modifiers

template <typename T, typename Deleter>
typename unique_ptr<T, Deleter>::pointer
unique_ptr<T, Deleter>::release() noexcept
{
    return std::exchange(pointer_, nullptr);
}

template <typename T, typename Deleter>
void
unique_ptr<T, Deleter>::reset(pointer new_pointer) noexcept
{
    pointer old_pointer = std::exchange(
        pointer_,
        new_pointer
    );

    if (old_pointer != nullptr) {
        deleter_(old_pointer);
    }
}

template <typename T, typename Deleter>
void unique_ptr<T, Deleter>::swap(
    unique_ptr& other
) noexcept
{
    using std::swap;

    swap(pointer_, other.pointer_);
    swap(deleter_, other.deleter_);
}

/// unique_ptr<T[], Deleter> constructors

template <typename T, typename Deleter>
constexpr unique_ptr<T[], Deleter>::unique_ptr() noexcept
    : pointer_(nullptr),
      deleter_()
{
}

template <typename T, typename Deleter>
constexpr unique_ptr<T[], Deleter>::unique_ptr(
    std::nullptr_t
) noexcept
    : unique_ptr()
{
}

template <typename T, typename Deleter>
unique_ptr<T[], Deleter>::unique_ptr(
    pointer pointer_value
) noexcept
    : pointer_(pointer_value),
      deleter_()
{
}

template <typename T, typename Deleter>
unique_ptr<T[], Deleter>::unique_ptr(
    pointer pointer_value,
    const deleter_type& deleter
) noexcept
    : pointer_(pointer_value),
      deleter_(deleter)
{
}

template <typename T, typename Deleter>
unique_ptr<T[], Deleter>::unique_ptr(
    pointer pointer_value,
    deleter_type&& deleter
) noexcept
    : pointer_(pointer_value),
      deleter_(std::move(deleter))
{
}

template <typename T, typename Deleter>
unique_ptr<T[], Deleter>::unique_ptr(
    unique_ptr&& other
) noexcept
    : pointer_(other.release()),
      deleter_(std::move(other.get_deleter()))
{
}

template <typename T, typename Deleter>
template <typename U, typename E>
unique_ptr<T[], Deleter>::unique_ptr(
    unique_ptr<U, E>&& other
) noexcept
    : pointer_(other.release()),
      deleter_(std::move(other.get_deleter()))
{
}

template <typename T, typename Deleter>
unique_ptr<T[], Deleter>::~unique_ptr()
{
    if (pointer_ != nullptr) {
        deleter_(pointer_);
    }
}

// ============================================================
// unique_ptr<T[], Deleter> assignment operators
// ============================================================

template <typename T, typename Deleter>
unique_ptr<T[], Deleter>&
unique_ptr<T[], Deleter>::operator=(
    unique_ptr&& other
) noexcept
{
    if (this != &other) {
        reset(other.release());
        deleter_ = std::move(other.get_deleter());
    }

    return *this;
}

template <typename T, typename Deleter>
template <typename U, typename E>
unique_ptr<T[], Deleter>&
unique_ptr<T[], Deleter>::operator=(
    unique_ptr<U, E>&& other
) noexcept
{
    reset(other.release());
    deleter_ = std::move(other.get_deleter());

    return *this;
}

template <typename T, typename Deleter>
unique_ptr<T[], Deleter>&
unique_ptr<T[], Deleter>::operator=(
    std::nullptr_t
) noexcept
{
    reset();

    return *this;
}

// unique_ptr<T[], Deleter> observers

template <typename T, typename Deleter>
typename unique_ptr<T[], Deleter>::pointer
unique_ptr<T[], Deleter>::get() const noexcept
{
    return pointer_;
}

template <typename T, typename Deleter>
typename unique_ptr<T[], Deleter>::deleter_type&
unique_ptr<T[], Deleter>::get_deleter() noexcept
{
    return deleter_;
}

template <typename T, typename Deleter>
const typename unique_ptr<T[], Deleter>::deleter_type&
unique_ptr<T[], Deleter>::get_deleter() const noexcept
{
    return deleter_;
}

template <typename T, typename Deleter>
unique_ptr<T[], Deleter>::operator bool() const noexcept
{
    return pointer_ != nullptr;
}

template <typename T, typename Deleter>
typename unique_ptr<T[], Deleter>::element_type&
unique_ptr<T[], Deleter>::operator[](
    std::size_t index
) const
{
    return pointer_[index];
}

// unique_ptr<T[], Deleter> modifiers

template <typename T, typename Deleter>
typename unique_ptr<T[], Deleter>::pointer
unique_ptr<T[], Deleter>::release() noexcept
{
    return std::exchange(pointer_, nullptr);
}

template <typename T, typename Deleter>
void unique_ptr<T[], Deleter>::reset(
    pointer new_pointer
) noexcept
{
    pointer old_pointer = std::exchange(
        pointer_,
        new_pointer
    );

    if (old_pointer != nullptr) {
        deleter_(old_pointer);
    }
}

template <typename T, typename Deleter>
void unique_ptr<T[], Deleter>::swap(
    unique_ptr& other
) noexcept
{
    using std::swap;

    swap(pointer_, other.pointer_);
    swap(deleter_, other.deleter_);
}

template <typename T, typename Deleter>
void swap(
    unique_ptr<T, Deleter>& lhs,
    unique_ptr<T, Deleter>& rhs
) noexcept
{
    lhs.swap(rhs);
}

// Comparisons between unique_ptr objects

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator==(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
) noexcept
{
    return lhs.get() == rhs.get();
}

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator!=(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
) noexcept
{
    return !(lhs == rhs);
}

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator<(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
)
{
    using common_pointer = std::common_type_t<
        typename unique_ptr<T1, D1>::pointer,
        typename unique_ptr<T2, D2>::pointer
    >;

    return std::less<common_pointer>{}(
        lhs.get(),
        rhs.get()
    );
}

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator<=(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
)
{
    return !(rhs < lhs);
}

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator>(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
)
{
    return rhs < lhs;
}

template <
    typename T1,
    typename D1,
    typename T2,
    typename D2
>
bool operator>=(
    const unique_ptr<T1, D1>& lhs,
    const unique_ptr<T2, D2>& rhs
)
{
    return !(lhs < rhs);
}

// Comparisons with nullptr

template <typename T, typename Deleter>
bool operator==(
    const unique_ptr<T, Deleter>& pointer,
    std::nullptr_t
) noexcept
{
    return pointer.get() == nullptr;
}

template <typename T, typename Deleter>
bool operator==(
    std::nullptr_t,
    const unique_ptr<T, Deleter>& pointer
) noexcept
{
    return pointer.get() == nullptr;
}

template <typename T, typename Deleter>
bool operator!=(
    const unique_ptr<T, Deleter>& pointer,
    std::nullptr_t
) noexcept
{
    return pointer.get() != nullptr;
}

template <typename T, typename Deleter>
bool operator!=(
    std::nullptr_t,
    const unique_ptr<T, Deleter>& pointer
) noexcept
{
    return pointer.get() != nullptr;
}

template <typename T, typename... Args>
std::enable_if_t<!std::is_array_v<T>, unique_ptr<T>>
make_unique(Args&&... args)
{
    return unique_ptr<T>(
        new T(std::forward<Args>(args)...)
    );
}

template <typename T>
std::enable_if_t<
    std::is_unbounded_array_v<T>,
    unique_ptr<T>
>
make_unique(std::size_t size)
{
    using element_type = std::remove_extent_t<T>;

    return unique_ptr<T>(
        new element_type[size]()
    );
}

} // namespace my

#endif /// __UNIQUE_PTR_HEADERS_CPP__