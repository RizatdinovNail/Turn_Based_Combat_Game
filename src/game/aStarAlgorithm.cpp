#include "aStarAlgorithm.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <tuple>
#include <vector>

aStarAlgorithm::aStarAlgorithm(int rows, int cols)
    : ROW(rows), COL(cols)
{
    if (ROW <= 0 || COL <= 0)
        throw std::invalid_argument("A* grid dimensions must be positive");
}

bool aStarAlgorithm::isValid(int row, int col) const
{
    return row >= 0 && row < ROW && col >= 0 && col < COL;
}

bool aStarAlgorithm::isUnBlocked(int cell_id) const
{
    return cell_id != 5;
}

int aStarAlgorithm::calculateHValue(int row, int col, Position dest) const
{
    return std::abs(row - dest.first) + std::abs(col - dest.second);
}

std::vector<aStarAlgorithm::Position> aStarAlgorithm::aStarSearch(
    const std::vector<std::vector<int>> &grid,
    Position src,
    Position dest) const
{
    if (static_cast<int>(grid.size()) != ROW)
        throw std::invalid_argument("Grid row count does not match A* dimensions");

    for (const auto &row : grid)
    {
        if (static_cast<int>(row.size()) != COL)
            throw std::invalid_argument("Grid column count does not match A* dimensions");
    }

    if (!isValid(src.first, src.second) || !isValid(dest.first, dest.second))
        throw std::out_of_range("A* source or destination is outside the grid");

    if (!isUnBlocked(grid[src.first][src.second]) ||
        !isUnBlocked(grid[dest.first][dest.second]))
        return {};

    const int infinity = std::numeric_limits<int>::max();
    std::vector<std::vector<int>> gScore(ROW, std::vector<int>(COL, infinity));
    std::vector<std::vector<Position>> parent(
        ROW, std::vector<Position>(COL, Position{-1, -1}));

    using QueueEntry = std::tuple<int, int, int, int>; // f, g, row, col
    std::priority_queue<
        QueueEntry,
        std::vector<QueueEntry>,
        std::greater<QueueEntry>>
        openSet;

    gScore[src.first][src.second] = 0;
    openSet.emplace(
        calculateHValue(src.first, src.second, dest),
        0,
        src.first,
        src.second);

    constexpr std::array<int, 4> rowStep{-1, 1, 0, 0};
    constexpr std::array<int, 4> colStep{0, 0, -1, 1};

    while (!openSet.empty())
    {
        const auto [estimatedTotal, currentG, row, col] = openSet.top();
        openSet.pop();

        if (currentG != gScore[row][col])
            continue;

        if (Position{row, col} == dest)
        {
            std::vector<Position> path;
            Position current = dest;

            while (current != src)
            {
                path.push_back(current);
                current = parent[current.first][current.second];

                if (current.first == -1)
                    return {};
            }

            path.push_back(src);
            std::reverse(path.begin(), path.end());
            return path;
        }

        for (std::size_t direction = 0; direction < rowStep.size(); ++direction)
        {
            const int nextRow = row + rowStep[direction];
            const int nextCol = col + colStep[direction];

            if (!isValid(nextRow, nextCol) ||
                !isUnBlocked(grid[nextRow][nextCol]))
                continue;

            const int tentativeG = currentG + 1;
            if (tentativeG >= gScore[nextRow][nextCol])
                continue;

            gScore[nextRow][nextCol] = tentativeG;
            parent[nextRow][nextCol] = {row, col};

            const int f = tentativeG + calculateHValue(nextRow, nextCol, dest);
            openSet.emplace(f, tentativeG, nextRow, nextCol);
        }
    }

    return {};
}