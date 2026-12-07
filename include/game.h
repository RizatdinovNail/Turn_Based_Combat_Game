#pragma once
#include <vector>
#include <cstddef>
#include "raylib.h"
#include "players.cpp"
#include "tile.h"
#include <memory>
#include "behaviourTree.h"

struct TileInstance
{
    size_t protoIdx = 0;
    Vector3 position{0.0f, 0.0f, 0.0f};
    float scale = 1.3f;
    int damage = 0;
};

enum class AimDir
{
    None,
    Up,
    Down,
    Left,
    Right
};

class Game
{
public:
    Game(int gridSize, float gridSpacing);
    ~Game();

    Game(const Game &) = delete;
    Game &operator=(const Game &) = delete;

    void Run();
    void DrawUI();
    bool ShouldExit() const { return shouldExit; }

    void Stop();

private:
    int grid_size = 0;
    float grid_spacing = 1.0f;
    float grid_offset = 0.0f;
    float min_bound = 0.0f;
    float max_bound = 0.0f;
    bool isJumping = false;
    bool isAttacking = false;
    int chosingIndex = 0;
    int hoveredCellIdx = -1;
    int chosenStep = 0;
    AimDir lastAimDir = AimDir::None;
    Texture2D texture{};
    Texture2D player_texture{};
    bool isGameFinished = false;
    bool isClassSelection = true;
    int humanClassChoice = 0;
    int aiClassChoice = 1;
    size_t selectedAttackIndex = 0;
    std::vector<Tile> tilePrototypes;
    std::vector<TileInstance> gridCells;

    HumanPlayer humanPlayer;
    AIPlayer aiPlayer;

    bool isCleanedUp = false;

    std::vector<Tile> GetAllTiles();
    void BuildGrid();
    void DrawMap() const;

    void InitPlayers();
    void SetUpPlayer(Player &player);
    void ShowPlayers() const;

    void HandleInput();
    void TryMoveHuman(float dx, float dz);
    bool IsWithinBounds(float coord) const;
    bool TryGetCellIndex(Vector3 worldPos, size_t &outIdx) const;
    void ChoseGridCell(bool, bool);
    bool MoveAIAlongPath();
    bool MoveAIAwayFromPlayer();
    void InitBlackboard();
    bool shouldExit = false;
    void ResetGame();
    std::unique_ptr<Node> aiBehaviourTree;
    Blackboard aiBlackboard;
    std::unique_ptr<Node> BuildBehaviourTree();
};