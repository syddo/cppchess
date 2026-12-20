#include "position.hpp"

#include <limits>
#include <string>
#include <vector>

namespace chess {
namespace {

[[nodiscard]] bool pieceFromChar(char c, Piece &out) {
  PieceType type;
  Color color;
  switch (c) {
    case 'P': type = PieceType::Pawn; color = Color::White; break;
    case 'N': type = PieceType::Knight; color = Color::White; break;
    case 'B': type = PieceType::Bishop; color = Color::White; break;
    case 'R': type = PieceType::Rook; color = Color::White; break;
    case 'Q': type = PieceType::Queen; color = Color::White; break;
    case 'K': type = PieceType::King; color = Color::White; break;
    case 'p': type = PieceType::Pawn; color = Color::Black; break;
    case 'n': type = PieceType::Knight; color = Color::Black; break;
    case 'b': type = PieceType::Bishop; color = Color::Black; break;
    case 'r': type = PieceType::Rook; color = Color::Black; break;
    case 'q': type = PieceType::Queen; color = Color::Black; break;
    case 'k': type = PieceType::King; color = Color::Black; break;
    default: return false;
  }
  out = Piece(color, type);
  return true;
}

[[nodiscard]] char charForPiece(Piece piece) {
  char upper = '?';
  switch (piece.type) {
    case PieceType::Pawn: upper = 'P'; break;
    case PieceType::Knight: upper = 'N'; break;
    case PieceType::Bishop: upper = 'B'; break;
    case PieceType::Rook: upper = 'R'; break;
    case PieceType::Queen: upper = 'Q'; break;
    case PieceType::King: upper = 'K'; break;
  }
  if (piece.color == Color::White) {
    return upper;
  }
  return static_cast<char>(upper - 'A' + 'a');
}

[[nodiscard]] bool parseNonNegativeInt(std::string_view text, int &out) {
  if (text.empty()) {
    return false;
  }
  int value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') {
      return false;
    }
    const int digit = c - '0';
    if (value > (std::numeric_limits<int>::max() - digit) / 10) {
      return false;
    }
    value = value * 10 + digit;
  }
  out = value;
  return true;
}

[[nodiscard]] std::vector<std::string_view> splitFields(std::string_view fen) {
  std::vector<std::string_view> fields;
  std::size_t start = std::string_view::npos;
  for (std::size_t i = 0; i <= fen.size(); ++i) {
    const bool at_boundary =
        i == fen.size() || fen[i] == ' ' || fen[i] == '\t' || fen[i] == '\r' || fen[i] == '\n';
    if (at_boundary) {
      if (start != std::string_view::npos) {
        fields.push_back(fen.substr(start, i - start));
        start = std::string_view::npos;
      }
    } else if (start == std::string_view::npos) {
      start = i;
    }
  }
  return fields;
}

}  // namespace

Position Position::startpos() {
  Position pos;
  constexpr std::array<PieceType, 8> back_rank{PieceType::Rook, PieceType::Knight,
                                               PieceType::Bishop, PieceType::Queen,
                                               PieceType::King, PieceType::Bishop,
                                               PieceType::Knight, PieceType::Rook};
  for (std::uint8_t file = 0; file < 8; ++file) {
    pos.putPiece(makeSquare(file, 0), Piece(Color::White, back_rank[file]));
    pos.putPiece(makeSquare(file, 1), Piece(Color::White, PieceType::Pawn));
    pos.putPiece(makeSquare(file, 6), Piece(Color::Black, PieceType::Pawn));
    pos.putPiece(makeSquare(file, 7), Piece(Color::Black, back_rank[file]));
  }
  pos.sideToMove_ = Color::White;
  pos.castling_ = CastlingRights::WK | CastlingRights::WQ | CastlingRights::BK |
                  CastlingRights::BQ;
  pos.enPassant_ = std::nullopt;
  pos.halfmoveClock_ = 0;
  pos.fullmoveNumber_ = 1;
  return pos;
}

std::optional<Position> Position::fromFen(std::string_view fen) {
  const std::vector<std::string_view> fields = splitFields(fen);
  if (fields.size() != 4 && fields.size() != 6) {
    return std::nullopt;
  }

  Position pos;

  // Piece placement: first field, rank 8 first, '/' separates ranks.
  int rank = 7;
  int file = 0;
  for (const char c : fields[0]) {
    if (c == '/') {
      if (file != 8 || rank == 0) {
        return std::nullopt;
      }
      --rank;
      file = 0;
      continue;
    }
    if (c >= '1' && c <= '8') {
      file += c - '0';
      if (file > 8) {
        return std::nullopt;
      }
      continue;
    }
    Piece piece;
    if (!pieceFromChar(c, piece) || file >= 8) {
      return std::nullopt;
    }
    if (piece.type == PieceType::Pawn && (rank == 0 || rank == 7)) {
      return std::nullopt;
    }
    pos.putPiece(makeSquare(static_cast<std::uint8_t>(file), static_cast<std::uint8_t>(rank)),
                 piece);
    ++file;
  }
  if (rank != 0 || file != 8) {
    return std::nullopt;
  }
  if (popcount(pos.pieces(Color::White, PieceType::King)) != 1U ||
      popcount(pos.pieces(Color::Black, PieceType::King)) != 1U) {
    return std::nullopt;
  }

  // Side to move.
  if (fields[1].size() != 1) {
    return std::nullopt;
  }
  if (fields[1][0] == 'w') {
    pos.sideToMove_ = Color::White;
  } else if (fields[1][0] == 'b') {
    pos.sideToMove_ = Color::Black;
  } else {
    return std::nullopt;
  }

  // Castling rights: "-" or a non-empty set of K/Q/k/q, each at most once.
  CastlingRights castling = CastlingRights::None;
  if (fields[2] != "-") {
    if (fields[2].empty()) {
      return std::nullopt;
    }
    for (const char c : fields[2]) {
      CastlingRights flag = CastlingRights::None;
      switch (c) {
        case 'K': flag = CastlingRights::WK; break;
        case 'Q': flag = CastlingRights::WQ; break;
        case 'k': flag = CastlingRights::BK; break;
        case 'q': flag = CastlingRights::BQ; break;
        default: return std::nullopt;
      }
      if ((castling & flag) != CastlingRights::None) {
        return std::nullopt; // duplicate
      }
      castling = castling | flag;
    }
  }
  pos.castling_ = castling;

  // En-passant square: stored exactly as given.
  if (fields[3] == "-") {
    pos.enPassant_ = std::nullopt;
  } else {
    const std::optional<Square> ep = parseSquare(fields[3]);
    if (!ep.has_value()) {
      return std::nullopt;
    }
    pos.enPassant_ = ep;
  }

  // Move clocks: default to 0 and 1 for the 4-field form.
  pos.halfmoveClock_ = 0;
  pos.fullmoveNumber_ = 1;
  if (fields.size() == 6) {
    int halfmove = 0;
    int fullmove = 0;
    if (!parseNonNegativeInt(fields[4], halfmove) ||
        !parseNonNegativeInt(fields[5], fullmove)) {
      return std::nullopt;
    }
    pos.halfmoveClock_ = halfmove;
    pos.fullmoveNumber_ = fullmove;
  }

  return pos;
}

std::string Position::toFen() const {
  std::string fen;
  for (int rank = 7; rank >= 0; --rank) {
    int empty_run = 0;
    for (int file = 0; file < 8; ++file) {
      const Piece piece = mailbox_[static_cast<std::size_t>(rank * 8 + file)];
      if (piece.isEmpty()) {
        ++empty_run;
        continue;
      }
      if (empty_run > 0) {
        fen.push_back(static_cast<char>('0' + empty_run));
        empty_run = 0;
      }
      fen.push_back(charForPiece(piece));
    }
    if (empty_run > 0) {
      fen.push_back(static_cast<char>('0' + empty_run));
    }
    if (rank > 0) {
      fen.push_back('/');
    }
  }

  fen.push_back(' ');
  fen.push_back(sideToMove_ == Color::White ? 'w' : 'b');

  fen.push_back(' ');
  bool any_castling = false;
  for (const auto [flag, letter] :
       std::array<std::pair<CastlingRights, char>, 4>{
           {{CastlingRights::WK, 'K'},
            {CastlingRights::WQ, 'Q'},
            {CastlingRights::BK, 'k'},
            {CastlingRights::BQ, 'q'}}}) {
    if ((castling_ & flag) != CastlingRights::None) {
      fen.push_back(letter);
      any_castling = true;
    }
  }
  if (!any_castling) {
    fen.push_back('-');
  }

  fen.push_back(' ');
  fen += enPassant_.has_value() ? squareName(*enPassant_) : std::string("-");

  fen.push_back(' ');
  fen += std::to_string(halfmoveClock_);
  fen.push_back(' ');
  fen += std::to_string(fullmoveNumber_);
  return fen;
}

Piece Position::pieceAt(Square sq) const { return mailbox_[sq]; }

Bitboard Position::pieces(Color color, PieceType type) const {
  return bitboards_[static_cast<std::size_t>(color)][static_cast<std::size_t>(type)];
}

Bitboard Position::occupancy(Color color) const {
  return occupancyByColor_[static_cast<std::size_t>(color)];
}

Bitboard Position::occupancy() const { return occupancyAll_; }

Color Position::sideToMove() const { return sideToMove_; }

CastlingRights Position::castling() const { return castling_; }

std::optional<Square> Position::enPassant() const { return enPassant_; }

int Position::halfmoveClock() const { return halfmoveClock_; }

int Position::fullmoveNumber() const { return fullmoveNumber_; }

std::string Position::ascii() const {
  std::string text;
  for (int rank = 7; rank >= 0; --rank) {
    for (int file = 0; file < 8; ++file) {
      if (file > 0) {
        text.push_back(' ');
      }
      const Piece piece = mailbox_[static_cast<std::size_t>(rank * 8 + file)];
      text.push_back(piece.isEmpty() ? '.' : charForPiece(piece));
    }
    if (rank > 0) {
      text.push_back('\n');
    }
  }
  return text;
}

void Position::putPiece(Square sq, Piece piece) {
  if (piece.isEmpty()) {
    return;
  }
  if (!mailbox_[sq].isEmpty()) {
    removePiece(sq);
  }
  mailbox_[sq] = piece;
  const Bitboard mask = bit(sq);
  bitboards_[static_cast<std::size_t>(piece.color)][static_cast<std::size_t>(piece.type)] |=
      mask;
  occupancyByColor_[static_cast<std::size_t>(piece.color)] |= mask;
  occupancyAll_ |= mask;
}

void Position::removePiece(Square sq) {
  const Piece piece = mailbox_[sq];
  if (piece.isEmpty()) {
    return;
  }
  const Bitboard mask = ~bit(sq);
  bitboards_[static_cast<std::size_t>(piece.color)][static_cast<std::size_t>(piece.type)] &=
      mask;
  occupancyByColor_[static_cast<std::size_t>(piece.color)] &= mask;
  occupancyAll_ &= mask;
  mailbox_[sq] = Piece::none();
}

}  // namespace chess
