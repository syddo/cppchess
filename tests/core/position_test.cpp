#include "position.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "bitboard.hpp"
#include "data/positions.hpp"
#include "types.hpp"

namespace {

using chess::Bitboard;
using chess::CastlingRights;
using chess::Color;
using chess::Piece;
using chess::PieceType;
using chess::Position;
using chess::Square;

constexpr Piece white_piece(PieceType type) { return Piece(Color::White, type); }
constexpr Piece black_piece(PieceType type) { return Piece(Color::Black, type); }

// ---------------------------------------------------------------- types ---

TEST(Types, SquareHelpers) {
  EXPECT_EQ(chess::fileOf(chess::makeSquare(0, 0)), 0);
  EXPECT_EQ(chess::rankOf(chess::makeSquare(0, 0)), 0);
  EXPECT_EQ(chess::makeSquare(4, 3), static_cast<Square>(3 * 8 + 4));
  EXPECT_EQ(chess::makeSquare(0, 0), static_cast<Square>(0));  // a1
  EXPECT_EQ(chess::makeSquare(7, 0), static_cast<Square>(7));  // h1
  EXPECT_EQ(chess::makeSquare(0, 7), static_cast<Square>(56)); // a8
  EXPECT_EQ(chess::makeSquare(7, 7), static_cast<Square>(63)); // h8
  EXPECT_EQ(chess::fileOf(static_cast<Square>(27)), 3);
  EXPECT_EQ(chess::rankOf(static_cast<Square>(27)), 3);
}

TEST(Types, SquareNameAndParseSquare) {
  EXPECT_EQ(chess::squareName(static_cast<Square>(0)), "a1");
  EXPECT_EQ(chess::squareName(static_cast<Square>(4)), "e1");
  EXPECT_EQ(chess::squareName(static_cast<Square>(28)), "e4");
  EXPECT_EQ(chess::squareName(static_cast<Square>(60)), "e8");
  EXPECT_EQ(chess::squareName(static_cast<Square>(63)), "h8");

  EXPECT_EQ(chess::parseSquare("a1"), std::optional<Square>(static_cast<Square>(0)));
  EXPECT_EQ(chess::parseSquare("e4"), std::optional<Square>(static_cast<Square>(28)));
  EXPECT_EQ(chess::parseSquare("h8"), std::optional<Square>(static_cast<Square>(63)));
  EXPECT_EQ(chess::parseSquare(""), std::nullopt);
  EXPECT_EQ(chess::parseSquare("e"), std::nullopt);
  EXPECT_EQ(chess::parseSquare("e44"), std::nullopt);
  EXPECT_EQ(chess::parseSquare("i4"), std::nullopt);
  EXPECT_EQ(chess::parseSquare("a0"), std::nullopt);
  EXPECT_EQ(chess::parseSquare("a9"), std::nullopt);
  EXPECT_EQ(chess::parseSquare("E4"), std::nullopt);
  EXPECT_EQ(chess::parseSquare("4e"), std::nullopt);
}

TEST(Types, FlipColor) {
  EXPECT_EQ(chess::flip(Color::White), Color::Black);
  EXPECT_EQ(chess::flip(Color::Black), Color::White);
  EXPECT_EQ(chess::flip(chess::flip(Color::White)), Color::White);
}

TEST(Types, PieceNoneAndEquality) {
  EXPECT_TRUE(Piece::none().isEmpty());
  EXPECT_TRUE(Piece{}.isEmpty());
  EXPECT_FALSE(white_piece(PieceType::Pawn).isEmpty());
  EXPECT_EQ(white_piece(PieceType::Rook), Piece(Color::White, PieceType::Rook));
  EXPECT_NE(white_piece(PieceType::Rook), black_piece(PieceType::Rook));
  EXPECT_NE(white_piece(PieceType::Rook), white_piece(PieceType::Knight));
  EXPECT_EQ(white_piece(PieceType::Rook).color, Color::White);
  EXPECT_EQ(white_piece(PieceType::Rook).type, PieceType::Rook);
}

TEST(Types, CastlingRightsBitmask) {
  using CR = CastlingRights;
  EXPECT_EQ(CR::None, static_cast<CR>(0));
  EXPECT_EQ(static_cast<std::uint8_t>(CR::WK), static_cast<std::uint8_t>(1));
  EXPECT_EQ(static_cast<std::uint8_t>(CR::WQ), static_cast<std::uint8_t>(2));
  EXPECT_EQ(static_cast<std::uint8_t>(CR::BK), static_cast<std::uint8_t>(4));
  EXPECT_EQ(static_cast<std::uint8_t>(CR::BQ), static_cast<std::uint8_t>(8));

  constexpr CR all = CR::WK | CR::WQ | CR::BK | CR::BQ;
  EXPECT_TRUE((all & CR::WK) != CR::None);
  EXPECT_TRUE((all & CR::BQ) != CR::None);
  EXPECT_TRUE((CR::WK & CR::BQ) == CR::None);
  EXPECT_EQ(CR::WK | CR::WK, CR::WK);
  EXPECT_EQ(all ^ CR::WK, static_cast<CR>(CR::WQ | CR::BK | CR::BQ));
  EXPECT_EQ(~static_cast<CR>(0), all);
}

// ------------------------------------------------------------- bitboard ---

TEST(Bitboard, BitAndPopcount) {
  EXPECT_EQ(chess::bit(static_cast<Square>(0)), Bitboard{1});
  EXPECT_EQ(chess::bit(static_cast<Square>(63)), Bitboard{1} << 63);
  EXPECT_EQ(chess::bit(static_cast<Square>(28)), Bitboard{1} << 28);
  EXPECT_EQ(chess::popcount(Bitboard{0}), std::uint32_t{0});
  EXPECT_EQ(chess::popcount(~Bitboard{0}), std::uint32_t{64});
  EXPECT_EQ(chess::popcount(chess::bit(static_cast<Square>(17))), std::uint32_t{1});
  EXPECT_EQ(chess::popcount(chess::bit(static_cast<Square>(1)) |
                            chess::bit(static_cast<Square>(2))),
            std::uint32_t{2});
}

TEST(Bitboard, LsbAndPopLsb) {
  EXPECT_EQ(chess::lsb(Bitboard{1}), static_cast<Square>(0));
  EXPECT_EQ(chess::lsb(Bitboard{1} << 63), static_cast<Square>(63));
  EXPECT_EQ(chess::lsb(chess::bit(static_cast<Square>(5)) |
                       chess::bit(static_cast<Square>(9))),
            static_cast<Square>(5));

  Bitboard bb = chess::bit(static_cast<Square>(9)) |
                chess::bit(static_cast<Square>(5)) |
                chess::bit(static_cast<Square>(40));
  EXPECT_EQ(chess::popLsb(bb), static_cast<Square>(5));
  EXPECT_EQ(bb, chess::bit(static_cast<Square>(9)) | chess::bit(static_cast<Square>(40)));
  EXPECT_EQ(chess::popLsb(bb), static_cast<Square>(9));
  EXPECT_EQ(chess::popLsb(bb), static_cast<Square>(40));
  EXPECT_EQ(bb, Bitboard{0});
}

// -------------------------------------------------------------- startpos ---

TEST(Position, StartposToFen) {
  EXPECT_EQ(Position::startpos().toFen(),
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

TEST(Position, StartposPieceAtAllPieces) {
  const Position pos = Position::startpos();
  const std::array<PieceType, 8> back_rank{PieceType::Rook, PieceType::Knight,
                                           PieceType::Bishop, PieceType::Queen,
                                           PieceType::King, PieceType::Bishop,
                                           PieceType::Knight, PieceType::Rook};

  for (std::uint8_t file = 0; file < 8; ++file) {
    const Square white_back = chess::makeSquare(file, 0);
    const Square white_pawn = chess::makeSquare(file, 1);
    const Square black_pawn = chess::makeSquare(file, 6);
    const Square black_back = chess::makeSquare(file, 7);
    EXPECT_EQ(pos.pieceAt(white_back), white_piece(back_rank[file]));
    EXPECT_EQ(pos.pieceAt(white_pawn), white_piece(PieceType::Pawn));
    EXPECT_EQ(pos.pieceAt(black_pawn), black_piece(PieceType::Pawn));
    EXPECT_EQ(pos.pieceAt(black_back), black_piece(back_rank[file]));
  }

  // Spot checks named in the task.
  EXPECT_EQ(pos.pieceAt(chess::makeSquare(0, 0)), white_piece(PieceType::Rook)); // a1
  EXPECT_EQ(pos.pieceAt(chess::makeSquare(4, 0)), white_piece(PieceType::King)); // e1
  EXPECT_EQ(pos.pieceAt(chess::makeSquare(4, 7)), black_piece(PieceType::King)); // e8
  EXPECT_EQ(pos.pieceAt(chess::makeSquare(3, 0)), white_piece(PieceType::Queen)); // d1
  EXPECT_EQ(pos.pieceAt(chess::makeSquare(3, 7)), black_piece(PieceType::Queen)); // d8
}

TEST(Position, StartposEmptySquares) {
  const Position pos = Position::startpos();
  for (std::uint8_t rank = 2; rank < 6; ++rank) {
    for (std::uint8_t file = 0; file < 8; ++file) {
      EXPECT_TRUE(pos.pieceAt(chess::makeSquare(file, rank)).isEmpty());
      EXPECT_EQ(pos.pieceAt(chess::makeSquare(file, rank)), Piece::none());
    }
  }
}

TEST(Position, StartposOccupancyPopcounts) {
  const Position pos = Position::startpos();
  EXPECT_EQ(chess::popcount(pos.occupancy(Color::White)), std::uint32_t{16});
  EXPECT_EQ(chess::popcount(pos.occupancy(Color::Black)), std::uint32_t{16});
  EXPECT_EQ(chess::popcount(pos.occupancy()), std::uint32_t{32});
  EXPECT_EQ(pos.occupancy(), pos.occupancy(Color::White) | pos.occupancy(Color::Black));
  EXPECT_EQ(chess::popcount(pos.pieces(Color::White, PieceType::Pawn)), std::uint32_t{8});
  EXPECT_EQ(chess::popcount(pos.pieces(Color::Black, PieceType::Pawn)), std::uint32_t{8});
  EXPECT_EQ(chess::popcount(pos.pieces(Color::White, PieceType::King)), std::uint32_t{1});
  EXPECT_EQ(chess::popcount(pos.pieces(Color::Black, PieceType::Queen)), std::uint32_t{1});
  EXPECT_EQ(pos.pieces(Color::White, PieceType::King), chess::bit(chess::makeSquare(4, 0)));
  EXPECT_EQ(pos.pieces(Color::Black, PieceType::King), chess::bit(chess::makeSquare(4, 7)));
}

TEST(Position, StartposMetadata) {
  const Position pos = Position::startpos();
  EXPECT_EQ(pos.sideToMove(), Color::White);
  EXPECT_EQ(pos.castling(), CastlingRights::WK | CastlingRights::WQ |
                                CastlingRights::BK | CastlingRights::BQ);
  EXPECT_EQ(pos.enPassant(), std::nullopt);
  EXPECT_EQ(pos.halfmoveClock(), 0);
  EXPECT_EQ(pos.fullmoveNumber(), 1);
}

TEST(Position, StartposAscii) {
  const std::string expected =
      "r n b q k b n r\n"
      "p p p p p p p p\n"
      ". . . . . . . .\n"
      ". . . . . . . .\n"
      ". . . . . . . .\n"
      ". . . . . . . .\n"
      "P P P P P P P P\n"
      "R N B Q K B N R";
  EXPECT_EQ(Position::startpos().ascii(), expected);
}

// --------------------------------------------------------- FEN round-trip ---

TEST(Position, FenRoundTripAllTestPositions) {
  for (const chess::test_data::PositionData &data : chess::test_data::kAllPositions) {
    const std::optional<Position> parsed = Position::fromFen(data.fen);
    ASSERT_TRUE(parsed.has_value()) << "failed to parse: " << data.fen;
    EXPECT_EQ(parsed->toFen(), data.normalizedFen) << "input: " << data.fen;
    // Normalized form is a fixed point.
    const std::optional<Position> reparsed = Position::fromFen(parsed->toFen());
    ASSERT_TRUE(reparsed.has_value());
    EXPECT_EQ(reparsed->toFen(), data.normalizedFen);
  }
}

TEST(Position, FenFourFieldDefaults) {
  const std::optional<Position> pos =
      Position::fromFen("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -");
  ASSERT_TRUE(pos.has_value());
  EXPECT_EQ(pos->halfmoveClock(), 0);
  EXPECT_EQ(pos->fullmoveNumber(), 1);
  EXPECT_EQ(pos->toFen(), "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
}

TEST(Position, FenMetadata) {
  const std::optional<Position> kiwipete = Position::fromFen(chess::test_data::kKiwipete.fen);
  ASSERT_TRUE(kiwipete.has_value());
  EXPECT_EQ(kiwipete->sideToMove(), Color::White);
  EXPECT_EQ(kiwipete->castling(), CastlingRights::WK | CastlingRights::WQ |
                                      CastlingRights::BK | CastlingRights::BQ);
  EXPECT_EQ(kiwipete->enPassant(), std::nullopt);
  EXPECT_EQ(kiwipete->halfmoveClock(), 0);
  EXPECT_EQ(kiwipete->fullmoveNumber(), 1);

  const std::optional<Position> pos4 = Position::fromFen(chess::test_data::kPosition4.fen);
  ASSERT_TRUE(pos4.has_value());
  EXPECT_EQ(pos4->sideToMove(), Color::White);
  EXPECT_EQ(pos4->castling(), CastlingRights::BK | CastlingRights::BQ);
  EXPECT_EQ(pos4->enPassant(), std::nullopt);
  EXPECT_EQ(pos4->halfmoveClock(), 0);
  EXPECT_EQ(pos4->fullmoveNumber(), 1);

  const std::optional<Position> pos5 = Position::fromFen(chess::test_data::kPosition5.fen);
  ASSERT_TRUE(pos5.has_value());
  EXPECT_EQ(pos5->castling(), CastlingRights::WK | CastlingRights::WQ);
  EXPECT_EQ(pos5->halfmoveClock(), 1);
  EXPECT_EQ(pos5->fullmoveNumber(), 8);

  // Black to move with an en-passant square and non-default clocks.
  const std::optional<Position> ep =
      Position::fromFen("rnbqkbnr/pppp1ppp/8/4pP2/8/8/PPPPP1PP/RNBQKBNR b KQkq f6 0 2");
  ASSERT_TRUE(ep.has_value());
  EXPECT_EQ(ep->sideToMove(), Color::Black);
  EXPECT_EQ(ep->castling(), CastlingRights::WK | CastlingRights::WQ |
                                CastlingRights::BK | CastlingRights::BQ);
  EXPECT_EQ(ep->enPassant(), std::optional<Square>(chess::makeSquare(5, 5)));
  EXPECT_EQ(ep->halfmoveClock(), 0);
  EXPECT_EQ(ep->fullmoveNumber(), 2);
  EXPECT_EQ(ep->toFen(),
            "rnbqkbnr/pppp1ppp/8/4pP2/8/8/PPPPP1PP/RNBQKBNR b KQkq f6 0 2");

  // En-passant square is stored verbatim, even on an unusual rank.
  const std::optional<Position> ep_verbatim =
      Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - e3 0 1");
  ASSERT_TRUE(ep_verbatim.has_value());
  EXPECT_EQ(ep_verbatim->enPassant(), std::optional<Square>(chess::makeSquare(4, 2)));
  EXPECT_EQ(ep_verbatim->toFen(), "4k3/8/8/8/8/8/8/4K3 w - e3 0 1");
}

TEST(Position, FenKiwipeteAscii) {
  const std::optional<Position> pos = Position::fromFen(chess::test_data::kKiwipete.fen);
  ASSERT_TRUE(pos.has_value());
  const std::string expected =
      "r . . . k . . r\n"
      "p . p p q p b .\n"
      "b n . . p n p .\n"
      ". . . P N . . .\n"
      ". p . . P . . .\n"
      ". . N . . Q . p\n"
      "P P P B B P P P\n"
      "R . . . K . . R";
  EXPECT_EQ(pos->ascii(), expected);
}

TEST(Position, BitboardsAndMailboxAgreeOnAllTestPositions) {
  for (const chess::test_data::PositionData &data : chess::test_data::kAllPositions) {
    const std::optional<Position> parsed = Position::fromFen(data.fen);
    ASSERT_TRUE(parsed.has_value()) << data.fen;
    const Position &pos = *parsed;
    for (std::uint8_t sq_value = 0; sq_value < 64; ++sq_value) {
      const Square sq = static_cast<Square>(sq_value);
      const Piece piece = pos.pieceAt(sq);
      int occupied_by = 0;
      for (Color color : {Color::White, Color::Black}) {
        for (PieceType type : {PieceType::Pawn, PieceType::Knight, PieceType::Bishop,
                               PieceType::Rook, PieceType::Queen, PieceType::King}) {
          const bool in_bitboard = (pos.pieces(color, type) & chess::bit(sq)) != Bitboard{0};
          if (in_bitboard) {
            ++occupied_by;
            EXPECT_FALSE(piece.isEmpty()) << data.fen << " square " << chess::squareName(sq);
            EXPECT_EQ(piece.color, color) << data.fen << " square " << chess::squareName(sq);
            EXPECT_EQ(piece.type, type) << data.fen << " square " << chess::squareName(sq);
          }
          if (!piece.isEmpty() && piece.color == color && piece.type == type) {
            EXPECT_TRUE(in_bitboard) << data.fen << " square " << chess::squareName(sq);
          }
        }
        const bool in_color_occupancy =
            (pos.occupancy(color) & chess::bit(sq)) != Bitboard{0};
        EXPECT_EQ(in_color_occupancy, !piece.isEmpty() && piece.color == color)
            << data.fen << " square " << chess::squareName(sq);
      }
      EXPECT_EQ(occupied_by, piece.isEmpty() ? 0 : 1)
          << data.fen << " square " << chess::squareName(sq);
      EXPECT_EQ((pos.occupancy() & chess::bit(sq)) != Bitboard{0}, !piece.isEmpty())
          << data.fen << " square " << chess::squareName(sq);
    }
    EXPECT_EQ(pos.occupancy(), pos.occupancy(Color::White) | pos.occupancy(Color::Black));
    EXPECT_EQ(pos.occupancy(Color::White) & pos.occupancy(Color::Black), Bitboard{0});
  }
}

// ----------------------------------------------------------- invalid FEN ---

TEST(Position, InvalidFenWrongFieldCount) {
  EXPECT_EQ(Position::fromFen(""), std::nullopt);
  EXPECT_EQ(Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"),
            std::nullopt); // 1 field
  EXPECT_EQ(Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq"),
            std::nullopt); // 3 fields
  EXPECT_EQ(Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0"),
            std::nullopt); // 5 fields
  EXPECT_EQ(Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 2"),
            std::nullopt); // 7 fields
}

TEST(Position, InvalidFenBadPieceCharacter) {
  EXPECT_EQ(Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNx w KQkq - 0 1"),
            std::nullopt);
  EXPECT_EQ(Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBN0 w KQkq - 0 1"),
            std::nullopt);
  EXPECT_EQ(Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBN9 w KQkq - 0 1"),
            std::nullopt);
  EXPECT_EQ(Position::fromFen("x3k3/8/8/8/8/8/8/4K3 w - - 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K2z w - - 0 1"), std::nullopt);
}

TEST(Position, InvalidFenRankDoesNotSumToEight) {
  EXPECT_EQ(Position::fromFen("rnbqkbnr/ppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"),
            std::nullopt); // 7 files
  EXPECT_EQ(Position::fromFen("rnbqkbnr/ppppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"),
            std::nullopt); // 9 files
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K2 w - - 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3/ w - - 0 1"), std::nullopt);
}

TEST(Position, InvalidFenWrongNumberOfRanks) {
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8 w - - 0 1"), std::nullopt); // 7 ranks
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/8/4K3 w - - 0 1"), std::nullopt); // 9 ranks
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/4K3 w - - 0 1"), std::nullopt); // 7 ranks
  EXPECT_EQ(Position::fromFen("8 w - - 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("/4k3/8/8/8/8/8/8/4K3 w - - 0 1"), std::nullopt); // leading slash
}

TEST(Position, InvalidFenBadSideToMove) {
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 x - - 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 W - - 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 white - - 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 - - - 0 1"), std::nullopt);
}

TEST(Position, InvalidFenBadCastling) {
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w X - 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w KQkqX - 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w KK - 0 1"), std::nullopt); // duplicate
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w K-K - 0 1"), std::nullopt); // dash mixed
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w -K - 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w kq kq - 0 1"), std::nullopt);
}

TEST(Position, InvalidFenMalformedEnPassant) {
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - e9 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - i3 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - e 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - ee 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - a0 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - E3 0 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - 0 0 1"), std::nullopt);
}

TEST(Position, InvalidFenNonNumericClocks) {
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - - a 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - - 0 b"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - - -1 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - - 0 -1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - - 1.5 1"), std::nullopt);
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K3 w - - 99999999999999999999 1"),
            std::nullopt); // overflow
}

TEST(Position, InvalidFenKingCount) {
  EXPECT_EQ(Position::fromFen("8/8/8/8/8/8/8/8 w - - 0 1"), std::nullopt); // no kings
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/8 w - - 0 1"), std::nullopt); // no white king
  EXPECT_EQ(Position::fromFen("8/8/8/8/8/8/8/4K3 w - - 0 1"), std::nullopt); // no black king
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/3KK3 w - - 0 1"), std::nullopt); // two white
  EXPECT_EQ(Position::fromFen("3kk3/8/8/8/8/8/8/4K3 w - - 0 1"), std::nullopt); // two black
}

TEST(Position, InvalidFenPawnOnFirstOrEighthRank) {
  EXPECT_EQ(Position::fromFen("P3k3/8/8/8/8/8/8/4K3 w - - 0 1"), std::nullopt); // white pawn rank 8
  EXPECT_EQ(Position::fromFen("4k2p/8/8/8/8/8/8/4K3 w - - 0 1"), std::nullopt); // black pawn rank 8
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/4K2P w - - 0 1"), std::nullopt); // white pawn rank 1
  EXPECT_EQ(Position::fromFen("4k3/8/8/8/8/8/8/p3K3 w - - 0 1"), std::nullopt); // black pawn rank 1
}

}  // namespace
