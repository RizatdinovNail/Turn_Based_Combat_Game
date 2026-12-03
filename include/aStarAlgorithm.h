#pragma once

class aStarAlgorithm
{
public:
    aStarAlgorithm(int, int);

private:
    int ROW, COL;
    struct cell
    {
        int parent_i, parent_j;
        double f, g, h;
    };

    typedef pair<int, int> Pair;
    typedef pair<double, pair<int, int>> pPair;
    bool isValid(int, int);
    bool isUnBlocked(int, int, int);
    bool isDestination(int, int, Pair);
    double calculateHValue(int, int, Pair);
    void tracePath(cell, Pair);
    void aStarSearch(int, Pair, Pair);
};