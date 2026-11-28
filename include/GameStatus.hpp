#pragma once

enum class GameStatus {
    Ongoing,
    WhiteWins,
    BlackWins,
    DrawStalemate,
    DrawInsufficientMaterial,
    DrawSeventyFiveMoveRule,
    DrawFivefoldRepetition,
    DrawClaimed
};