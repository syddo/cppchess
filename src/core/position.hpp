#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "bitboard.hpp"
#include "types.hpp"

namespace chess {

// Board state for M1: piece placement, side to move, castling rights,
// en-passant square and move counters. No move generation or make/unmake
// (those are M2).
//
// Invariant: the mailbox array and the bitboards (12 piece sets, per-color
// occupancy and total occupancy) always describe the same position. All
// mutations go through the private putPiece()/removePiece() helpers.
class Position {
 public:
  static Position startpos();
  // Parses a 4- or 6-field FEN. Returns nullopt (never throws) for any
  // malformed input.
  static std::optional<Position> fromFen(std::string_view fen);
  // Always writes a 6-field FEN.
  [[nodiscard]] std::string toFen() const;

  [[nodiscard]] Piece pieceAt(Square sq) const;
  [[nodiscard]] Bitboard pieces(Color color, PieceType type) const;
  [[nodiscard]] Bitboard occupancy(Color color) const;
  [[nodiscard]] Bitboard occupancy() const;

  [[nodiscard]] Color sideToMove() const;
  [[nodiscard]] CastlingRights castling() const;
  [[nodiscard]] std::optional<Square> enPassant() const;
  [[nodiscard]] int halfmoveClock() const;
  [[nodiscard]] int fullmoveNumber() const;

  // 8 lines, rank 8 at the top, pieces separated by single spaces and
  // '.' for empty squares. Lines are joined by '\n' with no trailing newline.
  [[nodiscard]] std::string ascii() const;

 private:
  Position() = default;

  // The single place where a piece is added to / removed from the
  // mailbox and every derived bitboard.
  void putPiece(Square sq, Piece piece);
  void removePiece(Square sq);

  std::array<std::array<Bitboard, 6>, 2> bitboards_{}; // [color][pieceType]
  std::array<Bitboard, 2> occupancyByColor_{};
  Bitboard occupancyAll_ = Bitboard{0};
  std::array<Piece, 64> mailbox_{}; // Piece{} is empty

  Color sideToMove_ = Color::White;
  CastlingRights castling_ = CastlingRights::None;
  std::optional<Square> enPassant_ = std::nullopt;
  int halfmoveClock_ = 0;
  int fullmoveNumber_ = 1;
};

}  // namespace chess
