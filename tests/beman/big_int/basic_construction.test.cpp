// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// SPDX-License-Identifier: BSL-1.0

#include <array>
#include <cstddef>
#include <iterator>
#include <ranges>

#include <beman/big_int.hpp>
#include <gtest/gtest.h>

#include "testing.hpp"

namespace {

using construction_limb_type = BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t;

struct sized_forward_iterator {
    using value_type        = construction_limb_type;
    using difference_type   = std::ptrdiff_t;
    using iterator_concept  = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;

    const construction_limb_type* current{};

    constexpr auto operator*() const -> const construction_limb_type& { return *current; }
    constexpr auto operator++() -> sized_forward_iterator& {
        ++current;
        return *this;
    }
    constexpr auto operator++(int) -> sized_forward_iterator {
        auto previous = *this;
        ++*this;
        return previous;
    }

    [[maybe_unused]] friend constexpr auto operator==(sized_forward_iterator, sized_forward_iterator)
        -> bool = default;
};

struct sized_forward_sentinel {
    const construction_limb_type* end{};

    [[maybe_unused]] friend constexpr auto operator==(sized_forward_iterator iterator, sized_forward_sentinel sentinel)
        -> bool {
        return iterator.current == sentinel.end;
    }
    [[maybe_unused]] friend constexpr auto operator==(sized_forward_sentinel sentinel, sized_forward_iterator iterator)
        -> bool {
        return iterator == sentinel;
    }
    [[maybe_unused]] friend constexpr auto operator-(sized_forward_sentinel sentinel, sized_forward_iterator iterator)
        -> std::ptrdiff_t {
        return sentinel.end - iterator.current;
    }
    [[maybe_unused]] friend constexpr auto operator-(sized_forward_iterator iterator, sized_forward_sentinel sentinel)
        -> std::ptrdiff_t {
        return iterator.current - sentinel.end;
    }
};

static_assert(std::forward_iterator<sized_forward_iterator>);
static_assert(!std::random_access_iterator<sized_forward_iterator>);
static_assert(std::sized_sentinel_for<sized_forward_sentinel, sized_forward_iterator>);
static_assert(std::ranges::sized_range<std::ranges::subrange<sized_forward_iterator, sized_forward_sentinel>>);

} // namespace

// ----- compile-time tests -----

consteval bool test_default_construction() {
    BEMAN_BIG_INT_NAMESPACE::big_int x;
    return x.size() == 0 && x.representation().size() == 1;
}
static_assert(test_default_construction());

consteval bool test_allocator_construction() {
    std::allocator<BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t> a;
    BEMAN_BIG_INT_NAMESPACE::big_int                               x(a);
    return x.size() == 0 && x.representation().size() == 1;
}
static_assert(test_allocator_construction());

consteval bool test_copy_construction() {
    BEMAN_BIG_INT_NAMESPACE::big_int x;
    BEMAN_BIG_INT_NAMESPACE::big_int y(x);
    return y.size() == 0 && y.representation().size() == 1;
}
static_assert(test_copy_construction());

consteval bool test_move_construction() {
    BEMAN_BIG_INT_NAMESPACE::big_int x;
    BEMAN_BIG_INT_NAMESPACE::big_int y(std::move(x));
    return y.size() == 0 && y.representation().size() == 1;
}
static_assert(test_move_construction());

consteval bool test_integral_construction() {
    BEMAN_BIG_INT_NAMESPACE::big_int x{42U};
    return x.size() == 6 && x.representation()[0] == 42U;
}
static_assert(test_integral_construction());

consteval bool test_integral_construction_with_allocator() {
    std::allocator<BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t> a;
    BEMAN_BIG_INT_NAMESPACE::big_int                               x(42, a);
    return x.size() == 6 && x.representation()[0] == 42U;
}
static_assert(test_integral_construction_with_allocator());

consteval bool test_from_range_construction() {
#ifdef BEMAN_BIG_INT_HAS_CPP_LIB_CONTAINERS_RANGES
    std::array<BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t, 2> limbs{0xDEADBEEFU, 0xCAFEBABEU};
    BEMAN_BIG_INT_NAMESPACE::big_int                              x(std::from_range, limbs);
    return x.representation().size() == 2;
#else
    return true;
#endif
}
static_assert(test_from_range_construction());

consteval bool test_from_sized_forward_iterator_pair_construction() {
    using big_int = BEMAN_BIG_INT_NAMESPACE::big_int;

    const std::array<construction_limb_type, 4> limbs{0x1234U, 0x5678U, 0U, 0U};
    const big_int empty{sized_forward_iterator{limbs.data()}, sized_forward_sentinel{limbs.data()}};
    const big_int x{sized_forward_iterator{limbs.data()}, sized_forward_sentinel{limbs.data() + limbs.size()}};

    return empty.representation().size() == 1 && //
           empty.representation()[0] == 0U &&    //
           x.representation().size() == 2 &&     //
           x.representation()[0] == 0x1234U &&   //
           x.representation()[1] == 0x5678U;
}
static_assert(test_from_sized_forward_iterator_pair_construction());

consteval bool test_from_random_access_iterator_pair_construction() {
    using big_int = BEMAN_BIG_INT_NAMESPACE::big_int;

    const std::array<construction_limb_type, 0> empty_limbs{};
    const big_int                               empty{empty_limbs.begin(), empty_limbs.end()};
    const std::array<construction_limb_type, 4> limbs{0x1234U, 0x5678U, 0U, 0U};
    const big_int                               x{limbs.begin(), limbs.end()};

    return empty.representation().size() == 1 && //
           empty.representation()[0] == 0U &&    //
           x.representation().size() == 2 &&     //
           x.representation()[0] == 0x1234U &&   //
           x.representation()[1] == 0x5678U;
}
static_assert(test_from_random_access_iterator_pair_construction());

// ----- runtime tests -----

TEST(BasicConstruction, DefaultConstruction) {
    BEMAN_BIG_INT_NAMESPACE::big_int x;
    EXPECT_EQ(x.size(), 0U);
    EXPECT_EQ(x.representation().size(), 1U);
}

TEST(BasicConstruction, AllocatorConstruction) {
    std::allocator<BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t> a;
    BEMAN_BIG_INT_NAMESPACE::big_int                               x(a);
    EXPECT_EQ(x.size(), 0U);
    EXPECT_EQ(x.representation().size(), 1U);
}

TEST(BasicConstruction, CopyConstruction) {
    BEMAN_BIG_INT_NAMESPACE::big_int x;
    BEMAN_BIG_INT_NAMESPACE::big_int y(x);
    EXPECT_EQ(y.size(), 0U);
    EXPECT_EQ(y.representation().size(), 1U);
}

TEST(BasicConstruction, MoveConstruction) {
    BEMAN_BIG_INT_NAMESPACE::big_int x;
    BEMAN_BIG_INT_NAMESPACE::big_int y(std::move(x));
    EXPECT_EQ(y.size(), 0U);
    EXPECT_EQ(y.representation().size(), 1U);
}

TEST(BasicConstruction, NonDefaultInplaceBits) {
    BEMAN_BIG_INT_NAMESPACE::basic_big_int<256> x;
    EXPECT_EQ(x.size(), 0U);
    EXPECT_EQ(x.representation().size(), 1U);
}

TEST(BasicConstruction, IntegralConstruction) {
    BEMAN_BIG_INT_NAMESPACE::big_int x(42);
    EXPECT_EQ(x.size(), 6U);
    EXPECT_EQ(x.representation()[0], 42U);
}

TEST(BasicConstruction, IntegralConstructionNegative) {
    BEMAN_BIG_INT_NAMESPACE::big_int x(-1);
    EXPECT_EQ(x.representation()[0], 1U);
}

TEST(BasicConstruction, IntegralConstructionWithAllocator) {
    std::allocator<BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t> a;
    BEMAN_BIG_INT_NAMESPACE::big_int                               x(42, a);
    EXPECT_EQ(x.size(), 6U);
    EXPECT_EQ(x.representation()[0], 42U);
}

TEST(BasicConstruction, FromRangeConstruction) {
#ifdef BEMAN_BIG_INT_HAS_CPP_LIB_CONTAINERS_RANGES
    std::array<BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t, 2> limbs{0xDEADBEEFU, 0xCAFEBABEU};
    BEMAN_BIG_INT_NAMESPACE::big_int                              x(std::from_range, limbs);
    EXPECT_EQ(x.representation().size(), 2U);
    EXPECT_EQ(x.representation()[0], 0xDEADBEEFU);
    EXPECT_EQ(x.representation()[1], 0xCAFEBABEU);
#endif
}

TEST(BasicConstruction, FromRangeConstructionTrimsLeadingZeros) {
#ifdef BEMAN_BIG_INT_HAS_CPP_LIB_CONTAINERS_RANGES
    std::array<BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t, 3> limbs{1U, 0U, 0U};
    BEMAN_BIG_INT_NAMESPACE::big_int                              x(std::from_range, limbs);
    EXPECT_EQ(x.representation().size(), 1U);
#endif
}

TEST(BasicConstruction, FromSizedForwardIteratorPair) {
    const std::array<construction_limb_type, 4> limbs{0x1234U, 0x5678U, 0U, 0U};
    const BEMAN_BIG_INT_NAMESPACE::big_int      empty{sized_forward_iterator{limbs.data()},
                                                 sized_forward_sentinel{limbs.data()}};
    EXPECT_EQ(empty.representation().size(), 1U);
    EXPECT_EQ(empty.representation()[0], 0U);

    const BEMAN_BIG_INT_NAMESPACE::big_int x{sized_forward_iterator{limbs.data()},
                                             sized_forward_sentinel{limbs.data() + limbs.size()}};
    EXPECT_EQ(x.representation().size(), 2U);
    EXPECT_EQ(x.representation()[0], 0x1234U);
    EXPECT_EQ(x.representation()[1], 0x5678U);
}

TEST(BasicConstruction, FromRandomAccessIteratorPair) {
    using limb_type = BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t;
    static_assert(std::random_access_iterator<limb_type*>);

    const std::array<limb_type, 0>         empty_limbs{};
    const BEMAN_BIG_INT_NAMESPACE::big_int empty{empty_limbs.begin(), empty_limbs.end()};
    EXPECT_EQ(empty.representation().size(), 1U);
    EXPECT_EQ(empty.representation()[0], 0U);

    const std::array<limb_type, 4>         limbs{0x1234U, 0x5678U, 0U, 0U};
    const BEMAN_BIG_INT_NAMESPACE::big_int x{limbs.begin(), limbs.end()};
    EXPECT_EQ(x.representation().size(), 2U);
    EXPECT_EQ(x.representation()[0], 0x1234U);
    EXPECT_EQ(x.representation()[1], 0x5678U);
}
