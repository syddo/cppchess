#pragma once

#include <bit>
#include <cstdint>

#include "types.hpp"

namespace chess {

// Bitboard: bit N corresponds to square N (a1 = bit 0, h8 = bit 63).
using Bitboard = std::uint64_t;

[[nodiscard]] constexpr Bitboard bit(Square sq) noexcept {
  return Bitboard{1} << sq;
}

// Precondition: bb != 0.
[[nodiscard]] constexpr Square lsb(Bitboard bb) noexcept {
  return static_cast<Square>(std::countr_zero(bb));
}

// Clears the least-significant set bit of bb and returns the square it was on.
// Precondition: bb != 0.
[[nodiscard]] constexpr Square popLsb(Bitboard &bb) noexcept {
  const Square sq = lsb(bb);
  bb &= bb - Bitboard{1};
  return sq;
}

[[nodiscard]] constexpr std::uint32_t popcount(Bitboard bb) noexcept {
  return static_cast<std::uint32_t>(std::popcount(bb));
}

}  // namespace chess
