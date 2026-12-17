// Silly Engine
// Copyright (c) 2026 SillyCatDevelopment.
// Created by Murder.
//
// This file is part of Silly Engine, licensed under the GNU GPL v3 or later
// with additional terms. See the LICENSE and NOTICE files for details.

// The basic building blocks of the engine: colors, pieces, squares and
// castling flags, plus small helpers to build and take them apart.
// Every other file imports this one.

export module sillyengine.core:types;

import std;

export namespace sillyengine
{
  // ---------------------------------------------------------------------------
  // Aliases
  // ---------------------------------------------------------------------------

  // A bitboard is a 64-bit number with one bit per square: bit n = square n.
  // A 1 means "yes" for that square (a piece is there, it's attacked, ...).
  using Bitboard = std::uint64_t;

  // An array of N bitboards, e.g. Bitboards<16> or Bitboards<64>.
  template<std::size_t N>
  using Bitboards = std::array<Bitboard, N>;

  // ---------------------------------------------------------------------------
  // Pieces
  // ---------------------------------------------------------------------------

  // White = 0 and Black = 1, so a color can index an array directly
  // (pawnAttacks[White]) and `color ^ 1` gives the other side.
  enum Color : std::uint8_t
  {
    Black = 1,
    White = 0
  };

  // What kind of piece it is, without its color.
  // Move generation and evaluation mostly work with this.
  enum PieceType : std::uint8_t
  {
    None = 0,
    Pawn = 1,
    Knight = 2,
    Bishop = 3,
    Rook = 4,
    Queen = 5,
    King = 6
  };

  // A piece is a color and a type packed into 4 bits:
  //
  //   bit:   3     2 1 0
  //        color   type
  //
  // So black knight = 1 010 = 0b1010 = 10. The value 0 means "no piece".
  // White pieces are 1..6, black pieces are 9..14, and 7, 8, 15 are unused.
  // Because a Piece is a small number, it can index arrays: m_bitboards[wKnight].
  enum Piece : std::uint8_t
  {
    none = 0b0000,
    wPawn = 0b0001,
    wKnight = 0b0010,
    wBishop = 0b0011,
    wRook = 0b0100,
    wQueen = 0b0101,
    wKing = 0b0110,
    bPawn = 0b1001,
    bKnight = 0b1010,
    bBishop = 0b1011,
    bRook = 0b1100,
    bQueen = 0b1101,
    bKing = 0b1110
  };

  // ---------------------------------------------------------------------------
  // Squares and castling rights
  // ---------------------------------------------------------------------------

  // Squares are numbered 0..63, starting at a1 and going along each rank:
  // a1 = 0, b1 = 1, ..., h1 = 7, a2 = 8, ..., h8 = 63.
  // The same numbering is used everywhere: square n is bit n of a bitboard
  // and slot n of the mailbox. nosquare (64) means "no square", e.g. when
  // there is no en passant square.
  enum Square : std::uint8_t
  {
    a1, b1, c1, d1, e1, f1, g1, h1,
    a2, b2, c2, d2, e2, f2, g2, h2,
    a3, b3, c3, d3, e3, f3, g3, h3,
    a4, b4, c4, d4, e4, f4, g4, h4,
    a5, b5, c5, d5, e5, f5, g5, h5,
    a6, b6, c6, d6, e6, f6, g6, h6,
    a7, b7, c7, d7, e7, f7, g7, h7,
    a8, b8, c8, d8, e8, f8, g8, h8,
    nosquare
  };

  // One bit per castling right, so all four fit in one number.
  // Add a right with |=, test it with &, remove it with &= ~.
  // A right only means "the king and that rook haven't moved yet";
  // whether castling is legal right now is checked in move generation.
  enum CastlingRights : std::uint8_t
  {
    wKingsideCastle = 0b0001,   // K in FEN
    wQueensideCastle = 0b0010,  // Q
    bKingsideCastle = 0b0100,   // k
    bQueensideCastle = 0b1000   // q
  };

  // ---------------------------------------------------------------------------
  // Piece helpers
  // ---------------------------------------------------------------------------

  // Builds a piece from a type and a color.
  constexpr Piece makePiece(PieceType pieceType, Color color)
  {
    // Shift the color LEFT by 3 so it lands in bit 3 (0001 << 3 = 1000),
    // then OR in the type, which sits in bits 0-2 (1000 | 0110 = 1110).
    // The two never overlap, so OR just glues them together.
    return static_cast<Piece>((color << 3) | pieceType);
  }

  // Gets the type of a piece, without its color.
  constexpr PieceType getPieceType(Piece piece)
  {
    // AND with 7 (0111) keeps bits 0-2 (the type) and clears bit 3 (the color):
    // 1001 & 0111 = 0001 (black pawn -> Pawn).
    return static_cast<PieceType>(piece & 7);
  }

  // Gets the color of a piece.
  constexpr Color getColor(Piece piece)
  {
    // Shift right by 3: the three type bits fall off and the color bit
    // lands in bit 0 (1110 >> 3 = 0001 -> Black).
    return static_cast<Color>(piece >> 3);
  }

  // ---------------------------------------------------------------------------
  // Square helpers
  // ---------------------------------------------------------------------------

  // file: 0..7 for a..h. rank: 0..7 for ranks 1..8 (counting from 0).
  // Skip `rank` full rows of 8 squares, then walk `file` squares along:
  // e4 = file 4, rank 3 -> 3 * 8 + 4 = 28.
  constexpr Square makeSquare(int file, int rank)
  {
    return static_cast<Square>(rank * 8 + file);
  }

  // The remainder after removing full rows of 8: 28 % 8 = 4 -> e-file.
  constexpr int fileOf(Square square)
  {
    return static_cast<int>(square % 8);
  }

  // How many full rows of 8 fit before the square: 28 / 8 = 3 -> rank 4.
  constexpr int rankOf(Square square)
  {
    return static_cast<int>(square / 8);
  }

  // The name of a square, like "e4": file 4 -> 'a' + 4 = 'e', rank 3 -> '1' + 3 = '4'.
  std::string squareName(Square square)
  {
    std::string name;
    name += static_cast<char>('a' + fileOf(square));
    name += static_cast<char>('1' + rankOf(square));
    return name;
  }
}
