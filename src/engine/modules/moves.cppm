// Silly Engine
// Copyright (c) 2026 SillyCatDevelopment.
// Created by Murder.
//
// This file is part of Silly Engine, licensed under the GNU GPL v3 or later
// with additional terms. See the LICENSE and NOTICE files for details.

// Moves: the Move type, turning a move into text, and move generation.
//
// Move generation answers "which moves can the side to move play?".
// Each generate...Moves function adds the moves of one piece type to a list.
//
// These are PSEUDO-LEGAL moves: they follow how each piece moves, but don't
// yet check whether the move leaves your own king in check. That filter
// comes later, as its own step.

export module sillyengine.core:moves;

import std;
import :types;
import :board;
import :attacks;

export namespace sillyengine
{
  // ---------------------------------------------------------------------------
  // The Move type
  // ---------------------------------------------------------------------------

  // Marks for moves that need extra work when they are played.
  // One bit each, so they can be combined with |, e.g. Capture | EnPassant.
  enum Flags : std::uint8_t
  {
    Quiet = 0,        // a normal move: nothing captured, nothing special
    Capture = 1,      // takes an enemy piece
    DoublePush = 2,   // pawn moves two squares: creates an en passant square
    EnPassant = 4,    // the captured pawn is NOT on the `to` square
    Castling = 8      // the rook moves too
  };

  // One move. Create one with braces: Move{e2, e4} or Move{e7, e8, Queen}.
  // Fields left out keep their default values.
  struct Move
  {
    Square from;                  // where the piece starts
    Square to;                    // where it goes
    PieceType promotion = None;   // what a pawn becomes on the last rank; None otherwise
    std::uint8_t flags = 0;       // Flags, combined with |
  };

  // A move as text in UCI format: "e2e4", or "e7e8q" for a promotion.
  std::string moveToString(Move move)
  {
    std::string text = squareName(move.from) + squareName(move.to);

    if(move.promotion != None)
    {
      // The letter's position = its PieceType: Knight = 2 -> 'n', Queen = 5 -> 'q'
      constexpr std::string_view promotionChars = " pnbrqk";
      text += promotionChars[move.promotion];
    }

    return text;
  }

  // ---------------------------------------------------------------------------
  // Attacked squares
  // ---------------------------------------------------------------------------

  // Can any piece of color `attacker` capture on `square` right now?
  // Used for castling (the king can't pass through attacked squares) and,
  // later, to detect check.
  //
  // The trick: look FROM the square instead of from every enemy piece.
  // Pretend each kind of piece stands on `square`. If it would "see" a real
  // enemy piece of the same kind, that enemy piece attacks `square`, because
  // these moves work the same in both directions (a knight on f1 reaches g3,
  // so a knight on g3 reaches f1).
  //
  // Start position: e3 attacked by White = true, e4 = false,
  // f3 = true, e3 attacked by Black = false.
  bool isSquareAttacked(const Board& board, Square square, Color attacker)
  {
    // Knights and the king: one table lookup each
    if(knightAttacks[square] & board.pieces(makePiece(Knight, attacker)))
      return true;
    if(kingAttacks[square] & board.pieces(makePiece(King, attacker)))
      return true;

    // Straight lines: slide like a rook from the square. If the first piece hit
    // in some direction is an enemy rook or queen, it attacks the square.
    Bitboard rnq = board.pieces(makePiece(Rook, attacker))
                 | board.pieces(makePiece(Queen, attacker));
    if(rookAttacks(square, board.occupied()) & rnq)
      return true;

    // Diagonals: the same, sliding like a bishop, for enemy bishops and queens.
    // (Queens appear twice: they move both like a rook and like a bishop.)
    Bitboard bnq = board.pieces(makePiece(Bishop, attacker))
                 | board.pieces(makePiece(Queen, attacker));
    if(bishopAttacks(square, board.occupied()) & bnq)
      return true;

    // Pawns only capture forward, so the trick needs a twist: look with the
    // OTHER color's pawn direction. A black pawn on e2 attacks f1; a WHITE pawn
    // on f1 would attack e2, so pawnAttacks[White][f1] finds that black pawn.
    Color defender = static_cast<Color>(attacker ^ 1);
    if(pawnAttacks[defender][square] & board.pieces(makePiece(Pawn, attacker)))
      return true;

    return false;   // nothing found: the square is safe
  }

  // ---------------------------------------------------------------------------
  // Move generation
  //
  // Every generator follows the same pattern:
  //   - `const Board&`: read the board, don't copy or change it
  //   - `std::vector<Move>&`: ADD moves to the caller's list (it isn't cleared)
  //
  // And they all use the "loop over every bit" trick:
  //   while(bb)
  //   {
  //     Square sq = static_cast<Square>(std::countr_zero(bb));   // lowest 1 bit
  //     ...
  //     bb &= bb - 1;                                            // remove it
  //   }
  // ---------------------------------------------------------------------------

  // Knights: jump to any square in their attack table that doesn't hold one
  // of our own pieces. Start position: 4 moves. Kiwipete (White): 11.
  void generateKnightMoves(const Board& board, std::vector<Move>& moves)
  {
    Color us = board.sideToMove();
    Bitboard ownPieces = board.colorPieces(us);
    Bitboard knights = board.pieces(makePiece(Knight, us));

    // Outer loop: one round per knight
    while(knights)
    {
      Square from = static_cast<Square>(std::countr_zero(knights));

      // Squares this knight attacks, minus squares with our own pieces.
      // ~ownPieces = "everywhere except our pieces".
      Bitboard targets = knightAttacks[from] & ~ownPieces;

      // Inner loop: one move per target square
      while(targets)
      {
        Square to = static_cast<Square>(std::countr_zero(targets));

        // Our own pieces were already removed from `targets`, so any piece
        // still on `to` must be an enemy: that's a capture.
        std::uint8_t flag = (board.pieceOn(to) != none) ? Capture : Quiet;
        moves.push_back(Move{from, to, None, flag});

        targets &= targets - 1;
      }

      knights &= knights - 1;
    }
  }

  // King: the same as the knight, with the king's attack table (one step in
  // any direction). There's only one king, but the loop works for any number.
  // Then castling, at the end.
  // Start position: 0 moves. Kiwipete: White 4 (2 normal + e1g1 and e1c1).
  void generateKingMoves(const Board& board, std::vector<Move>& moves)
  {
    Color us = board.sideToMove();
    Bitboard ownPieces = board.colorPieces(us);
    Bitboard king = board.pieces(makePiece(King, us));

    while(king)
    {
      Square from = static_cast<Square>(std::countr_zero(king));

      Bitboard targets = kingAttacks[from] & ~ownPieces;

      while(targets)
      {
        Square to = static_cast<Square>(std::countr_zero(targets));

        std::uint8_t flag = (board.pieceOn(to) != none) ? Capture : Quiet;
        moves.push_back(Move{from, to, None, flag});

        targets &= targets - 1;
      }

      king &= king - 1;
    }

    // -------------------------------------------------------------------------
    // Castling
    //
    // The king moves two squares toward a rook, and the rook jumps over to the
    // other side of it. Only the KING's move is stored (e1g1, like UCI writes
    // it); the Castling flag tells the code that plays the move to move the
    // rook too.
    //
    // Each castle needs three things:
    //   1. The right still exists: the king and that rook haven't moved.
    //   2. Every square BETWEEN the king and the rook is empty.
    //   3. The king isn't attacked where it starts, passes through or lands
    //      (no castling out of, through or into check).
    //
    // In the long castles, b1 / b8 must be EMPTY but needn't be safe:
    // the rook passes over it, the king never does.
    // -------------------------------------------------------------------------

    std::uint8_t rights = board.castlingRights();

    if(us == White)
    {
      // White short: king e1 -> g1, rook h1 -> f1
      if((rights & wKingsideCastle)
         && board.pieceOn(f1) == none && board.pieceOn(g1) == none
         && !isSquareAttacked(board, e1, Black)
         && !isSquareAttacked(board, f1, Black)
         && !isSquareAttacked(board, g1, Black))
      {
        moves.push_back(Move{e1, g1, None, Castling});
      }

      // White long: king e1 -> c1, rook a1 -> d1
      if((rights & wQueensideCastle)
         && board.pieceOn(b1) == none && board.pieceOn(c1) == none && board.pieceOn(d1) == none
         && !isSquareAttacked(board, e1, Black)
         && !isSquareAttacked(board, d1, Black)
         && !isSquareAttacked(board, c1, Black))
      {
        moves.push_back(Move{e1, c1, None, Castling});
      }
    }
    else
    {
      // Black short: king e8 -> g8, rook h8 -> f8
      if((rights & bKingsideCastle)
         && board.pieceOn(f8) == none && board.pieceOn(g8) == none
         && !isSquareAttacked(board, e8, White)
         && !isSquareAttacked(board, f8, White)
         && !isSquareAttacked(board, g8, White))
      {
        moves.push_back(Move{e8, g8, None, Castling});
      }

      // Black long: king e8 -> c8, rook a8 -> d8
      if((rights & bQueensideCastle)
         && board.pieceOn(b8) == none && board.pieceOn(c8) == none && board.pieceOn(d8) == none
         && !isSquareAttacked(board, e8, White)
         && !isSquareAttacked(board, d8, White)
         && !isSquareAttacked(board, c8, White))
      {
        moves.push_back(Move{e8, c8, None, Castling});
      }
    }
  }

  // Pawns: pushes forward, captures diagonally, promotions and en passant.
  // Start position: 16 moves. Kiwipete: 8 for White, 8 for Black.
  // "1n5k/P7/8/8/8/8/8/K7 w - - 0 1": 8 (4 promotions by push + 4 by capture).
  // "rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3": 16, with en passant e5d6.
  void generatePawnMoves(const Board& board, std::vector<Move>& moves)
  {
    Color us = board.sideToMove();
    Color them = static_cast<Color>(us ^ 1);   // White 0 <-> Black 1
    Bitboard pawns = board.pieces(makePiece(Pawn, us));

    // Everything that depends on the color, worked out once:
    int forward = (us == White) ? 8 : -8;       // one rank = 8 squares; White goes up, Black down
    int startRank = (us == White) ? 1 : 6;      // rank 2 / rank 7, counting from 0
    int promoteRank = (us == White) ? 7 : 0;    // rank 8 / rank 1, counting from 0
    Square ep = board.enPassant();              // nosquare if there's no en passant square

    while(pawns)
    {
      Square from = static_cast<Square>(std::countr_zero(pawns));
      Square to = static_cast<Square>(from + forward);   // the square right in front

      // Captures: the two diagonal squares in front (from the pawn attack
      // table), kept only where an enemy piece stands.
      Bitboard captures = pawnAttacks[us][from] & board.colorPieces(them);

      while(captures)
      {
        Square captureSquare = static_cast<Square>(std::countr_zero(captures));

        // Capturing onto the last rank is also a promotion: 4 moves, one per piece
        if(rankOf(captureSquare) == promoteRank)
        {
          for(PieceType p : {Queen, Rook, Bishop, Knight})
            moves.push_back(Move{from, captureSquare, p, Capture});
        }
        else
        {
          moves.push_back(Move{from, captureSquare, None, Capture});
        }

        captures &= captures -1;
      }

      // En passant: right after an enemy pawn moves two squares, a pawn next to it
      // may capture it as if it had moved only one. It lands on the square the
      // enemy pawn skipped over (the en passant square, e.g. d6 after d7-d5).
      // That square is EMPTY, so the normal capture code above never finds it.
      // A pawn can take en passant if one of its diagonal squares IS that square.
      // (`ep` is read once, above the loop.)
      if(ep != nosquare)                                  // is there an en passant square at all?
      {
        if(pawnAttacks[us][from] & squareBB(ep))          // does this pawn attack it?
        {
          // Capture | EnPassant: when the move is played, the captured pawn is
          // removed from one rank BEHIND `to`, not from `to` itself.
          moves.push_back(Move{from, ep, None, Capture | EnPassant});
        }
      }

      // Pushes: only if the square in front is empty.
      // The double push is inside this `if` on purpose: a pawn can't jump
      // over a piece, so if the first square is blocked, both pushes are.
      if(board.pieceOn(to) == none)
      {
        // 1. The single push. It always happens when the square is empty.
        //    Reaching the last rank makes it a promotion: 4 moves instead of 1.
        //    Pushes never capture anything, so their flag is Quiet.
        if(rankOf(to) == promoteRank)
        {
          for(PieceType p : {Queen, Rook, Bishop, Knight})
            moves.push_back(Move{from, to, p, Quiet});
        }
        else
        {
          moves.push_back(Move{from, to, None, Quiet});
        }

        // 2. The double push: an EXTRA move (not instead of the single push),
        //    only from the starting rank, only if the second square is empty too.
        //    It can never reach the last rank, so no promotion check is needed.
        if(rankOf(from) == startRank)
        {
          Square to2 = static_cast<Square>(from + 2 * forward);
          if(board.pieceOn(to2) == none)
            moves.push_back(Move{from, to2, None, DoublePush});
        }
      }

      pawns &= pawns - 1;
    }
  }

  // ---------------------------------------------------------------------------
  // Sliders: bishops, rooks and queens.
  // The same as the knight, with one difference: a slider stops at the first
  // piece in its way, so its attacks depend on where ALL pieces are.
  // That's why they use board.occupied() (both colors). The slider's attack set
  // includes the blocking piece's square; & ~ownPieces then removes it if it's
  // ours, and keeps it (as a capture) if it's an enemy.
  // ---------------------------------------------------------------------------

  // Bishops: diagonals. Start position: 0. Kiwipete: White 11, Black 8.
  void generateBishopMoves(const Board& board, std::vector<Move>& moves)
  {
    Color us = board.sideToMove();
    Bitboard ownPieces = board.colorPieces(us);
    Bitboard bishops = board.pieces(makePiece(Bishop, us));

    // Outer loop: one round per bishop
    while(bishops)
    {
      Square from = static_cast<Square>(std::countr_zero(bishops));

      // Squares this bishop attacks (sliding until it hits a piece),
      // minus squares with our own pieces.
      Bitboard targets = bishopAttacks(from, board.occupied()) & ~ownPieces;

      // Inner loop: one move per target square
      while(targets)
      {
        Square to = static_cast<Square>(std::countr_zero(targets));

        // Our own pieces were already removed from `targets`, so any piece
        // still on `to` must be an enemy: that's a capture.
        std::uint8_t flag = (board.pieceOn(to) != none) ? Capture : Quiet;
        moves.push_back(Move{from, to, None, flag});

        targets &= targets - 1;
      }

      bishops &= bishops - 1;
    }
  }

  // Rooks: straight lines. Start position: 0. Kiwipete: White 5, Black 9.
  // Castling is a king move, so it isn't generated here.
  void generateRookMoves(const Board& board, std::vector<Move>& moves)
  {
    Color us = board.sideToMove();
    Bitboard ownPieces = board.colorPieces(us);
    Bitboard rooks = board.pieces(makePiece(Rook, us));

    // Outer loop: one round per rook
    while(rooks)
    {
      Square from = static_cast<Square>(std::countr_zero(rooks));

      // Squares this rook attacks (sliding until it hits a piece),
      // minus squares with our own pieces.
      Bitboard targets = rookAttacks(from, board.occupied()) & ~ownPieces;

      // Inner loop: one move per target square
      while(targets)
      {
        Square to = static_cast<Square>(std::countr_zero(targets));

        // Our own pieces were already removed from `targets`, so any piece
        // still on `to` must be an enemy: that's a capture.
        std::uint8_t flag = (board.pieceOn(to) != none) ? Capture : Quiet;
        moves.push_back(Move{from, to, None, flag});

        targets &= targets - 1;
      }

      rooks &= rooks - 1;
    }
  }

  // Queens: rook + bishop lines together. Start position: 0. Kiwipete: White 9, Black 4.
  void generateQueenMoves(const Board& board, std::vector<Move>& moves)
  {
    Color us = board.sideToMove();
    Bitboard ownPieces = board.colorPieces(us);
    Bitboard queens = board.pieces(makePiece(Queen, us));

    // Outer loop: one round per queen
    while(queens)
    {
      Square from = static_cast<Square>(std::countr_zero(queens));

      // Squares this queen attacks (sliding until it hits a piece),
      // minus squares with our own pieces.
      Bitboard targets = queenAttacks(from, board.occupied()) & ~ownPieces;

      // Inner loop: one move per target square
      while(targets)
      {
        Square to = static_cast<Square>(std::countr_zero(targets));

        // Our own pieces were already removed from `targets`, so any piece
        // still on `to` must be an enemy: that's a capture.
        std::uint8_t flag = (board.pieceOn(to) != none) ? Capture : Quiet;
        moves.push_back(Move{from, to, None, flag});

        targets &= targets - 1;
      }

      queens &= queens - 1;
    }
  }
}
