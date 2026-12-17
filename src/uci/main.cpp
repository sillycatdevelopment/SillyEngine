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

  board.loadFEN("rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq - 0");

  std::vector<Move> moves;
  generatePawnMoves(board, moves);
  for(const Move& m : moves)
    std::println("{}", moveToString(m));
  std::println("{} moves", moves.size());

  return 0;
}
