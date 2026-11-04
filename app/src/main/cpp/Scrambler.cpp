#include <cmath>
#include "Scrambler.h"


void Scrambler::generateMoves(int c) {
    moves.clear();
    currentStep = 0;

    int prevAxis = -1;
    int prevLayer = -2;
    int secondPrevAxis = -1;
    int currAxis, currLayer;

    std::uniform_int_distribution axisDist(0,2);
    std::uniform_int_distribution layerDist(-1, 1);
    std::uniform_int_distribution turnDist(0, 2);

    for (int i=0; i < c; ++i) {
        int qt = turnDist(rng);
        do {
            currAxis = axisDist(rng);
            currLayer = (layerDist(rng) == 0) ? -1 : 1;
        } while ((currAxis == prevAxis && currLayer == prevLayer) || (currAxis == prevAxis && currAxis == secondPrevAxis));
        secondPrevAxis = prevAxis;
        prevAxis = currAxis;
        prevLayer = currLayer;

        moves.push_back(Move{currAxis, currLayer, (qt == 0)? -currLayer : (qt == 1)? +currLayer : -2*currLayer});
    }
}

bool Scrambler::stepForward(Move &outMove) {
    if (currentStep == static_cast<int>(moves.size())) {
        return false;
    }

    // make the outMove point to the move in current step
    // increment step and return true;
    outMove = moves[currentStep];
    ++currentStep;

    return true;
}

bool Scrambler::stepBackward(Move &outMove) {
    if (currentStep == 0) {
        return false;
    }

    // decrement step, then make the outMove point to the move in current step
    // and return true
    --currentStep;
    Move m = moves[currentStep];
    outMove = Move{m.axis, m.layer, -m.quarterTurns};



    return true;
}

std::string Scrambler::moveToString(const Move &move) {
    std::string moveString = "";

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

    res.pop_back(); // remove extra space
    return res;
}


void Scrambler::resetSteps() {
    currentStep = 0;
}

int Scrambler::getCurrentStep() const {
    return currentStep;
}
