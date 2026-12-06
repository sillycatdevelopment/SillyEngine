// Silly Engine
// Copyright (c) 2026 SillyCatDevelopment.
// Created by Murder.
//
// This file is part of Silly Engine, licensed under the GNU GPL v3 or later
// with additional terms. See the LICENSE and NOTICE files for details.

// The program's entry point. Later this becomes the UCI loop that talks to
// chess GUIs. For now it's a test bench for the engine's parts.

import std;
import sillyengine.core;

int main()
{
  using namespace sillyengine;

  Board board;

  std::string fen = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
  board.loadFEN(fen);
  std::println("{}", board.toFEN() == fen ? "toFEN OK" : "toFEN FAIL");

  board.printBitboard(knightAttacks[d4]);
  board.printBitboard(knightAttacks[a1]);

  board.printBitboard(rookAttacks(d4, squareBB(d6)));

  return 0;
}
