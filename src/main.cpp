#include <iostream>
#include <string>
#include <vector>
#include "Board.hpp"
#include "Move.hpp"
#include "MoveGenerator.hpp"

int passed = 0;
int failed = 0;
int testNumber = 0;

// Print numbered test results
void check(bool condition, const char* description){
    testNumber++;

    if (condition){
        std::cout << testNumber << ". PASS: " << description << "\n";
        passed++;
    }
    else{
        std::cout << testNumber << ". FAIL: " << description << "\n";
        failed++;
    }
}

// Execute one complete knight movement cycle
void knightCycle(Board& board){
    board.makeMove(Move(7, 6, 5, 5));
    board.makeMove(Move(0, 6, 2, 5));
    board.makeMove(Move(5, 5, 7, 6));
    board.makeMove(Move(2, 5, 0, 6));
}

// Create a board containing only two kings
Board createKingsOnlyBoard(){
    Board board;
    board.clear();

    board.setPiece(7, 4, Piece(PieceType::King, Color::White));
    board.setPiece(0, 4, Piece(PieceType::King, Color::Black));

    return board;
}

// Test initial position serialization
void testInitialPosition(){
    Board board;

    std::string key = board.getPositionKey();

    std::string expected =
        "rnbqkbnr"
        "pppppppp"
        "........"
        "........"
        "........"
        "........"
        "PPPPPPPP"
        "RNBQKBNR"
        "wKQkq--";

    check(key.length() == 71, "Position key contains 71 characters");

    check(key == expected, "Starting position key is correctly serialized");

    check(board.getPositionCount() == 1, "Starting position is recorded once");

    check(!MoveGenerator::isThreefoldRepetition(board), "No initial threefold repetition");

    check(!MoveGenerator::isFivefoldRepetition(board), "No initial fivefold repetition");
}

// Test changes in piece placement
void testPiecePlacement(){
    Board board;

    std::string original = board.getPositionKey();

    board.makeMove(Move(6, 4, 4, 4));

    check(board.getPositionKey() != original, "Moving a piece changes position key");

    check(board.getPositionCount() == 1, "New position has an occurrence count of one");

    check(board.getPositionKey()[36] == 'P', "Moved white pawn is serialized correctly");

    check(board.getPositionKey()[52] == '.', "Original pawn square is serialized as empty");
}

// Test current turn serialization
void testCurrentTurn(){
    Board board = createKingsOnlyBoard();

    std::string whiteKey = board.getPositionKey();

    check(whiteKey[64] == 'w', "White turn is serialized correctly");

    board.makeMove(Move(7, 4, 7, 5));

    // Restore piece placement without changing the turn
    board.setPiece(7, 5, Piece());
    board.setPiece(7, 4, Piece(PieceType::King, Color::White));

    std::string blackKey = board.getPositionKey();

    check(blackKey[64] == 'b', "Black turn is serialized correctly");

    check(whiteKey.substr(0, 64) == blackKey.substr(0, 64) &&
          whiteKey != blackKey,
          "Identical pieces with different turns produce different keys");
}

// Test repetition thresholds
void testRepetition(){
    Board board;

    std::string initialKey = board.getPositionKey();

    knightCycle(board);

    check(board.getPositionKey() == initialKey, "Knight cycle restores initial position key");

    check(board.getPositionCount() == 2, "Second occurrence is correctly counted");

    check(!MoveGenerator::isThreefoldRepetition(board), "Two occurrences do not trigger threefold");

    knightCycle(board);

    check(board.getPositionCount() == 3, "Third occurrence is correctly counted");

    check(MoveGenerator::isThreefoldRepetition(board), "Threefold repetition detected at exactly three");

    check(!MoveGenerator::isFivefoldRepetition(board), "Three occurrences do not trigger fivefold");

    knightCycle(board);

    check(board.getPositionCount() == 4, "Fourth occurrence is correctly counted");

    check(MoveGenerator::isThreefoldRepetition(board), "Threefold remains true at four occurrences");

    check(!MoveGenerator::isFivefoldRepetition(board), "Four occurrences do not trigger fivefold");

    knightCycle(board);

    check(board.getPositionCount() == 5, "Fifth occurrence is correctly counted");

    check(MoveGenerator::isFivefoldRepetition(board), "Fivefold repetition detected at exactly five");

    knightCycle(board);

    check(board.getPositionCount() == 6, "Sixth occurrence is correctly counted");

    check(MoveGenerator::isThreefoldRepetition(board) && MoveGenerator::isFivefoldRepetition(board),
          "Both repetition thresholds remain true beyond five occurrences");
}

// Test that half-move counter does not affect position keys
void testHalfMoveCounter(){
    Board board;

    std::string original = board.getPositionKey();

    knightCycle(board);

    check(board.getHalfMoveCounter() == 4, "Half-move counter increases during knight cycle");

    check(board.getPositionKey() == original, "Half-move counter does not affect position key");
}

// Test that castling rights affect the position key
void testCastlingRights(){
    Board board;

    // Clear space for rook movement
    board.setPiece(6, 7, Piece());
    board.setPiece(1, 7, Piece());

    std::string original = board.getPositionKey();

    // Move both kingside rooks out and back
    board.makeMove(Move(7, 7, 6, 7));
    board.makeMove(Move(0, 7, 1, 7));
    board.makeMove(Move(6, 7, 7, 7));
    board.makeMove(Move(1, 7, 0, 7));

    std::string updated = board.getPositionKey();

    check(original.substr(0, 64) == updated.substr(0, 64), "Rook cycle restores identical piece placement");

    check(!board.canCastleKingside(Color::White), "White kingside castling right is revoked");

    check(!board.canCastleKingside(Color::Black), "Black kingside castling right is revoked");

    check(original != updated, "Different castling rights produce different position keys");

    check(updated.substr(65, 4) == "-Q-q", "Castling rights are serialized correctly");
}

// Test unavailable en passant target
void testUnavailableEnPassant(){
    Board board;

    // White moves e2 to e4
    board.makeMove(Move(6, 4, 4, 4));

    check(board.getEnPassantRow() == 5 && board.getEnPassantCol() == 4,
          "Double pawn movement creates en passant target");

    // No black pawn can capture en passant
    check(board.getPositionKey().substr(69, 2) == "--",
          "Unavailable en passant capture is excluded from position key");
}

// Test available white en passant capture
void testWhiteEnPassant(){
    Board board = createKingsOnlyBoard();

    board.setPiece(3, 4, Piece(PieceType::Pawn, Color::White));
    board.setPiece(1, 3, Piece(PieceType::Pawn, Color::Black));

    // Switch to Black
    board.makeMove(Move(7, 4, 7, 5));

    // Black moves d7 to d5
    board.makeMove(Move(1, 3, 3, 3));

    check(board.getPositionKey().substr(69, 2) == "23",
          "Legal white en passant target is included in key");

    std::string original = board.getPositionKey();

    // White declines en passant
    board.makeMove(Move(7, 5, 7, 4));

    check(board.getPositionKey().substr(69, 2) == "--",
          "Expired en passant target is excluded from key");

    check(board.getPositionKey() != original, "Position key changes after en passant expires");
}

// Test available black en passant capture
void testBlackEnPassant(){
    Board board = createKingsOnlyBoard();

    board.setPiece(4, 3, Piece(PieceType::Pawn, Color::Black));
    board.setPiece(6, 4, Piece(PieceType::Pawn, Color::White));

    board.makeMove(Move(6, 4, 4, 4));

    check(board.getPositionKey().substr(69, 2) == "54",
          "Legal black en passant target is included in key");
}

// Test illegal en passant due to king safety
void testPinnedEnPassant(){
    Board board;
    board.clear();

    // White king on h5
    board.setPiece(3, 7, Piece(PieceType::King, Color::White));

    // Black king on h8
    board.setPiece(0, 7, Piece(PieceType::King, Color::Black));

    // Black rook on a5
    board.setPiece(3, 0, Piece(PieceType::Rook, Color::Black));

    // White pawn on e5 and black pawn on d7
    board.setPiece(3, 4, Piece(PieceType::Pawn, Color::White));
    board.setPiece(1, 3, Piece(PieceType::Pawn, Color::Black));

    // Temporary knight movement to switch turns
    board.setPiece(7, 1, Piece(PieceType::Knight, Color::White));
    board.makeMove(Move(7, 1, 5, 2));

    // Black moves d7 to d5
    board.makeMove(Move(1, 3, 3, 3));

    check(board.getEnPassantRow() == 2 && board.getEnPassantCol() == 3,
          "Pinned en passant position still has a stored target");

    check(board.getPositionKey().substr(69, 2) == "--",
          "Illegal en passant capture is excluded from position key");
}

// Test identical positions with expired en passant availability
void testEnPassantPositionDifference(){
    Board board = createKingsOnlyBoard();

    board.setPiece(3, 4, Piece(PieceType::Pawn, Color::White));
    board.setPiece(1, 3, Piece(PieceType::Pawn, Color::Black));

    board.makeMove(Move(7, 4, 7, 5));
    board.makeMove(Move(1, 3, 3, 3));

    std::string availableKey = board.getPositionKey();

    // Move both kings out and back
    board.makeMove(Move(7, 5, 7, 4));
    board.makeMove(Move(0, 4, 0, 5));
    board.makeMove(Move(7, 4, 7, 5));
    board.makeMove(Move(0, 5, 0, 4));

    std::string expiredKey = board.getPositionKey();

    check(availableKey.substr(0, 69) == expiredKey.substr(0, 69),
          "Piece placement, turn, and castling rights are restored");

    check(availableKey != expiredKey,
          "Legal en passant availability distinguishes otherwise identical positions");

    check(board.getPositionCount() == 1,
          "Position without en passant is counted separately");
}

// Test disabled history tracking
void testDisabledHistoryTracking(){
    Board board;

    board.makeMove(Move(7, 6, 5, 5), false);

    check(board.getPositionCount() == 0, "Untracked move does not record new position");

    check(board.getPiece(5, 5).type == PieceType::Knight,
          "Untracked move still executes correctly");

    check(board.getCurrentTurn() == Color::Black,
          "Untracked move still switches turns");
}

// Test board copying
void testBoardCopy(){
    Board board;

    knightCycle(board);

    Board copy = board;

    check(copy.getPositionCount() == 2, "Board copy preserves position history");

    knightCycle(copy);

    check(copy.getPositionCount() == 3, "Copied board independently records repetitions");

    check(board.getPositionCount() == 2, "Copied board does not modify original history");

    check(!MoveGenerator::isThreefoldRepetition(board) &&
          MoveGenerator::isThreefoldRepetition(copy),
          "Repetition detection is independent between board copies");
}

// Test legal move generation
void testLegalMoveGeneration(){
    Board board;

    knightCycle(board);

    std::string original = board.getPositionKey();
    int originalCount = board.getPositionCount();

    auto moves = MoveGenerator::generateLegalMoves(board);

    check(moves.size() == 20, "Starting piece placement still has 20 legal moves");

    check(board.getPositionKey() == original, "Legal move generation preserves position key");

    check(board.getPositionCount() == originalCount, "Legal move generation preserves history count");
}

// Test history clearing
void testClearAndReset(){
    Board board;

    knightCycle(board);
    knightCycle(board);

    check(board.getPositionCount() == 3, "Three repetitions recorded before reset");

    board.reset();

    check(board.getPositionCount() == 1, "Reset records starting position exactly once");

    check(!MoveGenerator::isThreefoldRepetition(board), "Reset removes previous repetition status");

    board.clear();

    check(board.getPositionCount() == 0, "Clear removes all recorded positions");

    board.reset();

    check(board.getPositionCount() == 1, "New game begins with clean position history");
}

int main(){
    testInitialPosition();
    testPiecePlacement();
    testCurrentTurn();
    testRepetition();
    testHalfMoveCounter();
    testCastlingRights();
    testUnavailableEnPassant();
    testWhiteEnPassant();
    testBlackEnPassant();
    testPinnedEnPassant();
    testEnPassantPositionDifference();
    testDisabledHistoryTracking();
    testBoardCopy();
    testLegalMoveGeneration();
    testClearAndReset();

    std::cout << "\nTest Results\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";
    std::cout << "Total: " << testNumber << "\n";

    return failed == 0 ? 0 : 1;
}