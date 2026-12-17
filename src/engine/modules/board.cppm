// Silly Engine
// Copyright (c) 2026 SillyCatDevelopment.
// Created by Murder.
//
// This file is part of Silly Engine, licensed under the GNU GPL v3 or later
// with additional terms. See the LICENSE and NOTICE files for details.

// The Board: one chess position. It stores where every piece is, in two
// forms that always agree, plus the rest of the game state (side to move,
// castling rights, en passant square and the move clocks).

export module sillyengine.core:board;

import std;

import :types;

export namespace sillyengine
{
  class Board
  {
  public:
    // Constructor: starts as an empty board. Use loadFEN to set up a position.
    Board() = default;

    // Board functions
    void clear();                               // empty board, state reset
    void putPiece(Piece piece, Square square);  // square must be empty
    void removePiece(Square square);            // square must hold a piece
    void loadFEN(std::string FEN);              // set up a position from FEN
    std::string toFEN() const;                  // describe the position as FEN

    // Print Functions (for debugging)
    void printBoard();                          // pieces as letters + state
    void printBitboard(Bitboard bitboard);      // any bitboard as 1s and dots
    void printMailbox();                        // the mailbox, without labels

    // Getters: let code outside the class (like move generation) read the board.
    // `const` = they only read, never change anything.
    Bitboard colorPieces(Color color) const;   // all pieces of one color
    Bitboard occupied() const { return colorPieces(White) | colorPieces(Black); }   // every piece, both colors
    Color sideToMove() const { return m_sideToMove; }
    Piece pieceOn(Square square) const { return m_mailbox[square]; }   // none if empty
    Square enPassant() const { return m_enPassant; }
    std::uint8_t castlingRights() const { return m_castlingRights; }

    // All squares holding this piece, e.g. pieces(wKnight).
    Bitboard pieces(Piece piece) const { return m_bitboards[piece]; }

  private:
    // The pieces, stored two ways. They must always agree, so only
    // putPiece and removePiece are allowed to change them.
    //
    // m_bitboards: one bitboard per piece, indexed by the Piece value
    // (slots 0, 7, 8 and 15 stay unused). Answers "where are the white knights?"
    Bitboards<16> m_bitboards{};

    // m_mailbox: one Piece per square, indexed by the Square value
    // (none = empty). Answers "what is on e4?"
    std::array<Piece, 64> m_mailbox{};

    // State data: everything else a position needs (the same things a FEN stores)
    Color m_sideToMove = Color::White;
    std::uint8_t m_castlingRights = 0b1111;     // CastlingRights flags; all four by default
    Square m_enPassant = Square::nosquare;      // the square behind a pawn that just moved two
    int m_halfmoveClock = 0;                    // moves since the last capture or pawn move (50-move rule)
    int m_fullmoveClock = 1;                    // starts at 1, +1 after each Black move

    // Bitboard functions: turn a square's bit on, off, or read it.
    // setBit and clearBit take a reference (&) because they change the bitboard.
    void setBit(Bitboard& bitboard, Square square);
    void clearBit(Bitboard& bitboard, Square square);
    bool testBit(Bitboard bitboard, Square square);

    // Mailbox functions
    void updateMailbox();                       // rebuild the mailbox from the bitboards (debug check)
  };
}
