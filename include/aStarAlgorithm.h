#pragma once

#include <utility>
#include <vector>

class aStarAlgorithm
{
public:
    using Position = std::pair<int, int>;

    aStarAlgorithm(int rows, int cols);

    std::vector<Position> aStarSearch(
        const std::vector<std::vector<int>> &grid,
        Position src,
        Position dest) const;

private:
    int ROW;
    int COL;

    bool isValid(int row, int col) const;
    bool isUnBlocked(int cell_id) const;
    int calculateHValue(int row, int col, Position dest) const;
};