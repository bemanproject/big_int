// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// SPDX-License-Identifier: BSL-1.0

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <beman/big_int/detail/limb_transformer.hpp>
#include <gtest/gtest.h>

namespace {

using BEMAN_BIG_INT_NAMESPACE::uint_multiprecision_t;
using BEMAN_BIG_INT_NAMESPACE::detail::limb_transformer;
using BEMAN_BIG_INT_NAMESPACE::detail::width_v;

template <class Limb, std::size_t N>
auto transform(const std::array<Limb, N>& input) -> std::vector<uint_multiprecision_t> {
    std::vector<uint_multiprecision_t>     output;
    auto                                   emit = [&output](uint_multiprecision_t limb) { output.push_back(limb); };
    limb_transformer<Limb, decltype(emit)> transformer{emit};
    for (const auto limb : input) {
        transformer.push_limb(limb);
    }
    transformer.flush();
    return output;
}

TEST(LimbTransformer, PassesThroughExactLimbs) {
    const std::array<uint_multiprecision_t, 2> input{0x1234U, 0x5678U};
    const std::vector<uint_multiprecision_t>   expected{0x1234U, 0x5678U};
    EXPECT_EQ(transform(input), expected);
}

TEST(LimbTransformer, PacksNarrowLimbs) {
    const std::array<std::uint8_t, 10> input{1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U, 9U, 10U};
    const auto                         output = transform(input);
    if constexpr (width_v<uint_multiprecision_t> == 64) {
        const std::vector<uint_multiprecision_t> expected{0x0807060504030201ULL, 0x0000000000000A09ULL};
        EXPECT_EQ(output, expected);
    } else {
        const std::vector<uint_multiprecision_t> expected{0x04030201U, 0x08070605U, 0x00000A09U};
        EXPECT_EQ(output, expected);
    }
}

#if BEMAN_BIG_INT_BITINT_MAXWIDTH >= 3
TEST(LimbTransformer, TransformsThreeBitLimbs) {
    const std::array<::bit_uint<3>, 5>       input{1U, 2U, 3U, 4U, 5U};
    const std::vector<uint_multiprecision_t> expected{0x58D1U};
    EXPECT_EQ(transform(input), expected);
}
#endif

#if BEMAN_BIG_INT_BITINT_MAXWIDTH >= 24
TEST(LimbTransformer, TransformsTwentyFourBitLimbs) {
    const std::array<::bit_uint<24>, 2> input{0x123456U, 0xABCDEFU};
    const auto                          output = transform(input);
    if constexpr (width_v<uint_multiprecision_t> == 64) {
        const std::vector<uint_multiprecision_t> expected{0xABCDEF123456ULL};
        EXPECT_EQ(output, expected);
    } else {
        const std::vector<uint_multiprecision_t> expected{0xEF123456U, 0xABCDU};
        EXPECT_EQ(output, expected);
    }
}
#endif

#if BEMAN_BIG_INT_BITINT_MAXWIDTH >= 65
TEST(LimbTransformer, TransformsSixtyFiveBitLimbs) {
    using source_limb = ::bit_uint<65>;
    const std::array<source_limb, 2> input{(source_limb{1U} << 64U) | source_limb{3U},
                                           (source_limb{1U} << 64U) | source_limb{5U}};
    const auto                       output = transform(input);
    if constexpr (width_v<uint_multiprecision_t> == 64) {
        const std::vector<uint_multiprecision_t> expected{3U, 11U, 2U};
        EXPECT_EQ(output, expected);
    } else {
        const std::vector<uint_multiprecision_t> expected{3U, 0U, 11U, 0U, 2U};
        EXPECT_EQ(output, expected);
    }
}
#endif

#if BEMAN_BIG_INT_BITINT_MAXWIDTH >= 128
TEST(LimbTransformer, TransformsExactMultipleBitIntLimbs) {
    using source_limb = ::bit_uint<128>;
    const std::array<source_limb, 2> input{source_limb{1U}, (source_limb{1U} << 64U) | source_limb{2U}};
    const auto                       output = transform(input);
    if constexpr (width_v<uint_multiprecision_t> == 64) {
        const std::vector<uint_multiprecision_t> expected{1U, 0U, 2U, 1U};
        EXPECT_EQ(output, expected);
    } else {
        const std::vector<uint_multiprecision_t> expected{1U, 0U, 0U, 0U, 2U, 0U, 0U, 1U};
        EXPECT_EQ(output, expected);
    }
}
#endif

} // namespace
