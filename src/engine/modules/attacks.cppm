// Silly Engine
// Copyright (c) 2026 SillyCatDevelopment.
// Created by Murder.
//
// This file is part of Silly Engine, licensed under the GNU GPL v3 or later
// with additional terms. See the LICENSE and NOTICE files for details.

export module sillyengine.core:attacks;

import std;
import :types;

export namespace sillyengine
{
  constexpr Bitboards<64> makeKnightAttacks()
  {
    constexpr int knightDF[8] = {1, 2, 2, 1, -1, -2, -2, -1};
    constexpr int knightDR[8] = {2, 1, -1, -2, -2, -1, 1, 2};

    Bitboards<64> table{};

    for(int s = 0; s <= 63; s++)
    {
      Square square = static_cast<Square>(s);
      int f = fileOf(square);
      int r = rankOf(square);

      for(int i = 0; i <= 7; i++)
      {
        int nF = f + knightDF[i];
        int nR = r + knightDR[i];

        if(nF >= 0 && nF <= 7 && nR >= 0 && nR <= 7)
          table[square] |= (1ULL << makeSquare(nF, nR));
      }
    }

    return table;
  }

  constexpr Bitboards<64> knightAttacks = makeKnightAttacks();

  static_assert(std::popcount(knightAttacks[d4]) == 8);
  static_assert(std::popcount(knightAttacks[a1]) == 2);
}
