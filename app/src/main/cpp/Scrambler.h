#pragma once

/**
 * Scrambler.h
 * WCA-style Rubik's Cube scramble sequence generator and bidirectional step cursor.
 * Owns the generated Move list and tracks playback position (`currentStep`).
 */

#include <vector>
#include <random>
#include <string>
#include "CubieMesh.h"

/**
 * Generates random non-redundant scramble sequences and manages forward/backward
 * stepping for interactive playback.
 */
class Scrambler {
public:

    Scrambler() : rng(std::random_device{}()) {}

    // Generates `c` valid scramble moves (default 20), clears prior history, and resets `currentStep` to 0.
    void generateMoves(int c = 20);

    // Returns the full space-separated WCA notation string (e.g., "R U' F2 ...").
    std::string getScrambleString();

    // Advances `currentStep` by 1 and writes the move to `outMove`; returns false if already at the end.
    bool stepForward(Move& outMove);

    // Rewinds `currentStep` by 1 and writes the inverted move (negated `quarterTurns`) to `outMove`;
    // returns false if already at step 0.
    bool stepBackward(Move& outMove);

    // Resets the playback cursor `currentStep` back to 0 without regenerating `moves`.
    void resetSteps();

    // Returns the number of moves applied so far (0..moves.size()).
    int getCurrentStep() const;


private:
    std::vector<Move> moves; // Ordered sequence of scramble moves
    int currentStep = 0;     // Index of the next move to execute on stepForward()

    std::mt19937 rng;        // Mersenne Twister PRNG seeded once at construction

    // Formats a Move into standard Singmaster/WCA notation ("R", "U'", "F2", etc.).
    std::string moveToString(const Move& move);
};