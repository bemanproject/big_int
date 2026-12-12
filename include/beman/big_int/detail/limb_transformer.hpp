// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// SPDX-License-Identifier: BSL-1.0

#ifndef BEMAN_BIG_INT_DETAIL_LIMB_TRANSFORMER_HPP
#define BEMAN_BIG_INT_DETAIL_LIMB_TRANSFORMER_HPP

#ifndef BEMAN_BIG_INT_BUILD_MODULE
    #include <algorithm>
    #include <cstddef>
    #include <numeric>
    #include <utility>
#endif

#include <beman/big_int/detail/config.hpp>
#include <beman/big_int/detail/wide_ops.hpp>

BEMAN_BIG_INT_BEGIN_NAMESPACE
namespace detail {

template <unsigned_integer Limb, class F>
class limb_transformer {
  private:
    static constexpr std::size_t source_bits = width_v<Limb>;
    static constexpr std::size_t limb_bits   = width_v<uint_multiprecision_t>;

    [[no_unique_address]] F m_emit;
    uint_multiprecision_t   m_buffer{};
    std::size_t             m_buffered_bits{};

    [[nodiscard]] static constexpr uint_multiprecision_t low_bits_mask(const std::size_t bit_count) {
        if (bit_count == limb_bits) {
            return ~uint_multiprecision_t{};
        }
        return (uint_multiprecision_t{1} << bit_count) - 1;
    }

  public:
    constexpr explicit limb_transformer(F emit) : m_emit{std::move(emit)} {}

    constexpr void push_limb(const Limb input) {
        if constexpr (limb_bits % source_bits == 0) {
            // Common case where the input limbs are narrower
            // and evenly divide uint_multiprecision_t (e.g. uint8_t[] input).
            m_buffer |= static_cast<uint_multiprecision_t>(input) << m_buffered_bits;
            m_buffered_bits += source_bits;
            if (m_buffered_bits == limb_bits) {
                do_flush();
            }
        } else {
            // Worst case with weird limb sizes, e.g. _BitInt(3), _BitInt(65), etc.
            std::size_t input_offset{};
            while (input_offset < source_bits) {
                const auto available_bits = limb_bits - m_buffered_bits;
                const auto remaining_bits = source_bits - input_offset;
                const auto pushed_bits    = std::min(available_bits, remaining_bits);

                auto piece = static_cast<uint_multiprecision_t>(input >> input_offset);
                if (pushed_bits < limb_bits) {
                    piece &= low_bits_mask(pushed_bits);
                }
                m_buffer |= piece << m_buffered_bits;
                m_buffered_bits += pushed_bits;
                input_offset += pushed_bits;

                if (m_buffered_bits == limb_bits) {
                    do_flush();
                }
            }
        }
    }

    constexpr void flush() {
        if (m_buffered_bits != 0) {
            do_flush();
        }
    }

  private:
    constexpr void do_flush() {
        m_emit(m_buffer);
        m_buffer        = 0;
        m_buffered_bits = 0;
    }
};

// Exact matches pass through; exact multiples emit native limbs directly.
template <unsigned_integer Limb, class F>
    requires(width_v<Limb> >= width_v<uint_multiprecision_t> && width_v<Limb> % width_v<uint_multiprecision_t> == 0)
class limb_transformer<Limb, F> {
  private:
    [[no_unique_address]] F m_emit;

  public:
    constexpr explicit limb_transformer(F emit) : m_emit{std::move(emit)} {}

    constexpr void push_limb(const Limb input) {
        if constexpr (width_v<Limb> == width_v<uint_multiprecision_t>) {
            m_emit(static_cast<uint_multiprecision_t>(input));
        } else {
            constexpr std::size_t output_count = width_v<Limb> / width_v<uint_multiprecision_t>;
            for (std::size_t i = 0; i < output_count; ++i) {
                m_emit(static_cast<uint_multiprecision_t>(input >> (i * width_v<uint_multiprecision_t>)));
            }
        }
    }
    constexpr void flush() const noexcept {}
};

// Counts output limbs from source count and widths alone.
template <unsigned_integer Limb>
[[nodiscard]] constexpr std::size_t limb_transformer_output_size(const std::size_t source_count) {
    constexpr std::size_t source_bits       = width_v<Limb>;
    constexpr std::size_t limb_bits         = width_v<uint_multiprecision_t>;
    constexpr std::size_t width_gcd         = std::gcd(source_bits, limb_bits);
    constexpr std::size_t source_group_size = limb_bits / width_gcd;
    constexpr std::size_t output_group_size = source_bits / width_gcd;

    const auto full_groups         = source_count / source_group_size;
    const auto remainder           = source_count % source_group_size;
    const auto partial_output_size = div_to_pos_inf(remainder * output_group_size, source_group_size);
    return full_groups * output_group_size + partial_output_size;
}

// Counts exact output limbs from the top source limb's significant bits,
// avoiding overestimation when its high bits are unused due to zero-trimming
// (e.g. packing 24-bit limbs into 64-bit limbs).
template <unsigned_integer Limb>
[[nodiscard]] constexpr std::size_t limb_transformer_output_size(const std::size_t source_count,
                                                                 const Limb        most_significant_limb) {
    constexpr std::size_t source_bits = width_v<Limb>;
    constexpr std::size_t limb_bits   = width_v<uint_multiprecision_t>;

    const auto most_significant_bits = source_bits - static_cast<std::size_t>(countl_zero(most_significant_limb));
    const auto total_bits            = (source_count - 1) * source_bits + most_significant_bits;
    return div_to_pos_inf(total_bits, limb_bits);
}

} // namespace detail
BEMAN_BIG_INT_END_NAMESPACE

#endif
