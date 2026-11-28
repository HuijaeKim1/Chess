#include <iostream>
#include "Board.hpp"
#include "Move.hpp"
#include "MoveGenerator.hpp"
#include "GameStatus.hpp"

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

// Create a board containing only two kings
Board createKingsOnlyBoard(){
    Board board;
    board.clear();

    board.setPiece(7, 4, Piece(PieceType::King, Color::White));
    board.setPiece(0, 4, Piece(PieceType::King, Color::Black));

    return board;
}

// Execute one complete knight cycle
void knightCycle(Board& board, bool trackHistory = true){
    board.makeMove(Move(7, 6, 5, 5), trackHistory);
    board.makeMove(Move(0, 6, 2, 5), trackHistory);
    board.makeMove(Move(5, 5, 7, 6), trackHistory);
    board.makeMove(Move(2, 5, 0, 6), trackHistory);
}

// Test starting position
void testStartingPosition(){
    Board board;

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "Starting position is ongoing");

    check(!MoveGenerator::canClaimDraw(board),
          "Draw cannot be claimed at starting position");
}

// Test check without checkmate
void testCheck(){
    Board board = createKingsOnlyBoard();

    board.setPiece(3, 4, Piece(PieceType::Rook, Color::Black));

    check(MoveGenerator::isInCheck(board, Color::White),
          "White king is in check");

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "Check without checkmate does not end the game");

    check(!MoveGenerator::canClaimDraw(board),
          "Being in check alone does not allow a draw claim");
}

// Test White winning by checkmate
void testWhiteWins(){
    Board board;
    board.clear();

    board.setPiece(0, 7, Piece(PieceType::King, Color::Black));
    board.setPiece(2, 6, Piece(PieceType::King, Color::White));
    board.setPiece(1, 5, Piece(PieceType::Queen, Color::White));

    // White delivers checkmate
    board.makeMove(Move(1, 5, 1, 6));

    check(MoveGenerator::getGameStatus(board) == GameStatus::WhiteWins,
          "White wins when Black is checkmated");

    check(!MoveGenerator::canClaimDraw(board),
          "Black cannot claim a draw after checkmate");
}

// Test Black winning by checkmate
void testBlackWins(){
    Board board;
    board.clear();

    board.setPiece(7, 7, Piece(PieceType::King, Color::White));
    board.setPiece(5, 6, Piece(PieceType::King, Color::Black));
    board.setPiece(6, 6, Piece(PieceType::Queen, Color::Black));

    check(MoveGenerator::getGameStatus(board) == GameStatus::BlackWins,
          "Black wins when White is checkmated");

    check(!MoveGenerator::canClaimDraw(board),
          "White cannot claim a draw after checkmate");
}

// Test Fool's Mate
void testFoolsMate(){
    Board board;

    board.makeMove(Move(6, 5, 5, 5));
    board.makeMove(Move(1, 4, 3, 4));
    board.makeMove(Move(6, 6, 4, 6));

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "Game remains ongoing before final checkmating move");

    board.makeMove(Move(0, 3, 4, 7));

    check(MoveGenerator::getGameStatus(board) == GameStatus::BlackWins,
          "Fool's Mate produces BlackWins");
}

// Test stalemate
void testStalemate(){
    Board board;
    board.clear();

    board.setPiece(7, 7, Piece(PieceType::King, Color::White));
    board.setPiece(5, 6, Piece(PieceType::King, Color::Black));
    board.setPiece(6, 5, Piece(PieceType::Queen, Color::Black));

    check(MoveGenerator::getGameStatus(board) == GameStatus::DrawStalemate,
          "Stalemate returns correct draw status");

    check(!MoveGenerator::canClaimDraw(board),
          "A draw cannot be claimed after stalemate");
}

// Test insufficient material
void testInsufficientMaterial(){
    Board board = createKingsOnlyBoard();

    check(MoveGenerator::getGameStatus(board) == GameStatus::DrawInsufficientMaterial,
          "King vs King automatically draws");

    check(!MoveGenerator::canClaimDraw(board),
          "Insufficient material does not require a draw claim");

    // Add a bishop
    board.setPiece(5, 2, Piece(PieceType::Bishop, Color::White));

    check(MoveGenerator::getGameStatus(board) == GameStatus::DrawInsufficientMaterial,
          "King and bishop vs King automatically draws");

    // Add a knight
    board.setPiece(5, 5, Piece(PieceType::Knight, Color::White));

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "Bishop and knight provide sufficient material");
}

// Test threefold repetition
void testThreefoldRepetition(){
    Board board;

    knightCycle(board);

    check(board.getPositionCount() == 2,
          "Position has occurred twice");

    check(!MoveGenerator::canClaimDraw(board),
          "Two occurrences do not allow a draw claim");

    knightCycle(board);

    check(board.getPositionCount() == 3,
          "Position has occurred three times");

    check(MoveGenerator::canClaimDraw(board),
          "Threefold repetition allows a draw claim");

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "Threefold repetition does not automatically end the game");

    knightCycle(board);

    check(MoveGenerator::canClaimDraw(board),
          "Four occurrences still allow a draw claim");

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "Fourfold repetition does not automatically end the game");
}

// Test fivefold repetition
void testFivefoldRepetition(){
    Board board;

    for (int i = 0; i < 4; i++){
        knightCycle(board);
    }

    check(board.getPositionCount() == 5,
          "Position has occurred five times");

    check(MoveGenerator::getGameStatus(board) == GameStatus::DrawFivefoldRepetition,
          "Fivefold repetition automatically ends the game");

    check(!MoveGenerator::canClaimDraw(board),
          "Fivefold repetition does not require a draw claim");
}

// Test 50-move rule
void testFiftyMoveRule(){
    Board board;

    // Disable repetition tracking to isolate the half-move counter
    for (int i = 0; i < 24; i++){
        knightCycle(board, false);
    }

    check(board.getHalfMoveCounter() == 96,
          "Half-move counter reaches 96");

    check(!MoveGenerator::canClaimDraw(board),
          "Draw cannot be claimed before 100 half-moves");

    knightCycle(board, false);

    check(board.getHalfMoveCounter() == 100,
          "Half-move counter reaches 100");

    check(MoveGenerator::canClaimDraw(board),
          "50-move rule allows a draw claim");

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "50-move rule does not automatically end the game");

    // Move a pawn to reset the counter
    board.makeMove(Move(6, 4, 4, 4));

    check(!MoveGenerator::canClaimDraw(board),
          "Pawn movement removes the 50-move draw claim");
}

// Test 75-move rule
void testSeventyFiveMoveRule(){
    Board board;

    // Disable repetition tracking to isolate the 75-move rule
    for (int i = 0; i < 37; i++){
        knightCycle(board, false);
    }

    check(board.getHalfMoveCounter() == 148,
          "Half-move counter reaches 148");

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "Game remains ongoing before 150 half-moves");

    board.makeMove(Move(7, 6, 5, 5), false);

    check(board.getHalfMoveCounter() == 149,
          "Half-move counter reaches 149");

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "Game remains ongoing at 149 half-moves");

    board.makeMove(Move(0, 6, 2, 5), false);

    check(board.getHalfMoveCounter() == 150,
          "Half-move counter reaches 150");

    check(MoveGenerator::getGameStatus(board) == GameStatus::DrawSeventyFiveMoveRule,
          "75-move rule automatically ends the game");

    check(!MoveGenerator::canClaimDraw(board),
          "75-move draw does not require a claim");
}

// Test checkmate precedence over the 75-move rule
void testCheckmatePrecedence(){
    Board board;

    for (int i = 0; i < 37; i++){
        knightCycle(board, false);
    }

    // Remove pieces without resetting the half-move counter
    for (int row = 0; row < 8; row++){
        for (int col = 0; col < 8; col++){
            board.setPiece(row, col, Piece());
        }
    }

    // Set up a position where White can deliver checkmate
    board.setPiece(0, 7, Piece(PieceType::King, Color::Black));
    board.setPiece(2, 6, Piece(PieceType::King, Color::White));
    board.setPiece(1, 4, Piece(PieceType::Queen, Color::White));

    // White queen moves to f7
    board.makeMove(Move(1, 4, 1, 5), false);

    // Temporarily restore a non-stalemated position for Black
    board.setPiece(0, 7, Piece());
    board.setPiece(0, 0, Piece(PieceType::King, Color::Black));

    // Black makes a quiet move
    board.makeMove(Move(0, 0, 0, 1), false);

    // Construct the checkmated position at the threshold
    board.setPiece(0, 1, Piece());
    board.setPiece(0, 7, Piece(PieceType::King, Color::White));

    board.setPiece(2, 6, Piece(PieceType::King, Color::Black));
    board.setPiece(1, 5, Piece());
    board.setPiece(1, 6, Piece(PieceType::Queen, Color::Black));

    check(board.getHalfMoveCounter() == 150,
          "Checkmate precedence test reaches 150 half-moves");

    check(MoveGenerator::isCheckmate(board),
          "Current position is checkmate");

    check(MoveGenerator::isSeventyFiveMoveRule(board),
          "75-move threshold is also reached");

    check(MoveGenerator::getGameStatus(board) == GameStatus::BlackWins,
          "Checkmate takes precedence over 75-move draw");

    check(!MoveGenerator::canClaimDraw(board),
          "Checkmated player cannot claim a draw at threshold");
}

// Test resetting a completed game
void testReset(){
    Board board;

    for (int i = 0; i < 4; i++){
        knightCycle(board);
    }

    check(MoveGenerator::getGameStatus(board) == GameStatus::DrawFivefoldRepetition,
          "Game ends before reset");

    board.reset();

    check(MoveGenerator::getGameStatus(board) == GameStatus::Ongoing,
          "Reset restores ongoing game status");

    check(!MoveGenerator::canClaimDraw(board),
          "Reset removes previous draw claims");
}

// Test board preservation
void testBoardPreservation(){
    Board board;

    knightCycle(board);
    knightCycle(board);

    std::string originalKey = board.getPositionKey();
    int originalCount = board.getPositionCount();
    int originalHalfMoves = board.getHalfMoveCounter();

    MoveGenerator::getGameStatus(board);
    MoveGenerator::canClaimDraw(board);

    check(board.getPositionKey() == originalKey,
          "Game-state detection preserves position key");

    check(board.getPositionCount() == originalCount,
          "Game-state detection preserves repetition history");

    check(board.getHalfMoveCounter() == originalHalfMoves,
          "Game-state detection preserves half-move counter");
}

int main(){
    testStartingPosition();
    testCheck();
    testWhiteWins();
    testBlackWins();
    testFoolsMate();
    testStalemate();
    testInsufficientMaterial();
    testThreefoldRepetition();
    testFivefoldRepetition();
    testFiftyMoveRule();
    testSeventyFiveMoveRule();
    testCheckmatePrecedence();
    testReset();
    testBoardPreservation();

    std::cout << "\nTest Results\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";
    std::cout << "Total: " << testNumber << "\n";

    return failed == 0 ? 0 : 1;
}