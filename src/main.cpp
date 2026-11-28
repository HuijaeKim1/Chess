#include <iostream>
#include <cstdint>
#include <vector>
#include <chrono>
#include <array>
#include "Board.hpp"
#include "MoveGenerator.hpp"

// Perft: Recursively explore all possible legal moves
uint64_t perft(const Board& board, int depth){

    // Base case
    if (depth == 0){
        return 1;
    }

    uint64_t nodes = 0;

    std::vector<Move> legalMoves = MoveGenerator::generateLegalMoves(board);

    // Optimize: At depth 1, return the number of legal moves directly
    if (depth == 1){
        return legalMoves.size();
    }

    // Loop through all legalMoves
    for (const auto& move : legalMoves){
        Board tempBoard = board;

        // Execute the move
        tempBoard.makeMove(move, false);

        // Recursively count child nodes
        nodes += perft(tempBoard, depth - 1);
    }

    return nodes;
}

int main(){
    Board board;

    // Established perft results for the starting position
    const std::array<uint64_t, 6> expected = {
        1,
        20,
        400,
        8902,
        197281,
        4865609
    };

    int passed = 0;
    int failed = 0;

    // Test depths 1 through 5
    for (int depth = 1; depth <= 5; depth++){

        // Start measuring execution time
        auto start = std::chrono::steady_clock::now();

        // Count all legal move sequences
        uint64_t nodes = perft(board, depth);

        // Stop measuring execution time
        auto end = std::chrono::steady_clock::now();

        // Calculate elapsed time in seconds
        std::chrono::duration<double> elapsed = end - start;

        bool correct = nodes == expected[depth];

        std::cout << depth << ". " << (correct ? "PASS" : "FAIL") << "\n";
        std::cout << "Depth: " << depth << "\n";
        std::cout << "Expected: " << expected[depth] << "\n";
        std::cout << "Actual: " << nodes << "\n";
        std::cout << "Time: " << elapsed.count() << " seconds\n\n";

        if (correct){
            passed++;
        }
        else{
            failed++;
        }
    }

    std::cout << "Test Results\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    return failed == 0 ? 0 : 1;
}