#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace chess {

// Square: 0..63, a1 = 0, b1 = 1, ..., h1 = 7, a2 = 8, ..., h8 = 63.
// Index = rank * 8 + file, where file 0 = 'a' and rank 0 = rank 1.
using Square = std::uint8_t;

inline constexpr Square kFirstSquare = static_cast<Square>(0);
inline constexpr Square kLastSquare = static_cast<Square>(63);
inline constexpr std::uint8_t kNumFiles = 8;
inline constexpr std::uint8_t kNumRanks = 8;

[[nodiscard]] constexpr std::uint8_t fileOf(Square sq) noexcept {
  return static_cast<std::uint8_t>(sq & 7U);
}

[[nodiscard]] constexpr std::uint8_t rankOf(Square sq) noexcept {
  return static_cast<std::uint8_t>(sq >> 3U);
}

// Precondition: file < 8 and rank < 8.
[[nodiscard]] constexpr Square makeSquare(std::uint8_t file, std::uint8_t rank) noexcept {
  return static_cast<Square>((static_cast<std::uint8_t>(rank << 3U)) |
                             static_cast<std::uint8_t>(file & 7U));
}

[[nodiscard]] inline std::string squareName(Square sq) {
  std::string name;
  name.reserve(2);
  name.push_back(static_cast<char>('a' + static_cast<int>(fileOf(sq))));
  name.push_back(static_cast<char>('1' + static_cast<int>(rankOf(sq))));
  return name;
}

// Returns nullopt unless `name` is exactly two characters: file 'a'..'h'
// followed by rank '1'..'8'.
[[nodiscard]] inline std::optional<Square> parseSquare(std::string_view name) {
  if (name.size() != 2) {
    return std::nullopt;
  }
  const char file_char = name[0];
  const char rank_char = name[1];
  if (file_char < 'a' || file_char > 'h' || rank_char < '1' || rank_char > '8') {
    return std::nullopt;
  }
  const std::uint8_t file = static_cast<std::uint8_t>(file_char - 'a');
  const std::uint8_t rank = static_cast<std::uint8_t>(rank_char - '1');
  return makeSquare(file, rank);
}

enum class Color : std::uint8_t { White = 0, Black = 1 };

[[nodiscard]] constexpr Color flip(Color color) noexcept {
  return color == Color::White ? Color::Black : Color::White;
}

enum class PieceType : std::uint8_t {
  Pawn = 0,
  Knight = 1,
  Bishop = 2,
  Rook = 3,
  Queen = 4,
  King = 5,
};

// A piece on a square. The default value (and none()) is "empty": no piece.
struct Piece {
  Color color = Color::White;
  PieceType type = PieceType::Pawn;
  bool empty = true;

  constexpr Piece() = default;
  constexpr Piece(Color piece_color, PieceType piece_type) noexcept
      : color(piece_color), type(piece_type), empty(false) {}

  [[nodiscard]] static constexpr Piece none() noexcept { return Piece{}; }
  [[nodiscard]] static constexpr Piece make(Color piece_color, PieceType piece_type) noexcept {
    return Piece(piece_color, piece_type);
  }

  [[nodiscard]] constexpr bool isEmpty() const noexcept { return empty; }
  constexpr bool operator==(const Piece &) const = default;
};

enum class CastlingRights : std::uint8_t {
  None = 0,
  WK = 1U << 0U,
  WQ = 1U << 1U,
  BK = 1U << 2U,
  BQ = 1U << 3U,
};

[[nodiscard]] constexpr CastlingRights operator|(CastlingRights lhs,
                                                 CastlingRights rhs) noexcept {
  return static_cast<CastlingRights>(static_cast<std::uint8_t>(lhs) |
                                     static_cast<std::uint8_t>(rhs));
}

[[nodiscard]] constexpr CastlingRights operator&(CastlingRights lhs,
                                                 CastlingRights rhs) noexcept {
  return static_cast<CastlingRights>(static_cast<std::uint8_t>(lhs) &
                                     static_cast<std::uint8_t>(rhs));
}

[[nodiscard]] constexpr CastlingRights operator^(CastlingRights lhs,
                                                 CastlingRights rhs) noexcept {
  return static_cast<CastlingRights>(static_cast<std::uint8_t>(lhs) ^
                                     static_cast<std::uint8_t>(rhs));
}

[[nodiscard]] constexpr CastlingRights operator~(CastlingRights rhs) noexcept {
  // Complement within the four defined castling bits.
  return static_cast<CastlingRights>(static_cast<std::uint8_t>(0x0FU ^
                                                                static_cast<std::uint8_t>(rhs)));
}

constexpr CastlingRights &operator|=(CastlingRights &lhs, CastlingRights rhs) noexcept {
  lhs = lhs | rhs;
  return lhs;
}

constexpr CastlingRights &operator&=(CastlingRights &lhs, CastlingRights rhs) noexcept {
  lhs = lhs & rhs;
  return lhs;
}

[[nodiscard]] constexpr bool hasCastling(CastlingRights rights, CastlingRights flag) noexcept {
  return (rights & flag) != CastlingRights::None;
}

}  // namespace chess
