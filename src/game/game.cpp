#include "game.h"
#include "concretePlayerStates.h"
#include "aStarAlgorithm.h"
#include "consumables.h"
#include <array>
#include "tiles.cpp"
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>

Game::Game(int gridSize, float gridSpacing)
    : grid_size(gridSize),
      grid_spacing(gridSpacing),
      grid_offset((static_cast<float>(gridSize) * gridSpacing) * 0.5f - (gridSpacing * 0.5f)),
      min_bound(-grid_offset),
      max_bound(grid_offset)
{
    texture = LoadTexture("assets/textures/dungeon_texture.png");
    player_texture = LoadTexture("assets/textures/boardgame_bits_texture.png");

    tilePrototypes = GetAllTiles();
    for (Tile &proto : tilePrototypes)
    {
        proto.AddTexture(texture);
    }

    BuildGrid();
    InitPlayers();

    InitBlackboard();

    aiBehaviourTree = BuildBehaviourTree();
}

Game::~Game()
{
    Stop();
}

void Game::InitBlackboard()
{
    aiBlackboard.isLowHp = [this]()
    {
        if (aiPlayer.hp <= aiPlayer.DEFAULT_HP / 2)
            return aiPlayer.UseConsumable(1);

        return false;
    };

    auto distanceToHuman = [this]() -> int
    {
        size_t aiIndex = 0;
        size_t humanIndex = 0;

        if (!TryGetCellIndex(aiPlayer.position, aiIndex) ||
            !TryGetCellIndex(humanPlayer.position, humanIndex))
            return -1;

        const int aiRow = static_cast<int>(aiIndex / grid_size);
        const int aiCol = static_cast<int>(aiIndex % grid_size);
        const int humanRow = static_cast<int>(humanIndex / grid_size);
        const int humanCol = static_cast<int>(humanIndex % grid_size);

        return std::abs(aiRow - humanRow) + std::abs(aiCol - humanCol);
    };

    aiBlackboard.attackPlayer = [this, distanceToHuman]()
    {
        if (aiPlayer.action_points <= 0 ||
            aiPlayer.player_class.attacks.empty())
            return Status::Failure;

        const int distance = distanceToHuman();
        if (distance < 0)
            return Status::Failure;

        const auto &attacks = aiPlayer.player_class.attacks;

        for (size_t i = 0; i < attacks.size(); ++i)
        {
            const Attack &attack = attacks[i];
            if (attack.type == Attack::MELEE && distance <= 1 && distance <= attack.range)
            {
                printf("Player used melee attack\n");
                return aiPlayer.AttackOponent(humanPlayer, i)
                           ? Status::Success
                           : Status::Failure;
            }
        }

        for (size_t i = 0; i < attacks.size(); ++i)
        {
            const Attack &attack = attacks[i];
            const int minDistance = (attack.range + 1) / 2;
            if (attack.type != Attack::MELEE && distance >= minDistance && distance <= attack.range)
            {
                printf("Player used ranged attack\n");
                return aiPlayer.AttackOponent(humanPlayer, i)
                           ? Status::Success
                           : Status::Failure;
            }
        }

        return Status::Failure;
    };
    aiBlackboard.moveTowardPlayer = [this, distanceToHuman](float)
    {
        bool hasMeleeAttack = false;
        int maxRangedRange = 0;

        for (const Attack &attack : aiPlayer.player_class.attacks)
        {
            if (attack.type == Attack::MELEE)
                hasMeleeAttack = true;
            else if (attack.range > maxRangedRange)
                maxRangedRange = attack.range;
        }

        const int distance = distanceToHuman();
        if (distance < 0)
            return Status::Failure;

        int minRangedDistance = (maxRangedRange + 1) / 2;
        if (minRangedDistance < 2)
            minRangedDistance = 2;

        if (!hasMeleeAttack)
        {
            if (distance < minRangedDistance || distance > maxRangedRange)
            {
                return MoveAIAwayFromPlayer()
                           ? Status::Success
                           : Status::Failure;
            }

            return Status::Failure;
        }

        return MoveAIAlongPath()
                   ? Status::Success
                   : Status::Failure;
    };
}

void Game::Run()
{

    DrawMap();
    ShowPlayers();
    if (!isGameFinished && !isClassSelection)
    {
        HandleInput();
        if (aiPlayer.getCurrentState() == &Play::getInstance())
        {
            const Status result = aiBehaviourTree->tick(aiBlackboard, GetFrameTime());

            if (result == Status::Failure)
            {
                aiBehaviourTree->reset();

                aiPlayer.setState(Pass::getInstance());
                aiPlayer.toggle();
                humanPlayer.toggle();
            }
        }
    }

    if (humanPlayer.hp <= 0 || aiPlayer.hp <= 0)
    {
        isGameFinished = true;
    }
}

std::vector<Tile> Game::GetAllTiles()
{
    return {
        Tile_A_Dirt(),
        Tile_B_Dirt(),
        Tile_C_Dirt(),
        Tile_D_Dirt(),
        Tile_Broken_A(),
        Tile_Broken_B(),
        Tile_Small(),
        Tile_Spikes()};
}

void Game::BuildGrid()
{
    gridCells.clear();
    if (grid_size <= 0 || tilePrototypes.empty())
        return;

    static std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<size_t> dist(0, tilePrototypes.size() - 1);

    const size_t totalTiles = static_cast<size_t>(grid_size) * static_cast<size_t>(grid_size);
    gridCells.resize(totalTiles);

    for (int i = 0; i < grid_size; ++i)
    {
        for (int j = 0; j < grid_size; ++j)
        {
            const size_t idx = static_cast<size_t>(i) * static_cast<size_t>(grid_size) + static_cast<size_t>(j);
            const size_t protoIdx = dist(rng);
            const Tile &proto = tilePrototypes[protoIdx];

            TileInstance cell;
            cell.protoIdx = protoIdx;
            cell.position = Vector3{
                static_cast<float>(i) * grid_spacing - grid_offset,
                0.0f,
                static_cast<float>(j) * grid_spacing - grid_offset};
            cell.scale = (proto.id == 5) ? 0.7f : 1.3f;

            cell.damage = (proto.id == 5) ? 10 : 0;

            gridCells[idx] = cell;
        }
    }
}

void Game::DrawMap() const
{
    for (const TileInstance &cell : gridCells)
    {
        const Tile &proto = tilePrototypes[cell.protoIdx];
        DrawModel(proto.model, cell.position, cell.scale, WHITE);
    }

    if ((isJumping || isAttacking) && hoveredCellIdx >= 0 &&
        static_cast<size_t>(hoveredCellIdx) < gridCells.size())
    {
        const TileInstance &target = gridCells[static_cast<size_t>(hoveredCellIdx)];
        const Vector3 highlightPos = {target.position.x, target.position.y + 0.05f, target.position.z};
        const Color highlightColor = isAttacking ? RED : GREEN;

        DrawCubeWires(highlightPos, grid_spacing * 0.95f, 0.25f, grid_spacing * 0.95f, highlightColor);
    }
}

void Game::InitPlayers()
{
    humanPlayer = HumanPlayer();
    humanPlayer.DEFAULT_POSITION = Vector3{grid_spacing * 0.5f, 0.0f, max_bound};
    SetUpPlayer(humanPlayer);
    if (!humanPlayer.player_class.attacks.empty())
        humanPlayer.chosen_attack = humanPlayer.player_class.attacks.front();
    humanPlayer.setState(Play::getInstance());

    aiPlayer = AIPlayer();
    aiPlayer.DEFAULT_POSITION = Vector3{grid_spacing * 0.5f, 0.0f, min_bound};
    SetUpPlayer(aiPlayer);
}

void Game::SetUpPlayer(Player &player)
{
    player.position = player.DEFAULT_POSITION;
    player.hp = player.DEFAULT_HP;
    player.ac = player.DEFAULT_AC;
    player.speed = player.DEFAULT_SPEED;
    player.action_points = player.player_class.DEFAULT_ACTION_POINTS;
    auto potion = std::make_shared<HealthPotion>();
    player.inventory.emplace(potion->id, ConsumableStack{potion, 2});
    for (int i = 0; i < player.model.materialCount; ++i)
    {
        SetMaterialTexture(&player.model.materials[i], MATERIAL_MAP_DIFFUSE, player_texture);
    }
}

void Game::ShowPlayers() const
{
    DrawModel(humanPlayer.model, humanPlayer.position, 3.0f, WHITE);
    DrawModel(aiPlayer.model, aiPlayer.position, 3.0f, WHITE);
}

void Game::HandleInput()
{
    if (humanPlayer.getCurrentState() != &Play::getInstance())
        return;

    switch (GetKeyPressed())
    {
    case KEY_DOWN:
        if (isJumping || isAttacking)
            ChoseGridCell(true, true);
        else
            TryMoveHuman(0.0f, grid_spacing);
        break;
    case KEY_UP:
        if (isJumping || isAttacking)
            ChoseGridCell(true, false);
        else
            TryMoveHuman(0.0f, -grid_spacing);
        break;
    case KEY_LEFT:
        if (isJumping || isAttacking)
            ChoseGridCell(false, false);
        else
            TryMoveHuman(-grid_spacing, 0.0f);
        break;
    case KEY_RIGHT:
        if (isJumping || isAttacking)
            ChoseGridCell(false, true);
        else
            TryMoveHuman(grid_spacing, 0.0f);
        break;
    case KEY_SPACE:
        isJumping = false;
        isAttacking = false;
        chosingIndex = 0;
        chosenStep = 0;
        hoveredCellIdx = -1;
        humanPlayer.setState(Pass::getInstance());
        humanPlayer.toggle();
        aiPlayer.setState(Play::getInstance());
        break;
    case KEY_J:
        if (isJumping)
        {
            isJumping = false;
            return;
        }

        isJumping = true;
        isAttacking = false;
        chosingIndex = 0;
        chosenStep = 0;
        hoveredCellIdx = -1;
        break;
    case KEY_Q:
        if (isAttacking)
        {
            isAttacking = false;
            return;
        }
        isJumping = false;
        isAttacking = true;
        chosingIndex = 0;
        chosenStep = 0;
        hoveredCellIdx = -1;
        break;
    case KEY_TAB:
    {
        const auto &attacks = humanPlayer.player_class.attacks;
        if (!attacks.empty())
        {
            selectedAttackIndex =
                (selectedAttackIndex + 1) % attacks.size();
            humanPlayer.chosen_attack = attacks[selectedAttackIndex];
        }
        break;
    }
    case KEY_C:
        isJumping = false;
        isAttacking = false;
        chosingIndex = 0;
        chosenStep = 0;
        hoveredCellIdx = -1;
        break;
    case KEY_ENTER:
        if (isJumping)
        {
            humanPlayer.Jump(gridCells[static_cast<size_t>(hoveredCellIdx)].position);
            humanPlayer.speed -= chosingIndex;
        }
        if (isAttacking)
        {
            size_t aiCellIndex = 0;
            const bool validTarget =
                hoveredCellIdx >= 0 &&
                static_cast<size_t>(hoveredCellIdx) < gridCells.size() &&
                TryGetCellIndex(aiPlayer.position, aiCellIndex) &&
                aiCellIndex == static_cast<size_t>(hoveredCellIdx);

            if (validTarget)
                humanPlayer.AttackOponent(aiPlayer, selectedAttackIndex);
            else
                std::cout << "There is no enemy in the selected cell.\n";
        }
        isJumping = false;
        isAttacking = false;
        chosingIndex = 0;
        chosenStep = 0;
        hoveredCellIdx = -1;
        break;
    case KEY_ONE:
        isJumping = false;
        isAttacking = false;
        humanPlayer.UseConsumable(1);
        break;
    default:
        break;
    }
}

bool Game::MoveAIAlongPath()
{
    std::vector<std::vector<int>> navGrid(
        grid_size, std::vector<int>(grid_size));

    for (int row = 0; row < grid_size; ++row)
    {
        for (int col = 0; col < grid_size; ++col)
        {
            const size_t index =
                static_cast<size_t>(row) * static_cast<size_t>(grid_size) +
                static_cast<size_t>(col);
            const TileInstance &cell = gridCells[index];
            navGrid[row][col] = tilePrototypes[cell.protoIdx].id;
        }
    }

    size_t aiIndex = 0;
    size_t humanIndex = 0;

    if (TryGetCellIndex(aiPlayer.position, aiIndex) &&
        TryGetCellIndex(humanPlayer.position, humanIndex) && aiPlayer.speed >= 5)
    {
        const int aiRow = static_cast<int>(aiIndex / static_cast<size_t>(grid_size));
        const int aiCol = static_cast<int>(aiIndex % static_cast<size_t>(grid_size));
        const int humanRow = static_cast<int>(humanIndex / static_cast<size_t>(grid_size));
        const int humanCol = static_cast<int>(humanIndex % static_cast<size_t>(grid_size));

        navGrid[aiRow][aiCol] = 1;

        const aStarAlgorithm pathfinder(grid_size, grid_size);
        const std::array<aStarAlgorithm::Position, 4> offsets{{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};

        std::vector<aStarAlgorithm::Position> bestPath;

        for (const auto &[rowOffset, colOffset] : offsets)
        {
            const int goalRow = humanRow + rowOffset;
            const int goalCol = humanCol + colOffset;

            if (goalRow < 0 || goalRow >= grid_size ||
                goalCol < 0 || goalCol >= grid_size ||
                navGrid[goalRow][goalCol] == 5)
            {
                continue;
            }

            const auto path = pathfinder.aStarSearch(
                navGrid, {aiRow, aiCol}, {goalRow, goalCol});

            if (!path.empty() &&
                (bestPath.empty() || path.size() < bestPath.size()))
            {
                bestPath = path;
            }
        }
        if (bestPath.size() < 2)
        {
            return false;
        }
        for (size_t step = 1;
             step < bestPath.size() && aiPlayer.speed >= 5;
             ++step)
        {
            const auto [previousRow, previousCol] = bestPath[step - 1];
            const auto [nextRow, nextCol] = bestPath[step];

            if (nextRow > previousRow)
                aiPlayer.MoveRight(grid_spacing);
            else if (nextRow < previousRow)
                aiPlayer.MoveLeft(grid_spacing);
            else if (nextCol > previousCol)
                aiPlayer.MoveDown(grid_spacing);
            else if (nextCol < previousCol)
                aiPlayer.MoveUp(grid_spacing);

            size_t cellIndex = 0;
            if (TryGetCellIndex(aiPlayer.position, cellIndex))
            {
                const TileInstance &cell = gridCells[cellIndex];
                if (cell.damage > 0)
                    aiPlayer.ReciveDamage(cell.damage);
            }
        }
        return true;
    }
    return false;
}

bool Game::MoveAIAwayFromPlayer()
{
    if (grid_size <= 0 || aiPlayer.speed < 5)
        return false;

    int maxRangedRange = 0;
    for (const Attack &attack : aiPlayer.player_class.attacks)
    {
        if (attack.type != Attack::MELEE &&
            attack.range > maxRangedRange)
        {
            maxRangedRange = attack.range;
        }
    }

    const int retreatDistance = maxRangedRange < 3 ? maxRangedRange : 3;
    if (retreatDistance < 2)
        return false;

    std::vector<std::vector<int>> navGrid(
        grid_size, std::vector<int>(grid_size));

    for (int row = 0; row < grid_size; ++row)
    {
        for (int col = 0; col < grid_size; ++col)
        {
            const size_t index =
                static_cast<size_t>(row) * static_cast<size_t>(grid_size) +
                static_cast<size_t>(col);
            const TileInstance &cell = gridCells[index];
            navGrid[row][col] = tilePrototypes[cell.protoIdx].id;
        }
    }

    size_t aiIndex = 0;
    size_t humanIndex = 0;
    if (!TryGetCellIndex(aiPlayer.position, aiIndex) ||
        !TryGetCellIndex(humanPlayer.position, humanIndex))
        return false;

    const int aiRow = static_cast<int>(aiIndex / static_cast<size_t>(grid_size));
    const int aiCol = static_cast<int>(aiIndex % static_cast<size_t>(grid_size));
    const int humanRow =
        static_cast<int>(humanIndex / static_cast<size_t>(grid_size));
    const int humanCol =
        static_cast<int>(humanIndex % static_cast<size_t>(grid_size));

    if (aiRow == humanRow && aiCol == humanCol)
        return false;

    navGrid[aiRow][aiCol] = 1;
    navGrid[humanRow][humanCol] = 5;

    const aStarAlgorithm pathfinder(grid_size, grid_size);
    std::vector<aStarAlgorithm::Position> bestPath;
    int minRangedDistance = (maxRangedRange + 1) / 2;
    if (minRangedDistance < 2)
        minRangedDistance = 2;
    for (int row = 0; row < grid_size; ++row)
    {
        for (int col = 0; col < grid_size; ++col)
        {
            const int distance =
                std::abs(row - humanRow) + std::abs(col - humanCol);

            if (distance < minRangedDistance ||
                distance > maxRangedRange ||
                navGrid[row][col] == 5)
                continue;

            const auto path = pathfinder.aStarSearch(
                navGrid, {aiRow, aiCol}, {row, col});

            if (!path.empty() &&
                (bestPath.empty() || path.size() < bestPath.size()))
            {
                bestPath = path;
            }
        }
    }

    if (bestPath.size() < 2)
        return false;

    for (size_t step = 1;
         step < bestPath.size() && aiPlayer.speed >= 5;
         ++step)
    {
        const auto [previousRow, previousCol] = bestPath[step - 1];
        const auto [nextRow, nextCol] = bestPath[step];

        if (nextRow > previousRow)
            aiPlayer.MoveRight(grid_spacing);
        else if (nextRow < previousRow)
            aiPlayer.MoveLeft(grid_spacing);
        else if (nextCol > previousCol)
            aiPlayer.MoveDown(grid_spacing);
        else if (nextCol < previousCol)
            aiPlayer.MoveUp(grid_spacing);

        size_t cellIndex = 0;
        if (TryGetCellIndex(aiPlayer.position, cellIndex))
        {
            const TileInstance &cell = gridCells[cellIndex];
            if (cell.damage > 0)
                aiPlayer.ReciveDamage(cell.damage);
        }
    }

    return true;
}

void Game::TryMoveHuman(float dx, float dz)
{
    const float nextX = humanPlayer.position.x + dx;
    const float nextZ = humanPlayer.position.z + dz;

    if (!IsWithinBounds(nextX) || !IsWithinBounds(nextZ))
        return;

    if (dx > 0.0f)
        humanPlayer.MoveRight(grid_spacing);
    else if (dx < 0.0f)
        humanPlayer.MoveLeft(grid_spacing);
    else if (dz > 0.0f)
        humanPlayer.MoveDown(grid_spacing);
    else if (dz < 0.0f)
        humanPlayer.MoveUp(grid_spacing);

    size_t cellIdx = 0;
    if (TryGetCellIndex(humanPlayer.position, cellIdx))
    {
        const TileInstance &steppedCell = gridCells[cellIdx];

        if (steppedCell.damage > 0)
        {
            humanPlayer.ReciveDamage(steppedCell.damage);
        }
    }
}

bool Game::IsWithinBounds(float coord) const
{
    const float eps = grid_spacing * 0.01f;
    return coord >= (min_bound - eps) && coord <= (max_bound + eps);
}

bool Game::TryGetCellIndex(Vector3 worldPos, size_t &outIdx) const
{
    const int i = static_cast<int>(std::round((worldPos.x + grid_offset) / grid_spacing));
    const int j = static_cast<int>(std::round((worldPos.z + grid_offset) / grid_spacing));
    if (i < 0 || i >= grid_size || j < 0 || j >= grid_size)
        return false;

    outIdx = static_cast<size_t>(i) * static_cast<size_t>(grid_size) + static_cast<size_t>(j);
    return true;
}

static AimDir ToAimDir(bool vertical, bool positive)
{
    if (vertical && !positive)
        return AimDir::Up;
    if (vertical && positive)
        return AimDir::Down;
    if (!vertical && !positive)
        return AimDir::Left;
    return AimDir::Right;
}

void Game::ChoseGridCell(bool vertical, bool positive)
{
    int range;
    if (isAttacking)
        range = humanPlayer.chosen_attack.range;
    else
        range = humanPlayer.speed / 5;

    if (range <= 0)
        return;

    const AimDir dir = ToAimDir(vertical, positive);
    if (dir != lastAimDir)
    {
        chosenStep = 0;
        lastAimDir = dir;
    }

    chosenStep = (chosenStep < range) ? (chosenStep + 1) : 1;

    const float offset = grid_spacing * static_cast<float>(chosenStep);
    Vector3 targetPos = humanPlayer.position;

    switch (dir)
    {
    case AimDir::Up:
        targetPos.z -= offset;
        break;
    case AimDir::Down:
        targetPos.z += offset;
        break;
    case AimDir::Left:
        targetPos.x -= offset;
        break;
    case AimDir::Right:
        targetPos.x += offset;
        break;
    case AimDir::None:
        return;
    }

    if (!IsWithinBounds(targetPos.x) || !IsWithinBounds(targetPos.z))
    {
        hoveredCellIdx = -1;
        chosenStep = 0;
        return;
    }

    size_t cellIdx = 0;
    if (TryGetCellIndex(targetPos, cellIdx))
    {
        hoveredCellIdx = static_cast<int>(cellIdx);
    }
}

std::unique_ptr<Node> Game::BuildBehaviourTree()
{
    std::vector<std::unique_ptr<Node>> choices;
    choices.push_back(std::make_unique<IsLowHp>());
    choices.push_back(std::make_unique<AttackAction>());
    choices.push_back(std::make_unique<MoveTowardPlayer>());

    return std::make_unique<Selector>(std::move(choices));
}

void Game::DrawUI()
{
    const int screenWidth = GetScreenWidth();
    const float margin = 24.0f;
    const float gap = 16.0f;
    const float panelWidth = (screenWidth - margin * 2.0f - gap) / 2.0f;
    const float panelHeight = 134.0f;
    const Color panelColor{34, 40, 52, 245};
    if (isClassSelection)
    {
        const int screenWidth = GetScreenWidth();
        const int screenHeight = GetScreenHeight();
        const char *classNames[] = {"Barbarian", "Fighter", "Wizard", "Paladin"};

        DrawRectangle(0, 0, screenWidth, screenHeight, Color{20, 24, 32, 245});
        DrawText("Choose Classes", screenWidth / 2 - 150, 100, 36, RAYWHITE);

        auto button = [](Rectangle bounds, const char *text)
        {
            const bool hovered =
                CheckCollisionPointRec(GetMousePosition(), bounds);

            DrawRectangleRounded(
                bounds, 0.18f, 8,
                hovered ? Color{82, 145, 220, 255}
                        : Color{60, 105, 170, 255});

            const int textWidth = MeasureText(text, 20);
            DrawText(text,
                     static_cast<int>(bounds.x + (bounds.width - textWidth) / 2),
                     static_cast<int>(bounds.y + 14),
                     20, RAYWHITE);

            return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        };

        auto drawPicker = [&](int y, const char *label, int &selection)
        {
            DrawText(label, screenWidth / 2 - 180, y + 10, 22, RAYWHITE);

            const Rectangle previous{screenWidth / 2 - 40.0f,
                                     static_cast<float>(y), 50.0f, 50.0f};
            const Rectangle next{screenWidth / 2 + 150.0f,
                                 static_cast<float>(y), 50.0f, 50.0f};

            if (button(previous, "<"))
                selection = (selection + 3) % 4;

            if (button(next, ">"))
                selection = (selection + 1) % 4;

            DrawText(classNames[selection], screenWidth / 2 + 25, y + 14,
                     20, RAYWHITE);
        };

        drawPicker(230, "Player", humanClassChoice);
        drawPicker(320, "AI", aiClassChoice);

        const Rectangle start{screenWidth / 2.0f - 90.0f,
                              screenHeight - 170.0f, 180.0f, 55.0f};

        if (button(start, "Start Battle"))
        {
            auto makeClass = [](int choice) -> PlayerClass
            {
                switch (choice)
                {
                case 0:
                    return Barbarian();
                case 1:
                    return Fighter();
                case 2:
                    return Wizard();
                case 3:
                    return Paladin();
                default:
                    throw std::logic_error("Invalid class selection");
                }
            };

            humanPlayer.player_class = makeClass(humanClassChoice);
            aiPlayer.player_class = makeClass(aiClassChoice);

            humanPlayer.inventory.clear();
            aiPlayer.inventory.clear();
            SetUpPlayer(humanPlayer);
            SetUpPlayer(aiPlayer);

            if (!humanPlayer.player_class.attacks.empty())
                humanPlayer.chosen_attack = humanPlayer.player_class.attacks.front();

            humanPlayer.setState(Play::getInstance());
            aiPlayer.setState(Wait::getInstance());
            aiBehaviourTree->reset();
            isClassSelection = false;
        }

        return;
    }

    auto drawPlayerCard = [&](float x, const char *title,
                              const Player &player, Color accent)
    {
        const Rectangle panel{x, 18.0f, panelWidth, panelHeight};
        DrawRectangleRounded(panel, 0.12f, 8, panelColor);

        DrawText(title, static_cast<int>(x + 18), 30, 22, accent);
        DrawText(player.player_class.name.c_str(),
                 static_cast<int>(x + 18), 57, 16, LIGHTGRAY);

        const std::string hpText =
            "HP: " + std::to_string(player.hp) + " / " +
            std::to_string(player.DEFAULT_HP);
        DrawText(hpText.c_str(), static_cast<int>(x + 18), 81, 16, RAYWHITE);

        const float barX = x + 18.0f;
        const float barY = 104.0f;
        const float barWidth = panelWidth - 36.0f;
        float hpRatio = player.DEFAULT_HP > 0
                            ? static_cast<float>(player.hp) / player.DEFAULT_HP
                            : 0.0f;
        if (hpRatio < 0.0f)
            hpRatio = 0.0f;
        if (hpRatio > 1.0f)
            hpRatio = 1.0f;

        DrawRectangleRounded(
            Rectangle{barX, barY, barWidth, 12.0f}, 0.5f, 6,
            Color{72, 78, 90, 255});
        DrawRectangleRounded(
            Rectangle{barX, barY, barWidth * hpRatio, 12.0f}, 0.5f, 6,
            accent);

        const std::string stats =
            "AC " + std::to_string(player.ac) +
            "   Speed " + std::to_string(player.speed) +
            "   AP " + std::to_string(player.action_points);
        DrawText(stats.c_str(), static_cast<int>(x + 18), 118, 14, LIGHTGRAY);

        if (!humanPlayer.player_class.attacks.empty())
        {
            const Attack &attack =
                humanPlayer.player_class.attacks[selectedAttackIndex];

            const std::string text =
                "Attack [Tab]: " + attack.name +
                " | Range: " + std::to_string(attack.range) +
                " | Damage: " + std::to_string(attack.damage);

            DrawText(text.c_str(), 24, 160, 18, RAYWHITE);
        }
    };

    drawPlayerCard(margin, "HUMAN", humanPlayer, Color{82, 170, 255, 255});
    drawPlayerCard(margin + panelWidth + gap, "AI", aiPlayer,
                   Color{255, 105, 105, 255});

    if (!isGameFinished)
        return;

    DrawRectangle(0, 0, screenWidth, GetScreenHeight(), Color{0, 0, 0, 175});

    const Rectangle dialog{
        (screenWidth - 380.0f) / 2.0f,
        (GetScreenHeight() - 230.0f) / 2.0f,
        380.0f,
        230.0f};
    DrawRectangleRounded(dialog, 0.12f, 10, Color{34, 40, 52, 255});

    const char *result = humanPlayer.hp <= 0 ? "AI WINS!" : "YOU WIN!";
    const int resultWidth = MeasureText(result, 32);
    DrawText(result,
             static_cast<int>(dialog.x + (dialog.width - resultWidth) / 2.0f),
             static_cast<int>(dialog.y + 35.0f),
             32, RAYWHITE);

    auto drawButton = [](Rectangle bounds, const char *label)
    {
        const bool hovered =
            CheckCollisionPointRec(GetMousePosition(), bounds);

        DrawRectangleRounded(
            bounds, 0.18f, 8,
            hovered ? Color{82, 145, 220, 255}
                    : Color{60, 105, 170, 255});

        const int textWidth = MeasureText(label, 20);
        DrawText(label,
                 static_cast<int>(bounds.x + (bounds.width - textWidth) / 2.0f),
                 static_cast<int>(bounds.y + 14.0f),
                 20, RAYWHITE);

        return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    };

    const Rectangle playAgainButton{
        dialog.x + 35.0f, dialog.y + 105.0f, 145.0f, 50.0f};
    const Rectangle exitButton{
        dialog.x + 200.0f, dialog.y + 105.0f, 145.0f, 50.0f};

    if (drawButton(playAgainButton, "Play Again"))
        ResetGame();

    if (drawButton(exitButton, "Exit"))
        shouldExit = true;
}

void Game::ResetGame()
{
    BuildGrid();

    humanPlayer.inventory.clear();
    aiPlayer.inventory.clear();
    SetUpPlayer(humanPlayer);
    SetUpPlayer(aiPlayer);

    humanPlayer.setState(Play::getInstance());
    aiPlayer.setState(Wait::getInstance());
    aiBehaviourTree->reset();

    isJumping = false;
    isAttacking = false;
    chosingIndex = 0;
    chosenStep = 0;
    hoveredCellIdx = -1;
    lastAimDir = AimDir::None;
    isGameFinished = false;
}

void Game::Stop()
{
    if (isCleanedUp)
        return;
    isCleanedUp = true;

    for (Tile &tile : tilePrototypes)
    {
        tile.Unload();
    }
    tilePrototypes.clear();
    gridCells.clear();

    UnloadModel(humanPlayer.model);
    UnloadModel(aiPlayer.model);
    UnloadTexture(texture);
    UnloadTexture(player_texture);
}