# Turn-Based Combat Game

A 3D turn-based combat prototype built with C++20 and raylib. 

![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)

![raylib](https://img.shields.io/badge/raylib-5.5-purple)

![CMake](https://img.shields.io/badge/CMake-4.1%2B-green)

![License](https://img.shields.io/badge/License-MIT-yellow)

## Table of Contents

- [Features](#features)
- [Controls](#controls)
- [Gameplay](#gameplay)
- [Tech Stack](#tech-stack)
- [Requirements](#requirements)
- [Building](#building)
- [Running](#running)
- [Project Structure](#project-structure)
- [Core Systems](#core-systems)
  - [Grid and Tiles](#grid-and-tiles)
  - [Combat](#combat)
  - [Character Classes](#character-classes)
  - [AI Implementation](#ai-implementation)
    - [Decision System](#decision-system)
    - [Blackboard Architecture](#blackboard-architecture)
    - [A* Pathfinding](#a-pathfinding)
    - [Turn Integration](#turn-integration)
  - [Key Implementation Files](#key-implementation-files)
- [Roadmap](#roadmap)
- [License](#license)

## Features

- 10x10 procedurally generated 3D combat grid
- Multiple floor and obstacle tile types
- Hazardous spike tiles that deal damage
- Turn-based human and AI gameplay
- Action points, movement, AC, and health
- Melee and ranged attacks
- Grid-based movement and jumping
- A* pathfinding for AI movement
- Behaviour tree-based AI decisions
- Human and AI player status interface

## Controls

| Key | Action | \
|---|---| \
| Arrow keys | Move in the current direction | \
| J | Enter jump targeting mode | \
| Q | Enter attack targeting mode | \
| Arrow keys while targeting | Select a target tile or direction | \
| Enter | Confirm jump or attack | \
| C | Cancel the current action | \
| Space | End the human player's turn | 

## Gameplay

The game alternates between the human player and the AI-controlled player.

- The human player begins in the **Play** state.
- Arrow keys move the human player one grid tile at a time.
- Moving costs 5 movement points.
- Spike tiles deal 10 damage when stepped on.
- Press `J` to choose a jump destination within movement range.
- Press `Q` to choose an attack target.
- Press `Enter` to execute the selected action.
- Press `Space` to pass the turn to the AI.
- The AI evaluates targets using its behaviour tree and moves toward the player using A* pathfinding.

## Tech Stack

- **Language:** C++20
- **Graphics:** [raylib](https://www.raylib.com/)
- **Build system:** CMake
- **AI:** Behaviour tree
- **Pathfinding:** A* search
- **Assets:** GLTF models (Author: [Kay Lousberg](https://kaylousberg.itch.io/))

## Requirements

- CMake 4.1 or newer
- A C++20-compatible compiler
- Git
- Graphics support compatible with raylib

## Building

Clone the repository:

```bash
git clone https://github.com/RizatdinovNail/Turn_Based_Combat_Game.git
cd Turn_Based_Combat_Game
``` 
Configure and build:
```bash
cmake -S . -B build
cmake --build build
```
CMake automatically downloads raylib 5.5 through FetchContent.

The build process also copies the assets directory next to the executable.

## Running
Run from the repository root: 

**Windows**
```bash
.\build\Debug\rpg_prototype.exe
```
or:
```bash
.\build\Release\rpg_prototype.exe
```
Linux or macOS
```bash
./build/rpg_prototype
```

## Project Structure
```bash
.
├── assets/
│   ├── models/          # GLTF models and binary mesh data
│   └── textures/        # Dungeon and player textures
├── include/
│   ├── aStarAlgorithm.h
│   ├── attack.h
│   ├── behaviourTree.h
│   ├── game.h
│   ├── player.h
│   ├── playerClass.h
│   ├── tile.h
│   └── ...
├── src/
│   ├── game/            # Gameplay, AI, movement, and rendering systems
│   └── main.cpp         # Application entry point
├── CMakeLists.txt
├── LICENSE
└── README.md 
```

## Core Systems
### Grid and Tiles
The grid is generated as a 10x10 array of randomized tile instances. The available tile prototypes include dirt, broken floors, standard floors, and spike tiles.

### Combat  
Characters contain health, armor class, movement speed, action points, a character class, and a collection of attacks.

- Attack rolls compare a d20 roll against the opponent's armor class.
- Successful attacks roll damage from the attack's damage value.
- Action points are consumed when an attack is used.

### Character Classes  
The project currently includes:

- Barbarian 
- Fighter 
- Wizard
- Paladin 

The implemented Barbarian and Fighter classes have melee or ranged attacks. Class and inventory systems are still being expanded.

### AI Implementation
The AI system separates decision-making from world interaction:

- Behaviour tree nodes decide what the AI should do.
- A blackboard exposes the game state and executable actions.
- A pathfinding* determines the safest route toward the player.
- The game system translates decisions into movement, attacks, and turn changes.

#### Decision System  
The AI uses a composable behaviour tree implemented with `Selector`, `Sequence`, and leaf nodes.

```bash 
Selector
├── Sequence
│   ├── LowHP?
│   |   ├── UseConsumable
│   ├── InRangeAttack  # In case the class has any range attacks
|   ├── InMeleeRange
│   └── AttackAction
└── MoveTowardPlayer
```
The decision flow is:

1. The AI checks whether it has low hp and if it has any consumables left
2. If so, it uses the consumable
3. Then it checks if the human player is within range attack, and if it has any range attacks
4. If so, it executes the range attack
5. The AI checks whether the human player is in melee range.
6. Otherwise, it searches for a path toward the player.
7. If no action can be completed, the AI ends its turn and the control switches back to the human player.

The implementation uses a `Status` enum (`Running`, `Success`, and `Failure`) so nodes can be combined without depending on concrete game classes.

```bash 
enum class Status
{
    Running,
    Success,
    Failure
};
```

#### Blackboard Architecture
The `Blackboard` provides an interface between the behaviour tree and the game world.

```bash
struct Blackboard
{
    std::function<bool()> inMeleeRange;
    std::function<Status(float)> moveTowardPlayer;
    std::function<Status()> attackPlayer;
    ...
};
```

This design reduces coupling: behaviour-tree nodes do not directly modify player positions or inspect grid internals. Instead, they invoke behaviours supplied by the game.

#### A* Pathfinding
The AI converts the rendered tile grid into a navigation grid and uses A* to calculate a route to the nearest valid tile adjacent to the player.

The implementation includes:

- A Manhattan-distance heuristic
- Cardinal movement in four directions
- Spike-tile avoidance
- Bounds and grid-size validation
- A priority queue with gScore and fScore
- Parent reconstruction to generate the final path
- Input validation for source, destination, and grid dimensions

The AI evaluates four neighboring positions around the human player and selects the shortest valid path. Movement then stops when:

- The AI reaches melee range
- Its movement points are exhausted
- No valid path exists
- It cannot afford additional movement

#### Turn Integration
The AI is activated when it receives the `Play` state. Each frame, the behaviour tree is evaluated and the AI performs the first available valid action.

After all options fail or the AI has no remaining movement, it:

Passes the AI turn.
Resets the behaviour tree.
Returns control to the human player.

### Key implementation files: 
- [behaviourTree.h] (https://github.com/RizatdinovNail/Turn_Based_Combat_Game/blob/main/include/behaviourTree.h)
- [behaviourTree.cpp] (https://github.com/RizatdinovNail/Turn_Based_Combat_Game/blob/main/src/game/behaviourTree.cpp)
- [aStarAlgorithm.h] (https://github.com/RizatdinovNail/Turn_Based_Combat_Game/blob/main/include/aStarAlgorithm.h)
- [aStarAlgorithm.cpp] (https://github.com/RizatdinovNail/Turn_Based_Combat_Game/blob/main/src/game/aStarAlgorithm.cpp)
- [game.cpp] (https://github.com/RizatdinovNail/Turn_Based_Combat_Game/blob/main/src/game/game.cpp)

## Roadmap
- Consumables 
- Spells
- Additional attack types
- Status effects
- Expanded AI behaviour
- Win and defeat conditions 
- Complete UI
- Player and AI inventories 
- Dynamic tile editing 
- Sound effect and music

## License 
This project is licensed under the MIT License.

Copyright (c) 2026 Nail Rizatdinov