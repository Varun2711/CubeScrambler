#include <cstdlib>
#include "Scrambler.h"

// ============================================================================
// Scramble Generation
// ============================================================================

void Scrambler::generateMoves(int c) {
    moves.clear();
    currentStep = 0;

    // Track the two preceding moves to enforce WCA non-redundancy constraints.
    int prevAxis = -1;
    int prevLayer = -2;
    int secondPrevAxis = -1;
    int currAxis = 0;
    int currLayer = 1;

    std::uniform_int_distribution<int> axisDist(0, 2);
    std::uniform_int_distribution<int> layerDist(0, 1);
    std::uniform_int_distribution<int> turnDist(0, 2);

    for (int i = 0; i < c; ++i) {
        int qt = turnDist(rng);
        do {
            currAxis = axisDist(rng);
            // Sample outer layers uniformly: 0 -> -1 (L/D/B), 1 -> +1 (R/U/F)
            currLayer = (layerDist(rng) == 0) ? -1 : 1;
        // Reject: (1) turning the exact same face twice in a row (e.g., R R'), and
        // (2) three consecutive moves along the same axis (e.g., R L R), since opposite faces commute.
        } while ((currAxis == prevAxis && currLayer == prevLayer) || (currAxis == prevAxis && currAxis == secondPrevAxis));
        secondPrevAxis = prevAxis;
        prevAxis = currAxis;
        prevLayer = currLayer;

        // Map random turn index `qt` (0, 1, 2) to right-hand-rule quarterTurns:
        // qt == 0 -> -currLayer (face clockwise), qt == 1 -> +currLayer (face counter-clockwise),
        // qt == 2 -> -2 * currLayer (180-degree double turn).
        moves.push_back(Move{currAxis, currLayer, (qt == 0) ? -currLayer : (qt == 1) ? +currLayer : -2 * currLayer});
    }
}

// ============================================================================
// Step Navigation
// ============================================================================

bool Scrambler::stepForward(Move &outMove) {
    if (currentStep == static_cast<int>(moves.size())) {
        return false;
    }

    // Emit the move at `currentStep`, then advance the cursor.
    outMove = moves[currentStep];
    ++currentStep;

    return true;
}

bool Scrambler::stepBackward(Move &outMove) {
    if (currentStep == 0) {
        return false;
    }

    // Rewind the cursor and negate `quarterTurns` so the renderer animates the exact inverse turn.
    --currentStep;
    Move m = moves[currentStep];
    outMove = Move{m.axis, m.layer, -m.quarterTurns};



    return true;
}

// ============================================================================
// Notation Formatting & Cursor Accessors
// ============================================================================

std::string Scrambler::moveToString(const Move &move) {
    std::string moveString = "";

    // Map (axis, layer) to standard WCA face letters: +X=R, -X=L, +Y=U, -Y=D, +Z=F, -Z=B.
    switch (move.axis) {
        case 0:
            moveString += (move.layer == 1) ? "R" : "L";
            break;
        case 1:
            moveString += (move.layer == 1) ? "U" : "D";
            break;
        case 2:
            moveString += (move.layer == 1) ? "F" : "B";
            break;
    }

    // Append "2" for 180-degree turns, or "'" for counter-clockwise turns (right-hand rule sign matches layer).
    moveString += (std::abs(move.quarterTurns) == 2) ? "2" : "";
    moveString += (move.layer == move.quarterTurns) ? "'" : "";


    return moveString;
}

std::string Scrambler::getScrambleString() {
    std::string res = "";

    for (const Move& move: moves) {
        std::string moveStr = moveToString(move);
        res.append(moveStr);
        res.append(" ");
    }

    if (!res.empty()) {
        res.pop_back(); // Trim trailing space
    }
    return res;
}


void Scrambler::resetSteps() {
    currentStep = 0;
}

int Scrambler::getCurrentStep() const {
    return currentStep;
}
