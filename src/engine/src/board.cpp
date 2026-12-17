// Silly Engine
// Copyright (c) 2026 SillyCatDevelopment.
// Created by Murder.
//
// This file is part of Silly Engine, licensed under the GNU GPL v3 or later
// with additional terms. See the LICENSE and NOTICE files for details.

// The Board's functions: changing pieces, printing, and reading/writing FEN.

// `module;` starts the global module fragment: the only place where old-style
// #includes can go in a module file. <cassert> is needed for assert(), which
// is a macro and so doesn't come with `import std;`.
module;

#include <cassert>

module sillyengine.core;

namespace sillyengine
{
  // ---------------------------------------------------------------------------
  // Changing the pieces
  // These two are the ONLY functions that change m_bitboards and m_mailbox,
  // so the two can never disagree.
  // ---------------------------------------------------------------------------

  // Puts a piece on an empty square: sets its bit and fills its mailbox slot.
  void Board::putPiece(Piece piece, Square square)
  {
    assert(m_mailbox[square] == none);   // stops the program (Debug builds) if the square is taken
    setBit(m_bitboards[piece], square);
    m_mailbox[square] = piece;
  }

  // Removes whatever piece is on a square. The mailbox tells us which piece
  // it is, so we know which bitboard to clear.
  void Board::removePiece(Square square)
  {
    assert(m_mailbox[square] != none);
    Piece piece = m_mailbox[square];
    clearBit(m_bitboards[piece], square);
    m_mailbox[square] = none;
  }

  // Empties the board and resets the state. Called before loading a FEN.
  void Board::clear()
  {
    m_bitboards.fill(0);
    m_mailbox.fill(none);

    m_sideToMove = Color::White;
    m_castlingRights = 0;   // an empty board has no castling rights
    m_enPassant = Square::nosquare;
    m_halfmoveClock = 0;
    m_fullmoveClock = 1;
  }

  // ---------------------------------------------------------------------------
  // Printing
  // ---------------------------------------------------------------------------

  // Prints the board as letters (uppercase = white, lowercase = black,
  // . = empty), then the side to move, castling, en passant and clocks.
  void Board::printBoard()
  {
    // Ranks go 7 down to 0 because the terminal prints top to bottom and
    // rank 8 belongs at the top. Files go a to h, left to right.
    for(int r = 7; r >= 0; r--)
    {
      char toPrint;

      // Rank label at the start of the row
      switch (r)
      {
        case 7 : toPrint = '8'; break;
        case 6 : toPrint = '7'; break;
        case 5 : toPrint = '6'; break;
        case 4 : toPrint = '5'; break;
        case 3 : toPrint = '4'; break;
        case 2 : toPrint = '3'; break;
        case 1 : toPrint = '2'; break;
        case 0 : toPrint = '1'; break;
      }
      std::print("{} ", toPrint);
      for(int f = 0; f <= 7; f++)
      {
        // Look up the piece on this square in the mailbox and pick its letter
        Square square = makeSquare(f, r);
        switch(m_mailbox[square])
        {
          case wPawn : toPrint = 'P'; break;
          case wKnight : toPrint = 'N'; break;
          case wBishop : toPrint = 'B'; break;
          case wRook : toPrint = 'R'; break;
          case wQueen : toPrint = 'Q'; break;
          case wKing : toPrint = 'K'; break;

          case bPawn : toPrint = 'p'; break;
          case bKnight : toPrint = 'n'; break;
          case bBishop : toPrint = 'b'; break;
          case bRook : toPrint = 'r'; break;
          case bQueen : toPrint = 'q'; break;
          case bKing : toPrint = 'k'; break;

          default : toPrint = '.'; break;
        }
        std::print("{} ", toPrint);
      }
      std::print("\n");   // end of the row
    }
    std::print("\n");
    std::println("  a b c d e f g h");
    std::print("\n");

    // The status line is built up piece by piece in sToPrint
    std::string sToPrint;
    std::string casted;

    if(m_sideToMove == Color::White)
      casted = "White ";
    else
      casted = "Black ";
    sToPrint += "Side: " + casted;

    // One case per combination of the 4 castling flags (bit 0 = K, 1 = Q, 2 = k, 3 = q)
    switch(m_castlingRights)
    {
      case 0b0000 : casted = "- "; break;
      case 0b0001 : casted = "K "; break;
      case 0b0010 : casted = "Q "; break;
      case 0b0011 : casted = "KQ "; break;
      case 0b0100 : casted = "k "; break;
      case 0b0101 : casted = "Kk "; break;
      case 0b0110 : casted = "Qk "; break;
      case 0b0111 : casted = "KQk "; break;
      case 0b1000 : casted = "q "; break;
      case 0b1001 : casted = "Kq "; break;
      case 0b1010 : casted = "Qq "; break;
      case 0b1011 : casted = "KQq "; break;
      case 0b1100 : casted = "kq "; break;
      case 0b1101 : casted = "Kkq "; break;
      case 0b1110 : casted = "Qkq "; break;
      case 0b1111 : casted = "KQkq "; break;
    }

    sToPrint += "Castling: " + casted;

    // En passant square as a name like "e3": file 4 -> 'a' + 4 = 'e',
    // rank 2 -> '1' + 2 = '3'. The casts are needed because 'a' + 4 is an int.
    std::string ep = "-";
    if(m_enPassant != nosquare)
    {
      ep = static_cast<char>('a' + fileOf(m_enPassant));
      ep += static_cast<char>('1' + rankOf(m_enPassant));
    }
    sToPrint += "En passant: " + ep + " ";

    std::print("{}Clocks: {} {}", sToPrint, m_halfmoveClock, m_fullmoveClock);
    std::print("\n");
  }

  // ---------------------------------------------------------------------------
  // FEN
  // A FEN is 6 fields separated by spaces, e.g.
  // rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1
  // pieces / side to move / castling / en passant / halfmove clock / fullmove number
  // ---------------------------------------------------------------------------

  // Sets up the board from a FEN string.
  void Board::loadFEN(std::string FEN)
  {
    clear();

    // Split the FEN into its 6 fields: each >> reads up to the next space.
    // For the ints, >> also turns the text "12" into the number 12.
    std::istringstream in{std::string{FEN}};
    std::string pieces, side, castling, enPassant;
    int halfmove = 0, fullmove = 1;

    in >> pieces >> side >> castling >> enPassant >> halfmove >> fullmove;

    // Debug output: shows the 6 fields (remove once you trust the parser)
    std::println("Pieces: {} Side: {} Castling: {} En Passant: {} Halfmove: {} Fullmove: {} ", pieces, side, castling, enPassant, halfmove, fullmove);

    // Field 1: pieces. Like a finger on the board, start at a8 (top left)
    // and move along as each character is read.
    int file = 0, rank = 7;

    for(char c : pieces)
    {
      if(c == '/')                     // next rank: one down, back to file a
      {
        rank--;
        file = 0;
      }
      else if(c >= '1' && c <= '8')    // a digit: skip that many empty squares
        file += (c - '0');             // '3' - '0' = 3
      else                             // a piece letter: put it here, move one right
      {
        // The letter's position in this string IS its Piece value
        constexpr std::string_view pieceChars = ".PNBRQK??pnbrqk";
        auto index = pieceChars.find(c);           // 'N' → 2, 'n' → 10
        Piece piece = static_cast<Piece>(index);

        putPiece(piece, makeSquare(file, rank));
        file++;
      }
    }

    // Field 2: side to move
    if(side == "w")
      m_sideToMove = White;
    else if(side == "b")
      m_sideToMove = Black;

    // Field 3: castling. Start from 0 (clear() did that) and add one flag
    // per letter. "-" adds nothing.
    for(char c : castling)
    {
      switch(c)
      {
        case 'K' : m_castlingRights |= wKingsideCastle; break;
        case 'Q' : m_castlingRights |= wQueensideCastle; break;
        case 'k' : m_castlingRights |= bKingsideCastle; break;
        case 'q' : m_castlingRights |= bQueensideCastle; break;
        default : break;
      }
    }

    // Field 4: en passant square, e.g. "e3": letter -> file, digit -> rank
    if(enPassant == "-")
      m_enPassant = nosquare;
    else
    {
      int f = enPassant[0] - 'a';
      int r = enPassant[1] - '1';
      m_enPassant = makeSquare(f, r);
    }

    // Fields 5 and 6: the clocks (already read as numbers)
    m_halfmoveClock = halfmove;
    m_fullmoveClock = fullmove;
  }

  // Describes the current position as a FEN string: loadFEN in reverse.
  // Test: loadFEN(x) then toFEN() should give back exactly x.
  std::string Board::toFEN() const
  {
    constexpr std::string_view pieceChars = ".PNBRQK??pnbrqk";
    std::string fen;

    // 1. Pieces: rank 8 down to rank 1, a to h
    for(int r = 7; r >= 0; r--)
    {
      int empty = 0;   // empty squares seen in a row, written as one digit
      for(int f = 0; f <= 7; f++)
      {
        Piece piece = m_mailbox[makeSquare(f, r)];
        if(piece == none)
        {
          empty++;
          continue;
        }
        if(empty > 0)
        {
          fen += static_cast<char>('0' + empty);
          empty = 0;
        }
        fen += pieceChars[piece];   // Piece value -> its letter
      }
      if(empty > 0)
        fen += static_cast<char>('0' + empty);
      if(r > 0)
        fen += '/';
    }

    // 2. Side to move
    fen += (m_sideToMove == White) ? " w " : " b ";

    // 3. Castling rights
    std::string castling;
    // Test each flag with & (the same mask idea as testBit)
    if(m_castlingRights & wKingsideCastle)  castling += 'K';
    if(m_castlingRights & wQueensideCastle) castling += 'Q';
    if(m_castlingRights & bKingsideCastle)  castling += 'k';
    if(m_castlingRights & bQueensideCastle) castling += 'q';
    fen += castling.empty() ? "-" : castling;

    // 4. En passant square
    fen += ' ';
    if(m_enPassant == nosquare)
      fen += '-';
    else
    {
      fen += static_cast<char>('a' + fileOf(m_enPassant));
      fen += static_cast<char>('1' + rankOf(m_enPassant));
    }

    // 5 and 6. Clocks
    fen += std::format(" {} {}", m_halfmoveClock, m_fullmoveClock);

    return fen;
  }

  // All pieces of one color in one bitboard: the six bitboards of that color
  // ORed together (OR keeps every 1 from any of them).
  // Move generation uses it to stop pieces landing on their own side.
  Bitboard Board::colorPieces(Color color) const
  {
    if(color == White)
      return pieces(wPawn) | pieces(wKnight) | pieces(wBishop)
      | pieces(wRook) | pieces(wQueen) | pieces(wKing);
    else
      return pieces(bPawn) | pieces(bKnight) | pieces(bBishop)
      | pieces(bRook) | pieces(bQueen) | pieces(bKing);
  }

  // ---------------------------------------------------------------------------
  // Bitboard helpers
  // All three start from a "marker": 1ULL << square is a number with only that
  // square's bit on. (1ULL, not 1: a plain 1 is 32 bits and breaks above h4.)
  // ---------------------------------------------------------------------------

  // Turns a square's bit on: OR with the marker.
  void Board::setBit(Bitboard& bitboard, Square square)
  {
    bitboard |= (1ULL << square);
  }

  // Turns a square's bit off: AND with the flipped marker (~), which has every
  // bit on except this one.
  void Board::clearBit(Bitboard& bitboard, Square square)
  {
    bitboard &= ~(1ULL << square);
  }

  // Is a square's bit on? Slide it down to bit 0, then keep only bit 0 with & 1.
  bool Board::testBit(Bitboard bitboard, Square square)
  {
    return (bitboard >> square) & 1;
  }

  // Prints any bitboard as an 8x8 grid: 1 = bit on, . = off. Same layout as
  // printBoard (rank 8 at the top). Very handy for checking attack tables.
  void Board::printBitboard(Bitboard bitboard)
  {
    for(int r = 7; r >= 0; r--)
    {
      for(int f = 0; f <= 7; f++)
      {
        Square square = makeSquare(f, r);
        char toPrint = testBit(bitboard, square) ? '1' : '.';
        std::print("{}", toPrint);
      }
      std::print("\n");
    }
    std::print("\n");
  }

  // ---------------------------------------------------------------------------
  // Mailbox helpers
  // ---------------------------------------------------------------------------

  // Rebuilds the whole mailbox from the bitboards (16 x 64 checks, so slow).
  // Not needed in normal play, since putPiece/removePiece keep both in sync.
  // Useful as a debug check: build a mailbox this way and compare it with the real one.
  void Board::updateMailbox()
  {
    m_mailbox.fill(none);
    for(std::size_t i = 0; i < 16; i++)
    {
      Piece piece = static_cast<Piece>(i);   // slot i holds the bitboard of piece i

      for(int s = 0; s < 64; s++)
      {
        Square square = static_cast<Square>(s);
        if(testBit(m_bitboards[i], square))
          m_mailbox[square] = piece;
      }
    }
  }

  // Prints the mailbox as letters, with no labels or state line.
  void Board::printMailbox()
  {
    for(int r = 7; r >= 0; r--)
    {
      for(int f = 0; f <= 7; f++)
      {
        Square square = makeSquare(f, r);
        char toPrint;
        switch(m_mailbox[square])
        {
          case wPawn : toPrint = 'P'; break;
          case wKnight : toPrint = 'N'; break;
          case wBishop : toPrint = 'B'; break;
          case wRook : toPrint = 'R'; break;
          case wQueen : toPrint = 'Q'; break;
          case wKing : toPrint = 'K'; break;

          case bPawn : toPrint = 'p'; break;
          case bKnight : toPrint = 'n'; break;
          case bBishop : toPrint = 'b'; break;
          case bRook : toPrint = 'r'; break;
          case bQueen : toPrint = 'q'; break;
          case bKing : toPrint = 'k'; break;

          default : toPrint = '.'; break;
        }

        std::print("{}", toPrint);
      }
      std::print("\n");
    }
    std::print("\n");
  }
}
