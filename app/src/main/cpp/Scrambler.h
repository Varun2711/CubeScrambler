#pragma once

#include <vector>
#include <random>
#include <string>
#include "CubieMesh.h"

class Scrambler {
public:

    Scrambler() : rng(std::random_device{}()) {}

    // generate 20 moves which scramble the rubik's cube and then load then onto moves vector
    void generateMoves(int c = 20);

    // return a space separated string of all the moves
    std::string getScrambleString();

    // step forward from the current step; returns false if at final step
    bool stepForward(Move& outMove);

    // step backwards from the current step; returns false if at the first step
    bool stepBackward(Move& outMove);

    // set the currentStep to 0
    void resetSteps();

    // getter for currentStep variable
    int getCurrentStep() const;


private:
    std::vector<Move> moves;
    int currentStep = 0;

    std::mt19937 rng;

    std::string moveToString(const Move& move);
};