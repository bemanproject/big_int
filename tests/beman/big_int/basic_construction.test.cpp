// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// SPDX-License-Identifier: BSL-1.0

#include <array>
#include <cstddef>
#include <cstdint>
#include <forward_list>
#include <iterator>
#include <ranges>

#include <beman/big_int.hpp>
#include <gtest/gtest.h>

#include "testing.hpp"

namespace {

using BEMAN_BIG_INT_NAMESPACE::basic_big_int;
using BEMAN_BIG_INT_NAMESPACE::big_int;
using BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t;

struct sized_forward_iterator {
    using value_type        = uint_multiprecision_t;
    using difference_type   = std::ptrdiff_t;
    using iterator_concept  = std::forward_iterator_tag;
    using iterator_category = std::forward_iterator_tag;

    const uint_multiprecision_t* current{};

    constexpr auto operator*() const -> const uint_multiprecision_t& { return *current; }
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
    const uint_multiprecision_t* end{};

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
    big_int x;
    return x.size() == 0 && x.representation().size() == 1;
}
static_assert(test_default_construction());

consteval bool test_allocator_construction() {
    std::allocator<uint_multiprecision_t> a;
    big_int                               x(a);
    return x.size() == 0 && x.representation().size() == 1;
}
static_assert(test_allocator_construction());

consteval bool test_copy_construction() {
    big_int x;
    big_int y(x);
    return y.size() == 0 && y.representation().size() == 1;
}
static_assert(test_copy_construction());

consteval bool test_move_construction() {
    big_int x;
    big_int y(std::move(x));
    return y.size() == 0 && y.representation().size() == 1;
}
static_assert(test_move_construction());

consteval bool test_integral_construction() {
    big_int x{42U};
    return x.size() == 6 && x.representation()[0] == 42U;
}
static_assert(test_integral_construction());

consteval bool test_integral_construction_with_allocator() {
    std::allocator<uint_multiprecision_t> a;
    big_int                               x(42, a);
    return x.size() == 6 && x.representation()[0] == 42U;
}
static_assert(test_integral_construction_with_allocator());

consteval bool test_from_range_construction() {
#ifdef BEMAN_BIG_INT_HAS_CPP_LIB_CONTAINERS_RANGES
    std::array<uint_multiprecision_t, 2> limbs{0xDEADBEEFU, 0xCAFEBABEU};
    big_int                              x(std::from_range, limbs);
    return x.representation().size() == 2;
#else
    return true;
#endif
}
static_assert(test_from_range_construction());

consteval bool test_from_sized_forward_iterator_pair_construction() {
    const std::array<uint_multiprecision_t, 4> limbs{0x1234U, 0x5678U, 0U, 0U};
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
    const std::array<uint_multiprecision_t, 0> empty_limbs{};
    const big_int                              empty{empty_limbs.begin(), empty_limbs.end()};
    const std::array<uint_multiprecision_t, 4> limbs{0x1234U, 0x5678U, 0U, 0U};
    const big_int                              x{limbs.begin(), limbs.end()};

    return empty.representation().size() == 1 && //
           empty.representation()[0] == 0U &&    //
           x.representation().size() == 2 &&     //
           x.representation()[0] == 0x1234U &&   //
           x.representation()[1] == 0x5678U;
}
static_assert(test_from_random_access_iterator_pair_construction());

consteval bool test_from_narrow_limb_iterator_pair_construction() {
    const std::array<std::uint8_t, 10> limbs{1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U, 9U, 10U};
    const big_int                      x{limbs.begin(), limbs.end()};
    if constexpr (BEMAN_BIG_INT_NAMESPACE::detail::width_v<uint_multiprecision_t> == 64) {
        return x.representation().size() == 2 &&                 //
               x.representation()[0] == 0x0807060504030201ULL && //
               x.representation()[1] == 0x0000000000000A09ULL;
    } else {
        return x.representation().size() == 3 &&       //
               x.representation()[0] == 0x04030201U && //
               x.representation()[1] == 0x08070605U && //
               x.representation()[2] == 0x00000A09U;
    }
}
static_assert(test_from_narrow_limb_iterator_pair_construction());

consteval bool test_from_short_narrow_limb_iterator_pair_construction() {
    const std::array<std::uint8_t, 4> limbs{1U, 2U, 3U, 4U};
    const big_int                     x{limbs.begin(), limbs.end()};
    return x.representation().size() == 1 && x.representation()[0] == 0x04030201U;
}
static_assert(test_from_short_narrow_limb_iterator_pair_construction());

#if BEMAN_BIG_INT_BITINT_MAXWIDTH >= 70
consteval bool test_from_irregular_width_limb_iterator_pair_construction() {
    using source_limb = ::bit_uint<70>;
    const std::array<source_limb, 2> limbs{(source_limb{0x2AU} << 64U) | source_limb{0x0123456789ABCDEFULL},
                                           (source_limb{0x15U} << 64U) | source_limb{0xFEDCBA9876543210ULL}};
    const big_int                    x{limbs.begin(), limbs.end()};
    const std::array<source_limb, 1> short_limbs{source_limb{1U}};
    const big_int                    short_value{short_limbs.begin(), short_limbs.end()};
    if (short_value.representation().size() != 1 || short_value.representation()[0] != 1U) {
        return false;
    }
    if constexpr (BEMAN_BIG_INT_NAMESPACE::detail::width_v<uint_multiprecision_t> == 64) {
        const auto expected_middle =
            static_cast<uint_multiprecision_t>(limbs[0] >> 64U) | static_cast<uint_multiprecision_t>(limbs[1] << 6U);
        return x.representation().size() == 3 && x.representation()[0] == 0x0123456789ABCDEFULL &&
               x.representation()[1] == expected_middle &&
               x.representation()[2] == static_cast<uint_multiprecision_t>(limbs[1] >> 58U);
    } else {
        return true;
    }
}
static_assert(test_from_irregular_width_limb_iterator_pair_construction());
#endif

// ----- runtime tests -----

TEST(BasicConstruction, DefaultConstruction) {
    big_int x;
    EXPECT_EQ(x.size(), 0U);
    EXPECT_EQ(x.representation().size(), 1U);
}

TEST(BasicConstruction, AllocatorConstruction) {
    std::allocator<uint_multiprecision_t> a;
    big_int                               x(a);
    EXPECT_EQ(x.size(), 0U);
    EXPECT_EQ(x.representation().size(), 1U);
}

TEST(BasicConstruction, CopyConstruction) {
    big_int x;
    big_int y(x);
    EXPECT_EQ(y.size(), 0U);
    EXPECT_EQ(y.representation().size(), 1U);
}

TEST(BasicConstruction, MoveConstruction) {
    big_int x;
    big_int y(std::move(x));
    EXPECT_EQ(y.size(), 0U);
    EXPECT_EQ(y.representation().size(), 1U);
}

TEST(BasicConstruction, NonDefaultInplaceBits) {
    basic_big_int<256> x;
    EXPECT_EQ(x.size(), 0U);
    EXPECT_EQ(x.representation().size(), 1U);
}

TEST(BasicConstruction, IntegralConstruction) {
    big_int x(42);
    EXPECT_EQ(x.size(), 6U);
    EXPECT_EQ(x.representation()[0], 42U);
}

TEST(BasicConstruction, IntegralConstructionNegative) {
    big_int x(-1);
    EXPECT_EQ(x.representation()[0], 1U);
}

TEST(BasicConstruction, IntegralConstructionWithAllocator) {
    std::allocator<uint_multiprecision_t> a;
    big_int                               x(42, a);
    EXPECT_EQ(x.size(), 6U);
    EXPECT_EQ(x.representation()[0], 42U);
}

TEST(BasicConstruction, FromRangeConstruction) {
#ifdef BEMAN_BIG_INT_HAS_CPP_LIB_CONTAINERS_RANGES
    std::array<uint_multiprecision_t, 2> limbs{0xDEADBEEFU, 0xCAFEBABEU};
    big_int                              x(std::from_range, limbs);
    EXPECT_EQ(x.representation().size(), 2U);
    EXPECT_EQ(x.representation()[0], 0xDEADBEEFU);
    EXPECT_EQ(x.representation()[1], 0xCAFEBABEU);
#endif
}

TEST(BasicConstruction, FromRangeConstructionTrimsLeadingZeros) {
#ifdef BEMAN_BIG_INT_HAS_CPP_LIB_CONTAINERS_RANGES
    std::array<uint_multiprecision_t, 3> limbs{1U, 0U, 0U};
    big_int                              x(std::from_range, limbs);
    EXPECT_EQ(x.representation().size(), 1U);
#endif
}

TEST(BasicConstruction, FromRandomAccessIteratorPair) {
    const std::array<uint_multiprecision_t, 0> empty_limbs{};
    const big_int                              empty{empty_limbs.begin(), empty_limbs.end()};
    EXPECT_EQ(empty.representation().size(), 1U);
    EXPECT_EQ(empty.representation()[0], 0U);

    const std::array<uint_multiprecision_t, 4> limbs{0x1234U, 0x5678U, 0U, 0U};
    const big_int                              x{limbs.begin(), limbs.end()};
    EXPECT_EQ(x.representation().size(), 2U);
    EXPECT_EQ(x.representation()[0], 0x1234U);
    EXPECT_EQ(x.representation()[1], 0x5678U);
    EXPECT_EQ(x.representation_capacity(), 2U); // Did not over-allocate
}

TEST(BasicConstruction, FromRandomAccessIteratorPairNarrowLimbs) {
    const std::array<std::uint8_t, 10> limbs{1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U, 9U, 10U};
    const big_int                      x{limbs.begin(), limbs.end()};
    if constexpr (BEMAN_BIG_INT_NAMESPACE::detail::width_v<uint_multiprecision_t> == 64) {
        ASSERT_EQ(x.representation().size(), 2U);
        EXPECT_EQ(x.representation()[0], 0x0807060504030201ULL);
        EXPECT_EQ(x.representation()[1], 0x0000000000000A09ULL);
    } else {
        ASSERT_EQ(x.representation().size(), 3U);
        EXPECT_EQ(x.representation()[0], 0x04030201U);
        EXPECT_EQ(x.representation()[1], 0x08070605U);
        EXPECT_EQ(x.representation()[2], 0x00000A09U);
    }
}

TEST(BasicConstruction, FromRandomAccessIteratorPairWideLimbWithZeroHighChunk) {
#if BEMAN_BIG_INT_BITINT_MAXWIDTH >= 65
    const std::array<::bit_uint<65>, 1> limbs{::bit_uint<65>{3U}};
    const big_int                       x{limbs.begin(), limbs.end()};
    ASSERT_EQ(x.representation().size(), 1U);
    EXPECT_EQ(x.representation()[0], 3U);
#endif
}

TEST(BasicConstruction, FromRandomAccessIteratorPairTwentyFourBitLimbs) {
#if BEMAN_BIG_INT_BITINT_MAXWIDTH >= 24
    const std::array<::bit_uint<24>, 3> limbs{0xFFFFFFU, 0xFFFFFFU, 1U};
    const big_int                       x{limbs.begin(), limbs.end()};
    if constexpr (BEMAN_BIG_INT_NAMESPACE::detail::width_v<uint_multiprecision_t> == 64) {
        ASSERT_EQ(x.representation().size(), 1U);
        EXPECT_EQ(x.representation()[0], 0x1'FFFF'FFFF'FFFFULL);
    } else {
        ASSERT_EQ(x.representation().size(), 2U);
        EXPECT_EQ(x.representation()[0], 0xFFFF'FFFFU);
        EXPECT_EQ(x.representation()[1], 0x1'FFFFU);
    }
#endif
}

TEST(BasicConstruction, FromSizedForwardIteratorPair) {
    const std::array<uint_multiprecision_t, 4> limbs{0x1234U, 0x5678U, 0U, 0U};
    const big_int empty{sized_forward_iterator{limbs.data()}, sized_forward_sentinel{limbs.data()}};
    EXPECT_EQ(empty.representation().size(), 1U);
    EXPECT_EQ(empty.representation()[0], 0U);

    const big_int x{sized_forward_iterator{limbs.data()}, sized_forward_sentinel{limbs.data() + limbs.size()}};
    EXPECT_EQ(x.representation().size(), 2U);
    EXPECT_EQ(x.representation()[0], 0x1234U);
    EXPECT_EQ(x.representation()[1], 0x5678U);
    EXPECT_GE(x.representation_capacity(), 2U);
    EXPECT_LE(x.representation_capacity(), 4U);
}

TEST(BasicConstruction, FromUnsizedInputIteratorPair) {
    std::forward_list<uint_multiprecision_t> empty_limbs;
    const big_int                            empty{empty_limbs.begin(), empty_limbs.end()};
    EXPECT_EQ(empty.representation().size(), 1U);
    EXPECT_EQ(empty.representation()[0], 0U);

    std::forward_list<uint_multiprecision_t> limbs{0x1234U, 0x5678U, 0U, 0U};
    const big_int                            x{limbs.begin(), limbs.end()};
    EXPECT_EQ(x.representation().size(), 2U);
    EXPECT_EQ(x.representation()[0], 0x1234U);
    EXPECT_EQ(x.representation()[1], 0x5678U);
    EXPECT_GE(x.representation_capacity(), 2U);
    EXPECT_LE(x.representation_capacity(), 4U);
}

TEST(BasicConstruction, FromUnsizedInputIteratorPairNarrowLimbs) {
    std::forward_list<std::uint8_t> short_limbs{1U, 2U, 3U, 4U};
    const big_int                   short_value{short_limbs.begin(), short_limbs.end()};
    ASSERT_EQ(short_value.representation().size(), 1U);
    EXPECT_EQ(short_value.representation()[0], 0x04030201U);

    std::forward_list<std::uint8_t> limbs{1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U, 9U, 10U};
    const big_int                   value{limbs.begin(), limbs.end()};
    if constexpr (BEMAN_BIG_INT_NAMESPACE::detail::width_v<uint_multiprecision_t> == 64) {
        ASSERT_EQ(value.representation().size(), 2U);
        EXPECT_EQ(value.representation()[0], 0x0807'0605'0403'0201ULL);
        EXPECT_EQ(value.representation()[1], 0x0000'0000'0000'0A09ULL);
    } else {
        ASSERT_EQ(value.representation().size(), 3U);
        EXPECT_EQ(value.representation()[0], 0x0403'0201U);
        EXPECT_EQ(value.representation()[1], 0x0807'0605U);
        EXPECT_EQ(value.representation()[2], 0x0000'0A09U);
    }
}
