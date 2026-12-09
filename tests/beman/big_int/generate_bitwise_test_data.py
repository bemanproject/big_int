#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# SPDX-License-Identifier: BSL-1.0
#
# Generates test vectors for bitwise AND, OR, and XOR operations on big_int.
# Each test case uses Python's arbitrary-precision integers as the reference
# implementation, which already models two's complement bitwise semantics.
#
# Usage: python3 generate_bitwise_test_data.py

import random

LIMB_BITS = 64
LIMB_MAX = (1 << LIMB_BITS) - 1
SIGNED_LITERAL_MAX = (1 << 63) - 1
SIGNED_LITERAL_MIN = -(1 << 63)


def is_single_limb_case(*values: int) -> bool:
    return all(abs(value) <= LIMB_MAX for value in values)


def integer_literal(value: int, operand: bool = False) -> str | None:
    """Return a native C++ integer literal when value fits, otherwise None."""
    if value < 0:
        if value < SIGNED_LITERAL_MIN:
            return None
        if value == SIGNED_LITERAL_MIN:
            return "(-9223372036854775807LL - 1LL)"
        if value < -(1 << 31):
            return f"{value}LL"
        return str(value)
    if value > LIMB_MAX:
        return None
    if operand:
        if value <= (1 << 32) - 1:
            return f"{value}u"
        return f"{value}ULL"
    if value <= SIGNED_LITERAL_MAX:
        return str(value)
    return f"{value}ULL"


def big_int_literal(value: int) -> str:
    """Format a value as a native integer literal or a big_int _n literal."""
    literal = integer_literal(value)
    if literal is not None:
        return literal
    digits = f"{abs(value):X}"
    groups = [digits[max(0, end - 4) : end] for end in range(len(digits), 0, -4)]
    literal = "0x" + "'".join(reversed(groups)) + "_n"
    return f"-{literal}" if value < 0 else literal


def integer_operand(varname: str, value: int) -> str | None:
    """Return the name of a built-in operand when its value is representable."""
    return (
        f"{varname}_int" if integer_literal(value, operand=True) is not None else None
    )


def make_big_int(
    varname: str, value: int, compact: bool = False, operand: bool = False
) -> list[str]:
    """Emit C++ lines that construct a signed big_int from a Python int."""
    if compact:
        literal = (
            integer_literal(value, operand=True) if operand else integer_literal(value)
        )
        if literal is not None:
            if operand:
                return [
                    f"    constexpr auto {varname}_int = {literal};",
                    f"    const big_int {varname} = {varname}_int;",
                ]
            return [f"    const big_int {varname} = {literal};"]
        return [f"    const big_int {varname} = {big_int_literal(value)};"]

    return [f"    const big_int {varname} = {big_int_literal(value)};"]


def binary_expectations(
    op: str, expected: str, a_int: str | None, b_int: str | None
) -> list[str]:
    """Emit big_int/built-in operand combinations for one binary bitwise op."""
    operands = [("a", "b"), ("b", "a")]
    if b_int is not None:
        operands.insert(1, ("a", b_int))
        operands.append((b_int, "a"))
    if a_int is not None:
        operands.insert(2 if b_int is not None else 1, (a_int, "b"))
        operands.insert(-1, ("b", a_int))

    lines = []
    for lhs, rhs in operands:
        lines.append(f"    EXPECT_EQ({lhs} {op} {rhs}, {expected});")
    return lines


def generate_case(suite: str, name: str, a: int, b: int) -> str:
    """Generate a single GTest TEST() covering AND, OR, and XOR for (a, b)."""
    and_result = a & b
    or_result = a | b
    xor_result = a ^ b
    compact = is_single_limb_case(a, b)
    a_int = integer_operand("a", a) if compact else None
    b_int = integer_operand("b", b) if compact else None

    lines = [f"TEST({suite}, {name}) {{"]
    lines += make_big_int("a", a, compact, operand=True)
    lines += make_big_int("b", b, compact, operand=True)
    lines += make_big_int("expected_and", and_result, compact)
    lines += make_big_int("expected_or", or_result, compact)
    lines += make_big_int("expected_xor", xor_result, compact)
    lines.append("")
    if compact:
        lines += binary_expectations("&", "expected_and", a_int, b_int)
        lines += binary_expectations("|", "expected_or", a_int, b_int)
        lines += binary_expectations("^", "expected_xor", a_int, b_int)
    else:
        lines += [
            "    EXPECT_EQ(a & b, expected_and);",
            "    EXPECT_EQ(b & a, expected_and);",
            "    EXPECT_EQ(a | b, expected_or);",
            "    EXPECT_EQ(b | a, expected_or);",
            "    EXPECT_EQ(a ^ b, expected_xor);",
            "    EXPECT_EQ(b ^ a, expected_xor);",
        ]
    lines.append("}")
    return "\n".join(lines)


def generate_compound_case(suite: str, name: str, a: int, b: int) -> str:
    """Generate a TEST() verifying that op= matches the free operator."""
    compact = is_single_limb_case(a, b)
    a_int = integer_operand("a", a) if compact else None
    b_int = integer_operand("b", b) if compact else None
    lines = [f"TEST({suite}, {name}) {{"]
    lines += make_big_int("a", a, compact, operand=True)
    lines += make_big_int("b", b, compact, operand=True)
    lines.append("")
    if compact:
        for op, assignment in [("&", "&="), ("|", "|="), ("^", "^=")]:
            lines.append(
                f"    {{ big_int x = a; x {assignment} b; EXPECT_EQ(x, a {op} b); }}"
            )
            lines.append(
                f"    {{ big_int x = b; x {assignment} a; EXPECT_EQ(x, b {op} a); }}"
            )
            if b_int is not None:
                lines.append(
                    f"    {{ big_int x = a; x {assignment} {b_int}; EXPECT_EQ(x, a {op} {b_int}); }}"
                )
            if a_int is not None:
                lines.append(
                    f"    {{ big_int x = b; x {assignment} {a_int}; EXPECT_EQ(x, b {op} {a_int}); }}"
                )
    else:
        lines += [
            "    { big_int x = a; x &= b; EXPECT_EQ(x, a & b); }",
            "    { big_int x = b; x &= a; EXPECT_EQ(x, b & a);",
            "    }",
            "    { big_int x = a; x |= b; EXPECT_EQ(x, a | b); }",
            "    { big_int x = b; x |= a; EXPECT_EQ(x, b | a);",
            "    }",
            "    { big_int x = a; x ^= b; EXPECT_EQ(x, a ^ b); }",
            "    { big_int x = b; x ^= a; EXPECT_EQ(x, b ^ a);",
            "    }",
        ]
    lines.append("}")
    return "\n".join(lines)


def generate_self_assign_case(suite: str, name: str, a: int) -> str:
    """Generate a TEST() for self-compound-assignment (x op= x)."""
    compact = is_single_limb_case(a)
    a_int = integer_operand("a", a) if compact else None
    lines = [f"TEST({suite}, {name}) {{"]
    lines += make_big_int("a", a, compact, operand=True)
    lines += [
        "",
        "    { big_int x = a; x &= x; EXPECT_EQ(x, a & a); }",
        "    { big_int x = a; x |= x; EXPECT_EQ(x, a | a); }",
        "    { big_int x = a; x ^= x; EXPECT_EQ(x, a ^ a); }  // must be zero",
    ]
    if a_int is not None:
        lines += [
            f"    {{ big_int x = a; x &= {a_int}; EXPECT_EQ(x, a & {a_int}); EXPECT_EQ({a_int} & a, a & {a_int}); }}",
            f"    {{ big_int x = a; x |= {a_int}; EXPECT_EQ(x, a | {a_int}); EXPECT_EQ({a_int} | a, a | {a_int}); }}",
            f"    {{ big_int x = a; x ^= {a_int}; EXPECT_EQ(x, a ^ {a_int}); EXPECT_EQ({a_int} ^ a, a ^ {a_int}); }}",
        ]
    lines.append("}")
    return "\n".join(lines)


def random_n_limb(n: int, rng: random.Random) -> int:
    """Generate a random positive integer with exactly n limbs (top limb nonzero)."""
    value = 0
    for i in range(n - 1):
        value |= rng.getrandbits(LIMB_BITS) << (i * LIMB_BITS)
    top = rng.randint(1, LIMB_MAX)
    value |= top << ((n - 1) * LIMB_BITS)
    return value


def main():
    rng = random.Random(42)
    cases = []

    cases.append(generate_case("BitwiseSingleLimb", "PosPos", 5, 3))
    cases.append(generate_case("BitwiseSingleLimb", "PosNeg", 5, -3))
    cases.append(generate_case("BitwiseSingleLimb", "NegPos", -5, 3))
    cases.append(generate_case("BitwiseSingleLimb", "NegNeg", -5, -3))

    cases.append(generate_case("BitwiseSingleLimb", "PosAndMinusOne", 42, -1))
    cases.append(generate_case("BitwiseSingleLimb", "NegAndMinusOne", -42, -1))
    cases.append(generate_case("BitwiseSingleLimb", "PosOrMinusOne", 42, -1))
    cases.append(generate_case("BitwiseSingleLimb", "PosXorMinusOne", 42, -1))

    cases.append(generate_case("BitwiseSingleLimb", "PosAndZero", 99, 0))
    cases.append(generate_case("BitwiseSingleLimb", "NegAndZero", -99, 0))
    cases.append(generate_case("BitwiseSingleLimb", "PosOrZero", 99, 0))
    cases.append(generate_case("BitwiseSingleLimb", "PosXorZero", 99, 0))

    for x in [7, -7]:
        sign = "Pos" if x > 0 else "Neg"
        cases.append(generate_case("BitwiseSingleLimb", f"{sign}SelfAnd", x, x))
        cases.append(generate_case("BitwiseSingleLimb", f"{sign}SelfOr", x, x))
        cases.append(generate_case("BitwiseSingleLimb", f"{sign}SelfXor", x, x))
        cases.append(generate_case("BitwiseSingleLimb", f"{sign}ComplementAnd", x, ~x))
        cases.append(generate_case("BitwiseSingleLimb", f"{sign}ComplementOr", x, ~x))
        cases.append(generate_case("BitwiseSingleLimb", f"{sign}ComplementXor", x, ~x))

    cases.append(
        generate_case("BitwiseSingleLimb", "MaxUint64PosPos", LIMB_MAX, LIMB_MAX)
    )
    cases.append(
        generate_case("BitwiseSingleLimb", "MaxUint64PosNeg", LIMB_MAX, -LIMB_MAX)
    )
    cases.append(
        generate_case("BitwiseSingleLimb", "MaxUint64NegNeg", -LIMB_MAX, -LIMB_MAX)
    )

    # Carry in two's complement conversion crosses the limb boundary when the
    # magnitude is a power of two times the limb size, e.g. 2^64.
    # For -2^64: magnitude = [0, 1], two's complement = ~[0,1] + 1 = [0,0xFFFF...FFF] + 1
    # which carries into the second limb.
    base = 1 << LIMB_BITS  # exactly 2 limbs: [0, 1]

    cases.append(generate_case("BitwiseTwoLimb", "PowerOfLimbNegNeg", -base, -base))
    cases.append(generate_case("BitwiseTwoLimb", "PowerOfLimbNegPos", -base, base))
    cases.append(generate_case("BitwiseTwoLimb", "PowerOfLimbPosNeg", base, -base))
    cases.append(
        generate_case(
            "BitwiseTwoLimb", "PowerOfLimbMinus1Neg", -(base - 1), -(base - 1)
        )
    )

    # Random two-limb values, all sign combos
    for i in range(3):
        a_mag = random_n_limb(2, rng)
        b_mag = random_n_limb(2, rng)
        for signs, label in [
            ((1, 1), "PP"),
            ((1, -1), "PN"),
            ((-1, 1), "NP"),
            ((-1, -1), "NN"),
        ]:
            a = signs[0] * a_mag
            b = signs[1] * b_mag
            cases.append(generate_case("BitwiseTwoLimb", f"Random{i}_{label}", a, b))
    # One operand is longer than the other. Exercises the extension paths where
    # i >= lhs.size() or i >= rhs.size() in make_bitwise_of_limbs.
    a_long = random_n_limb(4, rng)
    b_short = random_n_limb(2, rng)
    for signs, label in [
        ((1, 1), "PP"),
        ((1, -1), "PN"),
        ((-1, 1), "NP"),
        ((-1, -1), "NN"),
    ]:
        a = signs[0] * a_long
        b = signs[1] * b_short
        cases.append(generate_case("BitwiseUnequalLength", f"4x2_{label}", a, b))

    a_long = random_n_limb(5, rng)
    b_short = random_n_limb(1, rng)
    for signs, label in [
        ((1, 1), "PP"),
        ((1, -1), "PN"),
        ((-1, 1), "NP"),
        ((-1, -1), "NN"),
    ]:
        a = signs[0] * a_long
        b = signs[1] * b_short
        cases.append(generate_case("BitwiseUnequalLength", f"5x1_{label}", a, b))

    # Multi-limb large random cases
    for i in range(3):
        n = rng.randint(3, 6)
        a_mag = random_n_limb(n, rng)
        b_mag = random_n_limb(n, rng)
        for signs, label in [
            ((1, 1), "PP"),
            ((1, -1), "PN"),
            ((-1, 1), "NP"),
            ((-1, -1), "NN"),
        ]:
            a = signs[0] * a_mag
            b = signs[1] * b_mag
            cases.append(generate_case("BitwiseMultiLimb", f"Random{i}_{label}", a, b))

    def de_morgan_case(suite: str, name: str, a: int, b: int) -> str:
        nand = ~(a & b)
        nor = ~(a | b)
        compact = is_single_limb_case(a, b)
        a_int = integer_operand("a", a) if compact else None
        b_int = integer_operand("b", b) if compact else None
        lines = [f"TEST({suite}, {name}) {{"]
        lines += make_big_int("a", a, compact, operand=True)
        lines += make_big_int("b", b, compact, operand=True)
        lines += make_big_int("expected_nand", nand, compact)
        lines += make_big_int("expected_nor", nor, compact)
        lines += [
            "",
            "    // De Morgan: ~(a & b) == ~a | ~b",
            "    EXPECT_EQ(~(a & b), expected_nand);",
            "    EXPECT_EQ(~a | ~b,  expected_nand);",
            "    // De Morgan: ~(a | b) == ~a & ~b",
            "    EXPECT_EQ(~(a | b), expected_nor);",
            "    EXPECT_EQ(~a & ~b,  expected_nor);",
        ]
        if compact:
            mixed_operands = []
            if b_int is not None:
                mixed_operands.extend([("a", b_int), (b_int, "a")])
            if a_int is not None:
                mixed_operands.extend([(a_int, "b"), ("b", a_int)])
            for lhs, rhs in mixed_operands:
                lines.append(f"    EXPECT_EQ(~({lhs} & {rhs}), expected_nand);")
                lines.append(f"    EXPECT_EQ(~({lhs} | {rhs}), expected_nor);")
        lines.append("}")
        return "\n".join(lines)

    for i, (a, b) in enumerate(
        [
            (42, 13),
            (-42, 13),
            (42, -13),
            (-42, -13),
            (random_n_limb(3, rng), random_n_limb(3, rng)),
            (-random_n_limb(3, rng), random_n_limb(2, rng)),
        ]
    ):
        cases.append(de_morgan_case("BitwiseDeMorgan", f"Case{i}", a, b))

    compound_inputs = [
        (5, 3),
        (5, -3),
        (-5, 3),
        (-5, -3),
        (42, -1),
        (-42, -1),
        (0, -1),
        (LIMB_MAX, -LIMB_MAX),
        (-LIMB_MAX, -LIMB_MAX),
        (1 << LIMB_BITS, -(1 << LIMB_BITS)),
        (random_n_limb(2, rng), random_n_limb(2, rng)),
        (-random_n_limb(2, rng), random_n_limb(2, rng)),
        (random_n_limb(4, rng), random_n_limb(2, rng)),
        (-random_n_limb(4, rng), -random_n_limb(3, rng)),
    ]
    for i, (a, b) in enumerate(compound_inputs):
        cases.append(generate_compound_case("BitwiseCompoundAssign", f"Case{i}", a, b))

    self_assign_inputs = [
        0,
        1,
        -1,
        7,
        -7,
        42,
        -42,
        LIMB_MAX,
        -LIMB_MAX,
        1 << LIMB_BITS,
        -(1 << LIMB_BITS),
        random_n_limb(2, rng),
        -random_n_limb(2, rng),
        random_n_limb(4, rng),
        -random_n_limb(4, rng),
    ]
    for i, a in enumerate(self_assign_inputs):
        cases.append(generate_self_assign_case("BitwiseSelfAssign", f"Case{i}", a))
    # Edge cases.
    cases.append(generate_case("BitwiseEdgeCases", "ZeroAndMinusOne", 0, -1))
    cases.append(generate_case("BitwiseEdgeCases", "MinusOneAndMinusOne", -1, -1))
    cases.append(
        generate_case("BitwiseEdgeCases", "MaxUint64XorMinusOne", LIMB_MAX, -1)
    )
    cases.append(generate_case("BitwiseEdgeCases", "ZeroOrMinusOne", 0, -1))
    cases.append(generate_case("BitwiseEdgeCases", "ZeroXorMinusOne", 0, -1))
    cases.append(generate_case("BitwiseEdgeCases", "MinusOneXorMinusOne", -1, -1))
    cases.append(generate_case("BitwiseEdgeCases", "MinusOneOrMinusOne", -1, -1))

    print("// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception")
    print("// SPDX-License-Identifier: BSL-1.0")
    print("//")
    print("// Auto-generated by generate_bitwise_test_data.py - do not edit manually.")
    print()
    print("#include <gtest/gtest.h>")
    print()
    print("#include <beman/big_int.hpp>")
    print()
    print("using BEMAN_BIG_INT_NAMESPACE::big_int;")
    print("using namespace BEMAN_BIG_INT_NAMESPACE::literals;")
    print()
    for case in cases:
        print(case)
        print()


if __name__ == "__main__":
    main()
