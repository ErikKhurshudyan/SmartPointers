#include "headers/shared_ptr.hpp"
#include "headers/weak_ptr.hpp"

#include <gtest/gtest.h>

#include <utility>


class TrackedObject {
public:
    static inline int alive_count = 0;
    static inline int destroyed_count = 0;

    explicit TrackedObject(int value = 0)
        : value_(value)
    {
        ++alive_count;
    }

    ~TrackedObject()
    {
        --alive_count;
        ++destroyed_count;
    }

    [[nodiscard]]
    int value() const noexcept
    {
        return value_;
    }

    void setValue(int value) noexcept
    {
        value_ = value;
    }

    static void resetCounters() noexcept
    {
        alive_count = 0;
        destroyed_count = 0;
    }

private:
    int value_;
};


class Base {
public:
    virtual ~Base() = default;

    [[nodiscard]]
    virtual int type() const noexcept
    {
        return 1;
    }
};


class Derived final : public Base {
public:
    [[nodiscard]]
    int type() const noexcept override
    {
        return 2;
    }
};


struct Pair {
    int first = 10;
    int second = 20;
};


class SharedPtrTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        TrackedObject::resetCounters();
    }
};


// ======================================================
// SharedPtr
// ======================================================

TEST_F(SharedPtrTest, DefaultConstructorCreatesEmptyPointer)
{
    SharedPtr<TrackedObject> pointer;

    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_FALSE(pointer);
    EXPECT_EQ(pointer.use_count(), 0U);
    EXPECT_FALSE(pointer.unique());
}


TEST_F(SharedPtrTest, RawPointerConstructorOwnsObject)
{
    {
        SharedPtr<TrackedObject> pointer(
            new TrackedObject(42)
        );

        EXPECT_TRUE(pointer);
        EXPECT_NE(pointer.get(), nullptr);
        EXPECT_EQ(pointer.use_count(), 1U);
        EXPECT_TRUE(pointer.unique());

        EXPECT_EQ(pointer->value(), 42);
        EXPECT_EQ((*pointer).value(), 42);

        EXPECT_EQ(TrackedObject::alive_count, 1);
        EXPECT_EQ(TrackedObject::destroyed_count, 0);
    }

    EXPECT_EQ(TrackedObject::alive_count, 0);
    EXPECT_EQ(TrackedObject::destroyed_count, 1);
}


TEST_F(SharedPtrTest, CopyConstructorIncreasesUseCount)
{
    SharedPtr<TrackedObject> first(
        new TrackedObject(10)
    );

    {
        SharedPtr<TrackedObject> second(first);

        EXPECT_EQ(first.get(), second.get());

        EXPECT_EQ(first.use_count(), 2U);
        EXPECT_EQ(second.use_count(), 2U);

        EXPECT_FALSE(first.unique());
        EXPECT_FALSE(second.unique());
    }

    EXPECT_EQ(first.use_count(), 1U);
    EXPECT_TRUE(first.unique());

    EXPECT_EQ(TrackedObject::destroyed_count, 0);
}


TEST_F(SharedPtrTest, MoveConstructorTransfersOwnership)
{
    SharedPtr<TrackedObject> first(
        new TrackedObject(15)
    );

    TrackedObject* raw_pointer = first.get();

    SharedPtr<TrackedObject> second(
        std::move(first)
    );

    EXPECT_FALSE(first);
    EXPECT_EQ(first.get(), nullptr);
    EXPECT_EQ(first.use_count(), 0U);

    EXPECT_TRUE(second);
    EXPECT_EQ(second.get(), raw_pointer);
    EXPECT_EQ(second.use_count(), 1U);
}


TEST_F(SharedPtrTest, CopyAssignmentReleasesOldObject)
{
    SharedPtr<TrackedObject> first(
        new TrackedObject(10)
    );

    SharedPtr<TrackedObject> second(
        new TrackedObject(20)
    );

    EXPECT_EQ(TrackedObject::alive_count, 2);

    second = first;

    EXPECT_EQ(first.get(), second.get());
    EXPECT_EQ(first.use_count(), 2U);
    EXPECT_EQ(second.use_count(), 2U);

    // second-ի նախկին object-ը ոչնչացվել է։
    EXPECT_EQ(TrackedObject::alive_count, 1);
    EXPECT_EQ(TrackedObject::destroyed_count, 1);
}


TEST_F(SharedPtrTest, SelfCopyAssignmentIsSafe)
{
    SharedPtr<TrackedObject> pointer(
        new TrackedObject(100)
    );

    TrackedObject* raw_pointer = pointer.get();

    pointer = pointer;

    EXPECT_EQ(pointer.get(), raw_pointer);
    EXPECT_EQ(pointer.use_count(), 1U);

    EXPECT_EQ(TrackedObject::alive_count, 1);
    EXPECT_EQ(TrackedObject::destroyed_count, 0);
}


TEST_F(SharedPtrTest, MoveAssignmentTransfersOwnership)
{
    SharedPtr<TrackedObject> first(
        new TrackedObject(10)
    );

    SharedPtr<TrackedObject> second(
        new TrackedObject(20)
    );

    TrackedObject* first_pointer = first.get();

    second = std::move(first);

    EXPECT_FALSE(first);
    EXPECT_EQ(first.get(), nullptr);
    EXPECT_EQ(first.use_count(), 0U);

    EXPECT_TRUE(second);
    EXPECT_EQ(second.get(), first_pointer);
    EXPECT_EQ(second.use_count(), 1U);

    // second-ի նախկին object-ը ոչնչացվել է։
    EXPECT_EQ(TrackedObject::alive_count, 1);
    EXPECT_EQ(TrackedObject::destroyed_count, 1);
}


TEST_F(SharedPtrTest, ResetMakesPointerEmpty)
{
    SharedPtr<TrackedObject> pointer(
        new TrackedObject(55)
    );

    pointer.reset();

    EXPECT_FALSE(pointer);
    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_EQ(pointer.use_count(), 0U);

    EXPECT_EQ(TrackedObject::alive_count, 0);
    EXPECT_EQ(TrackedObject::destroyed_count, 1);
}


TEST_F(SharedPtrTest, ResetReplacesManagedObject)
{
    SharedPtr<TrackedObject> pointer(
        new TrackedObject(10)
    );

    pointer.reset(
        new TrackedObject(20)
    );

    EXPECT_TRUE(pointer);
    EXPECT_EQ(pointer->value(), 20);
    EXPECT_EQ(pointer.use_count(), 1U);

    EXPECT_EQ(TrackedObject::alive_count, 1);
    EXPECT_EQ(TrackedObject::destroyed_count, 1);
}


TEST_F(SharedPtrTest, NullptrAssignmentReleasesObject)
{
    SharedPtr<TrackedObject> pointer(
        new TrackedObject(30)
    );

    pointer = nullptr;

    EXPECT_FALSE(pointer);
    EXPECT_EQ(pointer.get(), nullptr);
    EXPECT_EQ(pointer.use_count(), 0U);

    EXPECT_EQ(TrackedObject::alive_count, 0);
    EXPECT_EQ(TrackedObject::destroyed_count, 1);
}


TEST_F(SharedPtrTest, SwapExchangesManagedObjects)
{
    SharedPtr<TrackedObject> first(
        new TrackedObject(10)
    );

    SharedPtr<TrackedObject> second(
        new TrackedObject(20)
    );

    TrackedObject* first_pointer = first.get();
    TrackedObject* second_pointer = second.get();

    first.swap(second);

    EXPECT_EQ(first.get(), second_pointer);
    EXPECT_EQ(second.get(), first_pointer);

    EXPECT_EQ(first->value(), 20);
    EXPECT_EQ(second->value(), 10);
}


TEST_F(SharedPtrTest, FreeSwapWorks)
{
    SharedPtr<TrackedObject> first(
        new TrackedObject(1)
    );

    SharedPtr<TrackedObject> second(
        new TrackedObject(2)
    );

    swap(first, second);

    EXPECT_EQ(first->value(), 2);
    EXPECT_EQ(second->value(), 1);
}


TEST_F(SharedPtrTest, MakeSharedCreatesObject)
{
    auto pointer = makeShared<TrackedObject>(125);

    EXPECT_TRUE(pointer);
    EXPECT_EQ(pointer.use_count(), 1U);
    EXPECT_EQ(pointer->value(), 125);

    EXPECT_EQ(TrackedObject::alive_count, 1);
}


TEST_F(SharedPtrTest, CustomDeleterIsCalled)
{
    bool deleter_called = false;

    {
        SharedPtr<int> pointer(
            new int{77},
            [&deleter_called](int* value) noexcept {
                deleter_called = true;
                delete value;
            }
        );

        EXPECT_FALSE(deleter_called);
        EXPECT_EQ(*pointer, 77);
    }

    EXPECT_TRUE(deleter_called);
}


TEST_F(SharedPtrTest, ConvertingConstructorWorks)
{
    SharedPtr<Derived> derived(
        new Derived()
    );

    SharedPtr<Base> base(derived);

    EXPECT_EQ(derived.use_count(), 2U);
    EXPECT_EQ(base.use_count(), 2U);

    EXPECT_EQ(base->type(), 2);
}


TEST_F(SharedPtrTest, AliasingConstructorSharesOwnership)
{
    auto owner = makeShared<Pair>();

    SharedPtr<int> alias(
        owner,
        &owner->second
    );

    EXPECT_EQ(owner.use_count(), 2U);
    EXPECT_EQ(alias.use_count(), 2U);

    EXPECT_EQ(*alias, 20);

    *alias = 99;

    EXPECT_EQ(owner->second, 99);
}


TEST_F(SharedPtrTest, EmptyPointerEqualsNullptr)
{
    SharedPtr<int> pointer;

    EXPECT_TRUE(pointer == nullptr);
    EXPECT_TRUE(nullptr == pointer);

    EXPECT_FALSE(pointer != nullptr);
    EXPECT_FALSE(nullptr != pointer);
}


// ======================================================
// WeakPtr
// ======================================================

TEST_F(SharedPtrTest, DefaultWeakPointerIsExpired)
{
    WeakPtr<TrackedObject> weak;

    EXPECT_EQ(weak.use_count(), 0U);
    EXPECT_TRUE(weak.expired());

    auto locked = weak.lock();

    EXPECT_FALSE(locked);
    EXPECT_EQ(locked.use_count(), 0U);
}


TEST_F(SharedPtrTest, WeakPointerDoesNotIncreaseStrongCount)
{
    auto shared = makeShared<TrackedObject>(10);

    EXPECT_EQ(shared.use_count(), 1U);

    WeakPtr<TrackedObject> weak(shared);

    EXPECT_EQ(shared.use_count(), 1U);
    EXPECT_EQ(weak.use_count(), 1U);
    EXPECT_FALSE(weak.expired());
}


TEST_F(SharedPtrTest, WeakLockCreatesSharedOwner)
{
    auto shared = makeShared<TrackedObject>(25);

    WeakPtr<TrackedObject> weak(shared);

    {
        auto locked = weak.lock();

        EXPECT_TRUE(locked);
        EXPECT_EQ(locked.get(), shared.get());

        EXPECT_EQ(shared.use_count(), 2U);
        EXPECT_EQ(locked.use_count(), 2U);

        EXPECT_EQ(locked->value(), 25);
    }

    EXPECT_EQ(shared.use_count(), 1U);
}


TEST_F(SharedPtrTest, WeakPointerExpiresAfterLastOwner)
{
    WeakPtr<TrackedObject> weak;

    {
        auto shared = makeShared<TrackedObject>(50);

        weak = shared;

        EXPECT_FALSE(weak.expired());
        EXPECT_EQ(weak.use_count(), 1U);
    }

    EXPECT_TRUE(weak.expired());
    EXPECT_EQ(weak.use_count(), 0U);

    auto locked = weak.lock();

    EXPECT_FALSE(locked);

    EXPECT_EQ(TrackedObject::alive_count, 0);
    EXPECT_EQ(TrackedObject::destroyed_count, 1);
}


TEST_F(SharedPtrTest, WeakCopyDoesNotChangeStrongCount)
{
    auto shared = makeShared<TrackedObject>(60);

    WeakPtr<TrackedObject> first(shared);
    WeakPtr<TrackedObject> second(first);

    EXPECT_EQ(shared.use_count(), 1U);
    EXPECT_EQ(first.use_count(), 1U);
    EXPECT_EQ(second.use_count(), 1U);
}


TEST_F(SharedPtrTest, WeakMoveTransfersReference)
{
    auto shared = makeShared<TrackedObject>(70);

    WeakPtr<TrackedObject> first(shared);

    WeakPtr<TrackedObject> second(
        std::move(first)
    );

    EXPECT_EQ(first.use_count(), 0U);
    EXPECT_TRUE(first.expired());

    EXPECT_EQ(second.use_count(), 1U);
    EXPECT_FALSE(second.expired());

    EXPECT_TRUE(second.lock());
}


TEST_F(SharedPtrTest, WeakResetMakesPointerEmpty)
{
    auto shared = makeShared<TrackedObject>(80);

    WeakPtr<TrackedObject> weak(shared);

    weak.reset();

    EXPECT_TRUE(weak.expired());
    EXPECT_EQ(weak.use_count(), 0U);

    EXPECT_EQ(shared.use_count(), 1U);
}


// ======================================================
// Cyclic reference
// ======================================================

class Node {
public:
    static inline int destroyed_count = 0;

    SharedPtr<Node> next;
    WeakPtr<Node> previous;

    ~Node()
    {
        ++destroyed_count;
    }
};


TEST(WeakPtrCycleTest, WeakPointerBreaksCycle)
{
    Node::destroyed_count = 0;

    {
        auto first = makeShared<Node>();
        auto second = makeShared<Node>();

        first->next = second;
        second->previous = first;

        EXPECT_EQ(first.use_count(), 1U);
        EXPECT_EQ(second.use_count(), 2U);

        EXPECT_FALSE(second->previous.expired());
    }

    EXPECT_EQ(Node::destroyed_count, 2);
}


// ======================================================
// Google Test main
// ======================================================

int
main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}

