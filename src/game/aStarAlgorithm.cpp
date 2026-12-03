#include <bits/stdc++.h>
#include "aStarAlgorithm.h"
#include <iostream>

aStarAlgorithm::aStarAlgorithm(int row, int col) : ROW(row), COL(col) {}

bool aStarAlgorithm::isValid(int row, int col)
{
    return (row >= 0) && (row < ROW) && (col >= 0) && (col < COL);
}

bool isUnBlocked(int grid[][COL], int row, int col)
{
}