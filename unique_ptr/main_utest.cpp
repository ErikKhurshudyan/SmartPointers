#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "headers/unique_ptr.hpp"

namespace {

// ============================================================
// Compile-time checks
// ============================================================

static_assert(
    !std::is_copy_constructible_v<my::unique_ptr<int>>
);

static_assert(
    !std::is_copy_assignable_v<my::unique_ptr<int>>
);

static_assert(
    std::is_move_constructible_v<my::unique_ptr<int>>
);

static_assert(
    std::is_move_assignable_v<my::unique_ptr<int>>
);

static_assert(
    std::is_constructible_v<my::unique_ptr<int>, int*>
);

static_assert(
    !std::is_convertible_v<int*, my::unique_ptr<int>>
);


// ============================================================
// Helper types
// ============================================================

struct Tracked {
    static inline int alive       = 0;
    static inline int constructed = 0;
    static inline int destroyed   = 0;

    int value = 0;

    explicit Tracked(int initial_value = 0)
        : value(initial_value)
    {
        ++alive;
        ++constructed;
    }

    ~Tracked()
    {
        --alive;
        ++destroyed;
    }

    static void clear_counters() noexcept
    {
        alive       = 0;
        constructed = 0;
        destroyed   = 0;
    }
};


struct Widget {
    explicit Widget(int initial_value)
        : value(initial_value)
    {
    }

    void set_value(int new_value) noexcept
    {
        value = new_value;
    }

    [[nodiscard]]
    int get_value() const noexcept
    {
        return value;
    }

    int value;
};


struct TaggedDeleter {
    int id = 0;
    std::vector<int>* log = nullptr;

    void operator()(int* pointer) const noexcept
    {
        if (log != nullptr) {
            log->push_back(id);
        }

        delete pointer;
    }
};


struct TaggedArrayDeleter {
    int id = 0;
    std::vector<int>* log = nullptr;

    void operator()(int* pointer) const noexcept
    {
        if (log != nullptr) {
            log->push_back(id);
        }

        delete[] pointer;
    }
};


struct Base {
    static inline int destroyed = 0;

    virtual ~Base()
    {
        ++destroyed;
    }

    [[nodiscard]]
    virtual int type() const noexcept
    {
        return 1;
    }
};


struct Derived final : Base {
    static inline int destroyed = 0;

    ~Derived() override
    {
        ++destroyed;
    }

    [[nodiscard]]
    int type() const noexcept override
    {
        return 2;
    }
};


struct ForwardProbe {
    explicit ForwardProbe(const std::string& source)
        : text(source),
          received_rvalue(false)
    {
    }

    explicit ForwardProbe(std::string&& source)
        : text(std::move(source)),
          received_rvalue(true)
    {
    }

    std::string text;
    bool received_rvalue;
};

} // namespace


// ============================================================
// Type properties
// ============================================================

TEST(UniquePtrTypeTraits, CopyIsDisabledAndMoveIsEnabled)
{
    SUCCEED();
}


// ============================================================
// Constructors
// ============================================================

TEST(UniquePtrConstructors, DefaultConstructorCreatesEmptyPointer)
{
    my::unique_ptr<int> pointer;

    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_FALSE(static_cast<bool>(pointer));
}


TEST(UniquePtrConstructors, NullptrConstructorCreatesEmptyPointer)
{
    my::unique_ptr<int> pointer(nullptr);

    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_FALSE(static_cast<bool>(pointer));
}


TEST(UniquePtrConstructors, RawPointerConstructorTakesOwnership)
{
    int* raw_pointer = new int(42);

    my::unique_ptr<int> pointer(raw_pointer);

    EXPECT_EQ(pointer.get(), raw_pointer);
    EXPECT_EQ(*pointer, 42);
    EXPECT_TRUE(static_cast<bool>(pointer));
}


TEST(UniquePtrConstructors, LvalueCustomDeleterIsCopied)
{
    std::vector<int> log;

    TaggedDeleter deleter{
        7,
        &log
    };

    {
        my::unique_ptr<int, TaggedDeleter> pointer(
            new int(42),
            deleter
        );

        EXPECT_EQ(pointer.get_deleter().id, 7);
        EXPECT_EQ(*pointer, 42);
    }

    ASSERT_EQ(log.size(), 1U);
    EXPECT_EQ(log[0], 7);
}


TEST(UniquePtrConstructors, RvalueCustomDeleterIsMoved)
{
    std::vector<int> log;

    {
        my::unique_ptr<int, TaggedDeleter> pointer(
            new int(42),
            TaggedDeleter{9, &log}
        );

        EXPECT_EQ(pointer.get_deleter().id, 9);
    }

    ASSERT_EQ(log.size(), 1U);
    EXPECT_EQ(log[0], 9);
}


// ============================================================
// Destructor
// ============================================================

TEST(UniquePtrDestructor, DeletesOwnedObject)
{
    Tracked::clear_counters();

    {
        my::unique_ptr<Tracked> pointer(
            new Tracked(42)
        );

        EXPECT_EQ(Tracked::alive, 1);
        EXPECT_EQ(Tracked::constructed, 1);
        EXPECT_EQ(Tracked::destroyed, 0);
    }

    EXPECT_EQ(Tracked::alive, 0);
    EXPECT_EQ(Tracked::destroyed, 1);
}


TEST(UniquePtrDestructor, EmptyPointerDeletesNothing)
{
    Tracked::clear_counters();

    {
        my::unique_ptr<Tracked> pointer;
    }

    EXPECT_EQ(Tracked::constructed, 0);
    EXPECT_EQ(Tracked::destroyed, 0);
}


// ============================================================
// Observer operators
// ============================================================

TEST(UniquePtrObservers, DereferenceOperatorReturnsObject)
{
    my::unique_ptr<int> pointer(
        new int(42)
    );

    EXPECT_EQ(*pointer, 42);

    *pointer = 100;

    EXPECT_EQ(*pointer, 100);
}


TEST(UniquePtrObservers, ArrowOperatorAccessesObject)
{
    my::unique_ptr<Widget> pointer(
        new Widget(10)
    );

    EXPECT_EQ(pointer->get_value(), 10);

    pointer->set_value(25);

    EXPECT_EQ(pointer->get_value(), 25);
}


TEST(UniquePtrObservers, GetReturnsRawPointerWithoutReleasingOwnership)
{
    my::unique_ptr<int> pointer(
        new int(42)
    );

    int* raw_pointer = pointer.get();

    EXPECT_EQ(raw_pointer, pointer.get());
    EXPECT_EQ(*raw_pointer, 42);
    EXPECT_TRUE(static_cast<bool>(pointer));
}


TEST(UniquePtrObservers, GetDeleterReturnsStoredDeleter)
{
    std::vector<int> log;

    my::unique_ptr<int, TaggedDeleter> pointer(
        new int(42),
        TaggedDeleter{10, &log}
    );

    EXPECT_EQ(pointer.get_deleter().id, 10);

    pointer.get_deleter().id = 20;

    EXPECT_EQ(pointer.get_deleter().id, 20);

    const auto& const_pointer = pointer;

    EXPECT_EQ(const_pointer.get_deleter().id, 20);
}


// ============================================================
// Move construction
// ============================================================

TEST(UniquePtrMoveConstructor, TransfersOwnership)
{
    Tracked::clear_counters();

    {
        my::unique_ptr<Tracked> source(
            new Tracked(42)
        );

        Tracked* raw_pointer = source.get();

        my::unique_ptr<Tracked> destination(
            std::move(source)
        );

        EXPECT_EQ(source.get(), nullptr);
        EXPECT_FALSE(static_cast<bool>(source));

        EXPECT_EQ(destination.get(), raw_pointer);
        EXPECT_TRUE(static_cast<bool>(destination));
        EXPECT_EQ(destination->value, 42);
    }

    EXPECT_EQ(Tracked::destroyed, 1);
}


TEST(UniquePtrMoveConstructor, ConvertsDerivedPointerToBasePointer)
{
    Base::destroyed = 0;
    Derived::destroyed = 0;

    {
        my::unique_ptr<Derived> source(
            new Derived
        );

        my::unique_ptr<Base> destination(
            std::move(source)
        );

        EXPECT_EQ(source.get(), nullptr);
        ASSERT_NE(destination.get(), nullptr);
        EXPECT_EQ(destination->type(), 2);
    }

    EXPECT_EQ(Derived::destroyed, 1);
    EXPECT_EQ(Base::destroyed, 1);
}


// ============================================================
// Move assignment
// ============================================================

TEST(UniquePtrMoveAssignment, DeletesOldResourceWithOldDeleter)
{
    std::vector<int> log;

    {
        my::unique_ptr<int, TaggedDeleter> source(
            new int(100),
            TaggedDeleter{2, &log}
        );

        my::unique_ptr<int, TaggedDeleter> destination(
            new int(200),
            TaggedDeleter{1, &log}
        );

        destination = std::move(source);

        ASSERT_EQ(log.size(), 1U);
        EXPECT_EQ(log[0], 1);

        EXPECT_EQ(source.get(), nullptr);
        EXPECT_EQ(*destination, 100);
        EXPECT_EQ(destination.get_deleter().id, 2);
    }

    ASSERT_EQ(log.size(), 2U);

    EXPECT_EQ(log[0], 1);
    EXPECT_EQ(log[1], 2);
}


TEST(UniquePtrMoveAssignment, ConvertsDerivedPointerToBasePointer)
{
    Base::destroyed = 0;
    Derived::destroyed = 0;

    {
        my::unique_ptr<Derived> source(
            new Derived
        );

        my::unique_ptr<Base> destination(
            new Base
        );

        destination = std::move(source);

        // Destination-ի հին Base object-ը արդեն ջնջվել է։
        EXPECT_EQ(Base::destroyed, 1);

        EXPECT_EQ(source.get(), nullptr);
        ASSERT_NE(destination.get(), nullptr);
        EXPECT_EQ(destination->type(), 2);
    }

    EXPECT_EQ(Derived::destroyed, 1);

    // Մեկը հին Base object-ն է,
    // մյուսը՝ Derived-ի Base մասը։
    EXPECT_EQ(Base::destroyed, 2);
}


// ============================================================
// nullptr assignment
// ============================================================

TEST(UniquePtrNullAssignment, DeletesResourceAndBecomesEmpty)
{
    Tracked::clear_counters();

    my::unique_ptr<Tracked> pointer(
        new Tracked(42)
    );

    EXPECT_EQ(Tracked::alive, 1);

    pointer = nullptr;

    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_FALSE(static_cast<bool>(pointer));

    EXPECT_EQ(Tracked::alive, 0);
    EXPECT_EQ(Tracked::destroyed, 1);
}


// ============================================================
// release
// ============================================================

TEST(UniquePtrRelease, ReturnsPointerWithoutDeletingObject)
{
    Tracked::clear_counters();

    Tracked* raw_pointer = nullptr;

    {
        my::unique_ptr<Tracked> pointer(
            new Tracked(42)
        );

        raw_pointer = pointer.release();

        EXPECT_EQ(pointer.get(), nullptr);
        EXPECT_FALSE(static_cast<bool>(pointer));

        EXPECT_NE(raw_pointer, nullptr);
        EXPECT_EQ(raw_pointer->value, 42);

        EXPECT_EQ(Tracked::destroyed, 0);
    }

    // unique_ptr-ը դատարկ էր, հետևաբար ոչինչ չի ջնջել։
    EXPECT_EQ(Tracked::destroyed, 0);

    delete raw_pointer;

    EXPECT_EQ(Tracked::destroyed, 1);
}


// ============================================================
// reset
// ============================================================

TEST(UniquePtrReset, ReplacesOwnedObject)
{
    Tracked::clear_counters();

    my::unique_ptr<Tracked> pointer(
        new Tracked(10)
    );

    pointer.reset(
        new Tracked(20)
    );

    EXPECT_EQ(Tracked::alive, 1);
    EXPECT_EQ(Tracked::destroyed, 1);

    ASSERT_NE(pointer.get(), nullptr);
    EXPECT_EQ(pointer->value, 20);

    pointer.reset();

    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_EQ(Tracked::alive, 0);
    EXPECT_EQ(Tracked::destroyed, 2);
}


// ============================================================
// swap
// ============================================================

TEST(UniquePtrSwap, MemberSwapExchangesOwnership)
{
    my::unique_ptr<int> first(
        new int(10)
    );

    my::unique_ptr<int> second(
        new int(20)
    );

    int* first_raw = first.get();
    int* second_raw = second.get();

    first.swap(second);

    EXPECT_EQ(first.get(), second_raw);
    EXPECT_EQ(second.get(), first_raw);

    EXPECT_EQ(*first, 20);
    EXPECT_EQ(*second, 10);
}


TEST(UniquePtrSwap, NonMemberSwapExchangesOwnership)
{
    my::unique_ptr<int> first(
        new int(10)
    );

    my::unique_ptr<int> second(
        new int(20)
    );

    my::swap(first, second);

    EXPECT_EQ(*first, 20);
    EXPECT_EQ(*second, 10);
}


TEST(UniquePtrSwap, SwapsDeletersTogetherWithPointers)
{
    std::vector<int> log;

    {
        my::unique_ptr<int, TaggedDeleter> first(
            new int(10),
            TaggedDeleter{1, &log}
        );

        my::unique_ptr<int, TaggedDeleter> second(
            new int(20),
            TaggedDeleter{2, &log}
        );

        first.swap(second);

        EXPECT_EQ(*first, 20);
        EXPECT_EQ(first.get_deleter().id, 2);

        EXPECT_EQ(*second, 10);
        EXPECT_EQ(second.get_deleter().id, 1);

        first.reset();
        second.reset();
    }

    ASSERT_EQ(log.size(), 2U);
    EXPECT_EQ(log[0], 2);
    EXPECT_EQ(log[1], 1);
}


// ============================================================
// Comparisons
// ============================================================

TEST(UniquePtrComparisons, EqualityComparesPointerAddresses)
{
    my::unique_ptr<int> first;
    my::unique_ptr<int> second;
    my::unique_ptr<int> owner(new int(42));

    EXPECT_TRUE(first == second);
    EXPECT_FALSE(first != second);

    EXPECT_TRUE(owner == owner);
    EXPECT_FALSE(owner == first);
    EXPECT_TRUE(owner != first);
}


TEST(UniquePtrComparisons, NullptrComparisonsWorkInBothDirections)
{
    my::unique_ptr<int> empty;
    my::unique_ptr<int> owner(new int(42));

    EXPECT_TRUE(empty == nullptr);
    EXPECT_TRUE(nullptr == empty);

    EXPECT_FALSE(empty != nullptr);
    EXPECT_FALSE(nullptr != empty);

    EXPECT_TRUE(owner != nullptr);
    EXPECT_TRUE(nullptr != owner);

    EXPECT_FALSE(owner == nullptr);
    EXPECT_FALSE(nullptr == owner);
}


TEST(UniquePtrComparisons, RelationalOperatorsAreConsistent)
{
    my::unique_ptr<int> first(new int(10));
    my::unique_ptr<int> second(new int(20));

    EXPECT_EQ(first < second, second > first);
    EXPECT_EQ(first > second, second < first);

    EXPECT_EQ(first <= second, !(second < first));
    EXPECT_EQ(first >= second, !(first < second));

    EXPECT_TRUE(first <= first);
    EXPECT_TRUE(first >= first);
    EXPECT_FALSE(first < first);
    EXPECT_FALSE(first > first);
}


// ============================================================
// make_unique for single objects
// ============================================================

TEST(MakeUnique, ConstructsSingleObject)
{
    auto pointer = my::make_unique<Widget>(42);

    ASSERT_NE(pointer.get(), nullptr);
    EXPECT_EQ(pointer->get_value(), 42);
}


TEST(MakeUnique, PerfectlyForwardsLvalue)
{
    std::string text = "lvalue";

    auto pointer = my::make_unique<ForwardProbe>(text);

    EXPECT_EQ(pointer->text, "lvalue");
    EXPECT_FALSE(pointer->received_rvalue);
}


TEST(MakeUnique, PerfectlyForwardsRvalue)
{
    auto pointer = my::make_unique<ForwardProbe>(
        std::string("rvalue")
    );

    EXPECT_EQ(pointer->text, "rvalue");
    EXPECT_TRUE(pointer->received_rvalue);
}


// ============================================================
// Array unique_ptr constructors and observers
// ============================================================

TEST(UniquePtrArrayConstructors, DefaultAndNullptrAreEmpty)
{
    my::unique_ptr<int[]> first;
    my::unique_ptr<int[]> second(nullptr);

    EXPECT_EQ(first.get(), nullptr);
    EXPECT_EQ(second.get(), nullptr);

    EXPECT_FALSE(static_cast<bool>(first));
    EXPECT_FALSE(static_cast<bool>(second));
}


TEST(UniquePtrArrayObservers, IndexOperatorReadsAndWritesElements)
{
    my::unique_ptr<int[]> numbers(
        new int[5]{10, 20, 30, 40, 50}
    );

    EXPECT_EQ(numbers[0], 10);
    EXPECT_EQ(numbers[2], 30);
    EXPECT_EQ(numbers[4], 50);

    numbers[2] = 100;

    EXPECT_EQ(numbers[2], 100);
}


// ============================================================
// Array destructor
// ============================================================

TEST(UniquePtrArrayDestructor, DeletesEveryArrayElement)
{
    Tracked::clear_counters();

    {
        my::unique_ptr<Tracked[]> pointer(
            new Tracked[3]
        );

        EXPECT_EQ(Tracked::alive, 3);
        EXPECT_EQ(Tracked::constructed, 3);
    }

    EXPECT_EQ(Tracked::alive, 0);
    EXPECT_EQ(Tracked::destroyed, 3);
}


// ============================================================
// Array custom deleter
// ============================================================

TEST(UniquePtrArrayDeleter, UsesCustomArrayDeleter)
{
    std::vector<int> log;

    {
        my::unique_ptr<int[], TaggedArrayDeleter> pointer(
            new int[3]{1, 2, 3},
            TaggedArrayDeleter{15, &log}
        );

        EXPECT_EQ(pointer[0], 1);
        EXPECT_EQ(pointer[2], 3);
        EXPECT_EQ(pointer.get_deleter().id, 15);
    }

    ASSERT_EQ(log.size(), 1U);
    EXPECT_EQ(log[0], 15);
}


// ============================================================
// Array move operations
// ============================================================

TEST(UniquePtrArrayMoveConstructor, TransfersArrayOwnership)
{
    my::unique_ptr<int[]> source(
        new int[3]{10, 20, 30}
    );

    int* raw_pointer = source.get();

    my::unique_ptr<int[]> destination(
        std::move(source)
    );

    EXPECT_EQ(source.get(), nullptr);
    EXPECT_EQ(destination.get(), raw_pointer);

    EXPECT_EQ(destination[0], 10);
    EXPECT_EQ(destination[1], 20);
    EXPECT_EQ(destination[2], 30);
}


TEST(UniquePtrArrayMoveAssignment, TransfersArrayOwnership)
{
    my::unique_ptr<int[]> source(
        new int[3]{10, 20, 30}
    );

    my::unique_ptr<int[]> destination(
        new int[2]{1, 2}
    );

    destination = std::move(source);

    EXPECT_EQ(source.get(), nullptr);

    EXPECT_EQ(destination[0], 10);
    EXPECT_EQ(destination[1], 20);
    EXPECT_EQ(destination[2], 30);
}


TEST(UniquePtrArrayMoveConstructor, ConvertsToConstElementArray)
{
    my::unique_ptr<int[]> source(
        new int[3]{10, 20, 30}
    );

    my::unique_ptr<const int[]> destination(
        std::move(source)
    );

    EXPECT_EQ(source.get(), nullptr);

    EXPECT_EQ(destination[0], 10);
    EXPECT_EQ(destination[1], 20);
    EXPECT_EQ(destination[2], 30);
}


// ============================================================
// Array release and reset
// ============================================================

TEST(UniquePtrArrayRelease, ReturnsArrayWithoutDeletingIt)
{
    int* raw_pointer = nullptr;

    {
        my::unique_ptr<int[]> pointer(
            new int[3]{10, 20, 30}
        );

        raw_pointer = pointer.release();

        EXPECT_EQ(pointer.get(), nullptr);

        ASSERT_NE(raw_pointer, nullptr);
        EXPECT_EQ(raw_pointer[0], 10);
        EXPECT_EQ(raw_pointer[2], 30);
    }

    delete[] raw_pointer;
}


TEST(UniquePtrArrayReset, ReplacesOwnedArray)
{
    my::unique_ptr<int[]> pointer(
        new int[2]{1, 2}
    );

    pointer.reset(
        new int[3]{10, 20, 30}
    );

    EXPECT_EQ(pointer[0], 10);
    EXPECT_EQ(pointer[1], 20);
    EXPECT_EQ(pointer[2], 30);

    pointer.reset();

    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_FALSE(static_cast<bool>(pointer));
}


// ============================================================
// Array swap
// ============================================================

TEST(UniquePtrArraySwap, ExchangesArrays)
{
    my::unique_ptr<int[]> first(
        new int[2]{1, 2}
    );

    my::unique_ptr<int[]> second(
        new int[3]{10, 20, 30}
    );

    first.swap(second);

    EXPECT_EQ(first[0], 10);
    EXPECT_EQ(first[2], 30);

    EXPECT_EQ(second[0], 1);
    EXPECT_EQ(second[1], 2);
}


// ============================================================
// make_unique for arrays
// ============================================================

TEST(MakeUniqueArray, CreatesValueInitializedArray)
{
    auto numbers = my::make_unique<int[]>(5);

    ASSERT_NE(numbers.get(), nullptr);

    for (std::size_t index = 0; index < 5; ++index) {
        EXPECT_EQ(numbers[index], 0);
    }
}


TEST(MakeUniqueArray, ElementsCanBeModified)
{
    auto numbers = my::make_unique<int[]>(3);

    numbers[0] = 10;
    numbers[1] = 20;
    numbers[2] = 30;

    EXPECT_EQ(numbers[0], 10);
    EXPECT_EQ(numbers[1], 20);
    EXPECT_EQ(numbers[2], 30);
}


// ============================================================
// Google Test main
// ============================================================

int
main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}
