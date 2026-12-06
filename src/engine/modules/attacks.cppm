// Silly Engine
// Copyright (c) 2026 SillyCatDevelopment.
// Created by Murder.
//
// This file is part of Silly Engine, licensed under the GNU GPL v3 or later
// with additional terms. See the LICENSE and NOTICE files for details.

export module sillyengine.core:attacks;

import std;
import :types;

// Attack sets: "which squares does a piece on square X attack?"
//
// There are two kinds of pieces:
//
//  - Leapers (knight, king, pawn captures) always attack the same squares,
//    whatever else is on the board. Their attacks are computed once, while
//    compiling, and stored in tables: knightAttacks[sq], kingAttacks[sq],
//    pawnAttacks[color][sq].
//
//  - Sliders (bishop, rook, queen) move until they hit a piece, so their
//    attacks depend on where the other pieces are ("occupied"). They're
//    computed when asked: bishopAttacks(sq, occupied), etc.
//
// An attack set includes squares with pieces of BOTH colors. Removing your
// own pieces (& ~myPieces) is done later, in move generation.

export namespace sillyengine
{
  // ---------------------------------------------------------------------------
  // Small helpers
  // ---------------------------------------------------------------------------

  // A bitboard with only one square turned on (the "marker").
  constexpr Bitboard squareBB(Square square)
  {
    return 1ULL << square;
  }

  // Is (file, rank) still on the board?
  constexpr bool onBoard(int file, int rank)
  {
    return file >= 0 && file <= 7 && rank >= 0 && rank <= 7;
  }

  // ---------------------------------------------------------------------------
  // Leapers: knight and king
  // ---------------------------------------------------------------------------

  // Builds a table for any piece that jumps by fixed (file, rank) steps.
  // df[i], dr[i] is jump number i. Jumps that land off the board are skipped.
  constexpr Bitboards<64> makeLeaperAttacks(const int (&df)[8], const int (&dr)[8])
  {
    Bitboards<64> table{};

    for(int s = 0; s <= 63; s++)
    {
      Square square = static_cast<Square>(s);
      int f = fileOf(square);
      int r = rankOf(square);

      for(int i = 0; i <= 7; i++)
      {
        int nF = f + df[i];
        int nR = r + dr[i];

        if(onBoard(nF, nR))
          table[square] |= squareBB(makeSquare(nF, nR));
      }
    }

    return table;
  }

  constexpr int knightDF[8] = {1, 2, 2, 1, -1, -2, -2, -1};
  constexpr int knightDR[8] = {2, 1, -1, -2, -2, -1, 1, 2};

  // The king moves one square in any of the 8 directions.
  constexpr int kingDF[8] = {0, 1, 1, 1, 0, -1, -1, -1};
  constexpr int kingDR[8] = {1, 1, 0, -1, -1, -1, 0, 1};

  constexpr Bitboards<64> knightAttacks = makeLeaperAttacks(knightDF, knightDR);
  constexpr Bitboards<64> kingAttacks = makeLeaperAttacks(kingDF, kingDR);

  // ---------------------------------------------------------------------------
  // Pawns
  // ---------------------------------------------------------------------------

  // Pawns ATTACK diagonally forward (that's how they capture). Their straight
  // pushes are not attacks, so they're handled in move generation instead.
  // "Forward" is up the board (+1 rank) for White and down (-1 rank) for Black,
  // so this table has one half per color: pawnAttacks[White][e2] = d3 and f3.
  constexpr std::array<Bitboards<64>, 2> makePawnAttacks()
  {
    std::array<Bitboards<64>, 2> table{};

    for(int s = 0; s <= 63; s++)
    {
      Square square = static_cast<Square>(s);
      int f = fileOf(square);
      int r = rankOf(square);

      // White: one rank up, one file left or right
      if(onBoard(f - 1, r + 1)) table[White][square] |= squareBB(makeSquare(f - 1, r + 1));
      if(onBoard(f + 1, r + 1)) table[White][square] |= squareBB(makeSquare(f + 1, r + 1));

      // Black: one rank down, one file left or right
      if(onBoard(f - 1, r - 1)) table[Black][square] |= squareBB(makeSquare(f - 1, r - 1));
      if(onBoard(f + 1, r - 1)) table[Black][square] |= squareBB(makeSquare(f + 1, r - 1));
    }

    return table;
  }

  constexpr std::array<Bitboards<64>, 2> pawnAttacks = makePawnAttacks();

  // ---------------------------------------------------------------------------
  // Sliders: bishop, rook, queen
  // ---------------------------------------------------------------------------

  // Walks from `square` one step at a time in direction (df, dr), turning on
  // every square it reaches. It stops at the edge of the board, or right after
  // the first occupied square (that square is included: it could be a capture).
  constexpr Bitboard slide(Square square, int df, int dr, Bitboard occupied)
  {
    Bitboard attacks = 0;
    int f = fileOf(square) + df;
    int r = rankOf(square) + dr;

    while(onBoard(f, r))
    {
      Square to = makeSquare(f, r);
      attacks |= squareBB(to);

      if(occupied & squareBB(to))   // hit a piece: stop here
        break;

      f += df;
      r += dr;
    }

    return attacks;
  }

  // Rooks slide straight: up, down, right, left.
  constexpr Bitboard rookAttacks(Square square, Bitboard occupied)
  {
    return slide(square, 0, 1, occupied)
         | slide(square, 0, -1, occupied)
         | slide(square, 1, 0, occupied)
         | slide(square, -1, 0, occupied);
  }

  // Bishops slide diagonally: the four corners' directions.
  constexpr Bitboard bishopAttacks(Square square, Bitboard occupied)
  {
    return slide(square, 1, 1, occupied)
         | slide(square, 1, -1, occupied)
         | slide(square, -1, -1, occupied)
         | slide(square, -1, 1, occupied);
  }

  // A queen is a rook and a bishop together.
  constexpr Bitboard queenAttacks(Square square, Bitboard occupied)
  {
    return rookAttacks(square, occupied) | bishopAttacks(square, occupied);
  }

  // ---------------------------------------------------------------------------
  // Self-tests: checked while compiling. If one is wrong, the build fails here.
  // ---------------------------------------------------------------------------

  // Knights
  static_assert(std::popcount(knightAttacks[d4]) == 8);
  static_assert(std::popcount(knightAttacks[a1]) == 2);
  static_assert(knightAttacks[a1] == (squareBB(b3) | squareBB(c2)));

  // Kings
  static_assert(std::popcount(kingAttacks[e4]) == 8);
  static_assert(std::popcount(kingAttacks[a1]) == 3);
  static_assert(std::popcount(kingAttacks[h5]) == 5);

  // Pawns
  static_assert(pawnAttacks[White][e2] == (squareBB(d3) | squareBB(f3)));
  static_assert(pawnAttacks[White][a2] == squareBB(b3));
  static_assert(pawnAttacks[Black][e7] == (squareBB(d6) | squareBB(f6)));
  static_assert(pawnAttacks[Black][h7] == squareBB(g6));

  // Sliders on an empty board
  static_assert(std::popcount(rookAttacks(a1, 0)) == 14);
  static_assert(std::popcount(rookAttacks(d4, 0)) == 14);
  static_assert(std::popcount(bishopAttacks(d4, 0)) == 13);
  static_assert(std::popcount(bishopAttacks(a1, 0)) == 7);
  static_assert(std::popcount(queenAttacks(d4, 0)) == 27);

  // Sliders with a blocker: a piece on a4 stops the rook going up from a1.
  // It reaches a2, a3, a4 (the blocker) and b1..h1 = 3 + 7 = 10 squares.
  static_assert(std::popcount(rookAttacks(a1, squareBB(a4))) == 10);
  static_assert((rookAttacks(a1, squareBB(a4)) & squareBB(a5)) == 0);
}
