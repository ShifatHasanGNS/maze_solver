#ifndef _UTIL_H_
#define _UTIL_H_

#include <cstdio>
#include <limits>
#include <string>
#include <queue>

// ====================================
// Global Variables and Definitions
// ====================================

// Macros
#define LOG(_text_)                \
    do                             \
    {                              \
        fprintf(stderr, (_text_)); \
        fprintf(stderr, "\n");     \
    } while (0)

#define SET_WALL_DIRECTIONS(_isWallFront_, _isWallLeft_, _isWallRight_) \
    do                                                                  \
    {                                                                   \
        isWallFront = (_isWallFront_);                                  \
        isWallLeft = (_isWallLeft_);                                    \
        isWallRight = (_isWallRight_);                                  \
    } while (0)

// Constant Expressions
constexpr uint8_t INF = std::numeric_limits<uint8_t>::max();
constexpr uint8_t MAZE_SIZE = 16;
constexpr uint8_t GOAL_R[] = {7, 7, 8, 8};
constexpr uint8_t GOAL_C[] = {7, 8, 7, 8};
constexpr uint8_t N_GOALS = 4;

// Enumerations
enum class Face : uint8_t
{
    NONE = 0,
    EAST = 1,
    NORTH = 2,
    WEST = 3,
    SOUTH = 4
};

enum class Move : uint8_t
{
    NONE = 0,
    FRONT = 1,
    LEFT = 2,
    RIGHT = 3,
    BACK = 4
};

// Mouse state variables
Face mouseFace = Face::NORTH;
uint8_t mouseR = 15;
uint8_t mouseC = 0;

std::string Path;

struct Point
{
    uint8_t row, col;
    Point(uint8_t r, uint8_t c) : row(r), col(c) {}
    Point() = default;
};

bool isWallFront = false;
bool isWallLeft = false;
bool isWallRight = false;

// Maze related Data Structures
uint8_t Manhattan_Map[MAZE_SIZE][MAZE_SIZE]; // 16 * 16 * 1 = 256 bytes
uint32_t isWall_H[MAZE_SIZE + 1];            // Horizontal Walls: (16 + 1) * 4 = 17 * 4 = 68 bytes
uint32_t isWall_V[MAZE_SIZE];                // Vertical Walls: 16 * 4 = 64 bytes
bool hasBeenExplored[MAZE_SIZE][MAZE_SIZE];  // 256 * 1 = 256 bytes
// Total: (256 + 68 + 64 + 256 + 256)
// = 900 bytes
// = 124 bytes less than 1 k-bytes
// Quite Good...

// ====================================
// WALL MANAGEMENT FUNCTIONS
// ====================================

bool set_h_wall(uint8_t r, uint8_t c)
{
    if (r < 0 || r > MAZE_SIZE || c < 0 || c >= MAZE_SIZE)
        return false;
    uint32_t mask = 1U << c;
    if (isWall_H[r] & mask)
        return false; // Already set
    isWall_H[r] |= mask;
    return true;
}

bool set_v_wall(uint8_t r, uint8_t c)
{
    if (r < 0 || r >= MAZE_SIZE || c < 0 || c > MAZE_SIZE)
        return false;
    uint32_t mask = 1U << c;
    if (isWall_V[r] & mask)
        return false; // Already set
    isWall_V[r] |= mask;
    return true;
}

bool get_h_wall(uint8_t r, uint8_t c)
{
    if (r < 0 || r > MAZE_SIZE || c < 0 || c >= MAZE_SIZE)
        return true;
    return (isWall_H[r] >> c) & 1;
}

bool get_v_wall(uint8_t r, uint8_t c)
{
    if (r < 0 || r >= MAZE_SIZE || c < 0 || c > MAZE_SIZE)
        return true;
    return (isWall_V[r] >> c) & 1;
}

// Directional wall setters
bool setWallEast() { return set_v_wall(mouseR, mouseC + 1); }
bool setWallNorth() { return set_h_wall(mouseR, mouseC); }
bool setWallWest() { return set_v_wall(mouseR, mouseC); }
bool setWallSouth() { return set_h_wall(mouseR + 1, mouseC); }

void resetWalls()
{
    memset(isWall_H, 0, sizeof(isWall_H));
    memset(isWall_V, 0, sizeof(isWall_V));

    // Set boundary walls
    for (size_t i = 0; i < MAZE_SIZE; ++i)
    {
        set_h_wall(0, i);         // Top
        set_h_wall(MAZE_SIZE, i); // Bottom
        set_v_wall(i, 0);         // Left
        set_v_wall(i, MAZE_SIZE); // Right
    }
}

bool setWallsBasedOnMouse()
{
    bool isAnyNewWallSet = false;

    // Map relative directions to absolute directions based on mouse facing
    auto setWallInDirection = [&](bool hasWall, Face direction)
    {
        if (!hasWall)
            return false;
        switch (direction)
        {
        case Face::EAST:
            return setWallEast();
        case Face::NORTH:
            return setWallNorth();
        case Face::WEST:
            return setWallWest();
        case Face::SOUTH:
            return setWallSouth();
        default:
            return false;
        }
    };

    // Calculate absolute directions based on mouse facing
    Face frontDir = mouseFace;
    Face leftDir = Face::NONE;
    Face rightDir = Face::NONE;

    if (mouseFace == Face::EAST)
    {
        leftDir = Face::NORTH;
        rightDir = Face::SOUTH;
    }
    else if (mouseFace == Face::NORTH)
    {
        leftDir = Face::WEST;
        rightDir = Face::EAST;
    }
    else if (mouseFace == Face::WEST)
    {
        leftDir = Face::SOUTH;
        rightDir = Face::NORTH;
    }
    else if (mouseFace == Face::SOUTH)
    {
        leftDir = Face::EAST;
        rightDir = Face::WEST;
    }

    isAnyNewWallSet |= setWallInDirection(isWallFront, frontDir);
    isAnyNewWallSet |= setWallInDirection(isWallLeft, leftDir);
    isAnyNewWallSet |= setWallInDirection(isWallRight, rightDir);

    return isAnyNewWallSet;
}

bool isMovementBlocked(uint8_t row1, uint8_t col1, uint8_t row2, uint8_t col2)
{
    // Moving up
    if (row2 == row1 - 1 && col2 == col1)
        return get_h_wall(row2, col2);
    // Moving down
    if (row2 == row1 + 1 && col2 == col1)
        return get_h_wall(row1, col1);
    // Moving left
    if (row2 == row1 && col2 == col1 - 1)
        return get_v_wall(row2, col2);
    // Moving right
    if (row2 == row1 && col2 == col1 + 1)
        return get_v_wall(row1, col1);
    return false; // Invalid movement
}

// ====================================
// MANHATTAN DISTANCE & PATH FINDING
// ====================================

void resetManhattanMap()
{
    for (size_t i = 0; i < MAZE_SIZE; ++i)
    {
        for (size_t j = 0; j < MAZE_SIZE; ++j)
        {
            Manhattan_Map[i][j] = INF;
        }
    }
}

void reCalcManhattanMap()
{
    resetManhattanMap();
    std::queue<std::pair<uint8_t, uint8_t>> q;

    // Initialize goal positions
    for (size_t i = 0; i < N_GOALS; ++i)
    {
        Manhattan_Map[GOAL_R[i]][GOAL_C[i]] = 0;
        q.emplace(GOAL_R[i], GOAL_C[i]);
    }

    // BFS to calculate distances
    while (!q.empty())
    {
        auto [r, c] = q.front();
        q.pop();

        uint8_t next_value = Manhattan_Map[r][c] + 1;
        if (next_value >= INF)
            continue;

        // Check all four directions
        struct
        {
            int8_t dr, dc;
            bool (*checkWall)(int8_t, int8_t);
        } directions[] = {
            {-1, 0, [](int8_t r, int8_t c)
             { return get_h_wall(r, c); }}, // North
            {1, 0, [](int8_t r, int8_t c)
             { return get_h_wall(r + 1, c); }}, // South
            {0, -1, [](int8_t r, int8_t c)
             { return get_v_wall(r, c); }}, // West
            {0, 1, [](int8_t r, int8_t c)
             { return get_v_wall(r, c + 1); }} // East
        };

        for (auto &dir : directions)
        {
            uint8_t nr = r + dir.dr, nc = c + dir.dc;
            if (nr >= 0 && nr < MAZE_SIZE && nc >= 0 && nc < MAZE_SIZE &&
                Manhattan_Map[nr][nc] == INF && !dir.checkWall(r, c))
            {
                Manhattan_Map[nr][nc] = next_value;
                q.emplace(nr, nc);
            }
        }
    }
}

void addMoveToPath(Move move)
{
    switch (move)
    {
    case Move::FRONT:
        Path += "F";
        break;
    case Move::LEFT:
        Path += "L";
        break;
    case Move::RIGHT:
        Path += "R";
        break;
    case Move::BACK:
        Path += "RR";
        break;
    default:
        break;
    }
}

bool canBeCompressed()
{
    if (2 > Path.length())
        return false;

    for (size_t i = 0; i < (Path.length() - 1); i++)
    {
        if ((Path[i] == 'R' && Path[i + 1] == 'R') ||
            (Path[i] == 'L' && Path[i + 1] == 'L') ||
            (Path[i] == 'L' && Path[i + 1] == 'R') ||
            (Path[i] == 'R' && Path[i + 1] == 'L'))
        {
            return true;
        }
    }

    return false;
}

void replaceAll(const char *from, const char *to)
{
    const size_t fromLen = strlen(from);
    const size_t toLen = strlen(to);

    if (fromLen == toLen && toLen > 0)
    {
        // Same length, in-place replacement
        char *data = &Path[0];
        const size_t len = Path.length();

        for (size_t i = 0; i <= len - fromLen; i++)
        {
            if (data[i] == from[0])
            {
                bool match = true;
                for (size_t j = 1; j < fromLen; j++)
                {
                    if (data[i + j] != from[j])
                    {
                        match = false;
                        break;
                    }
                }
                if (match)
                {
                    memcpy(data + i, to, toLen);
                    i += fromLen - 1;
                }
            }
        }
    }
    else
    {
        // Different lengths
        size_t pos = 0;
        while ((pos = Path.find(from, pos)) != std::string::npos)
        {
            Path.replace(pos, fromLen, to);
            pos += toLen;
        }
    }
}

void compressPath()
{
    if (Path.empty())
        return;

    while (canBeCompressed())
    {
        replaceAll("FRRF", "RR");
        replaceAll("FLLF", "RR");
        replaceAll("RRR", "L");
        replaceAll("LLL", "R");
        replaceAll("LR", "");
        replaceAll("RL", "");
    }
}

// ====================================
// MOVEMENT & POSITION FUNCTIONS
// ====================================

bool isValidPosition(uint8_t r, uint8_t c)
{
    return r >= 0 && r < MAZE_SIZE && c >= 0 && c < MAZE_SIZE;
}

void setMousePosition(uint8_t row, uint8_t col, Face face)
{
    if (row < MAZE_SIZE && col < MAZE_SIZE)
    {
        mouseR = row;
        mouseC = col;
        mouseFace = face;
    }
}

std::pair<uint8_t, uint8_t> getNewPosition(Move move)
{
    uint8_t newR = mouseR, newC = mouseC;

    // Calculate movement based on current facing and desired move
    auto applyMovement = [&](Face effectiveFace)
    {
        switch (effectiveFace)
        {
        case Face::EAST:
            newC++;
            break;
        case Face::NORTH:
            newR--;
            break;
        case Face::WEST:
            newC--;
            break;
        case Face::SOUTH:
            newR++;
            break;
        default:
            break;
        }
    };

    switch (move)
    {
    case Move::FRONT:
        applyMovement(mouseFace);
        break;
    case Move::LEFT:
    {
        Face leftFace = static_cast<Face>((static_cast<uint8_t>(mouseFace) + 2) % 4 + 1);
        if (mouseFace == Face::EAST)
            leftFace = Face::NORTH;
        else if (mouseFace == Face::NORTH)
            leftFace = Face::WEST;
        else if (mouseFace == Face::WEST)
            leftFace = Face::SOUTH;
        else if (mouseFace == Face::SOUTH)
            leftFace = Face::EAST;
        applyMovement(leftFace);
        break;
    }
    case Move::RIGHT:
    {
        Face rightFace = static_cast<Face>((static_cast<uint8_t>(mouseFace) + 2) % 4 + 1);
        if (mouseFace == Face::EAST)
            rightFace = Face::SOUTH;
        else if (mouseFace == Face::NORTH)
            rightFace = Face::EAST;
        else if (mouseFace == Face::WEST)
            rightFace = Face::NORTH;
        else if (mouseFace == Face::SOUTH)
            rightFace = Face::WEST;
        applyMovement(rightFace);
        break;
    }
    case Move::BACK:
    {
        Face backFace = static_cast<Face>((static_cast<uint8_t>(mouseFace) + 2) % 4 + 1);
        if (mouseFace == Face::NORTH)
            backFace = Face::SOUTH;
        else if (mouseFace == Face::SOUTH)
            backFace = Face::NORTH;
        else if (mouseFace == Face::EAST)
            backFace = Face::WEST;
        else if (mouseFace == Face::WEST)
            backFace = Face::EAST;
        applyMovement(backFace);
        break;
    }
    default:
        break;
    }

    return {newR, newC};
}

uint8_t getManhattanDistance(Move move = Move::NONE)
{
    if (move == Move::NONE)
    {
        return Manhattan_Map[mouseR][mouseC];
    }

    auto [newR, newC] = getNewPosition(move);
    if (!isValidPosition(newR, newC))
    {
        return INF;
    }
    return Manhattan_Map[newR][newC];
}

bool canMove(Move move)
{
    switch (move)
    {
    case Move::FRONT:
        return !isWallFront;
    case Move::LEFT:
        return !isWallLeft;
    case Move::RIGHT:
        return !isWallRight;
    case Move::BACK:
        return true;
    default:
        return false;
    }
}

void updateMouseFace(Move move)
{
    switch (move)
    {
    case Move::LEFT:
        switch (mouseFace)
        {
        case Face::NORTH:
            mouseFace = Face::WEST;
            break;
        case Face::WEST:
            mouseFace = Face::SOUTH;
            break;
        case Face::SOUTH:
            mouseFace = Face::EAST;
            break;
        case Face::EAST:
            mouseFace = Face::NORTH;
            break;
        default:
            break;
        }
        break;

    case Move::RIGHT:
        switch (mouseFace)
        {
        case Face::NORTH:
            mouseFace = Face::EAST;
            break;
        case Face::EAST:
            mouseFace = Face::SOUTH;
            break;
        case Face::SOUTH:
            mouseFace = Face::WEST;
            break;
        case Face::WEST:
            mouseFace = Face::NORTH;
            break;
        default:
            break;
        }
        break;

    case Move::BACK:
        switch (mouseFace)
        {
        case Face::NORTH:
            mouseFace = Face::SOUTH;
            break;
        case Face::SOUTH:
            mouseFace = Face::NORTH;
            break;
        case Face::EAST:
            mouseFace = Face::WEST;
            break;
        case Face::WEST:
            mouseFace = Face::EAST;
            break;
        default:
            break;
        }
        break;

    default:
        break; // FRONT and NONE don't change face
    }
}

bool updateMousePosition()
{
    uint8_t newR = mouseR, newC = mouseC;
    bool canMove = false;

    switch (mouseFace)
    {
    case Face::NORTH:
        if (mouseR > 0 && !get_h_wall(mouseR, mouseC))
        {
            newR = mouseR - 1;
            canMove = true;
        }
        break;
    case Face::SOUTH:
        if (mouseR < MAZE_SIZE - 1 && !get_h_wall(mouseR + 1, mouseC))
        {
            newR = mouseR + 1;
            canMove = true;
        }
        break;
    case Face::EAST:
        if (mouseC < MAZE_SIZE - 1 && !get_v_wall(mouseR, mouseC + 1))
        {
            newC = mouseC + 1;
            canMove = true;
        }
        break;
    case Face::WEST:
        if (mouseC > 0 && !get_v_wall(mouseR, mouseC))
        {
            newC = mouseC - 1;
            canMove = true;
        }
        break;
    default:
        return false;
    }

    if (canMove)
    {
        mouseR = newR;
        mouseC = newC;
        hasBeenExplored[mouseR][mouseC] = true;
        return true;
    }
    return false;
}

// ====================================
// DECISION MAKING FUNCTIONS
// ====================================

Move getBestMove()
{
    uint8_t current_distance = getManhattanDistance();
    Move best_move = Move::NONE;
    uint8_t best_distance = INF;
    bool found_unexplored = false;

    Move moves[] = {Move::FRONT, Move::LEFT, Move::RIGHT, Move::BACK};

    for (Move move : moves)
    {
        if (canMove(move))
        {
            uint8_t distance = getManhattanDistance(move);
            auto [newR, newC] = getNewPosition(move);
            bool is_unexplored = isValidPosition(newR, newC) && !hasBeenExplored[newR][newC];

            if (is_unexplored && distance <= current_distance && (!found_unexplored || distance < best_distance))
            {
                best_distance = distance;
                best_move = move;
                found_unexplored = true;
            }
            else if (!found_unexplored && distance < best_distance)
            {
                best_distance = distance;
                best_move = move;
            }
        }
    }

    return best_move;
}

Move possibleMove()
{
    uint8_t best_distance = INF;
    Move best_move = Move::NONE;
    Move moves[] = {Move::FRONT, Move::LEFT, Move::RIGHT, Move::BACK};

    for (Move move : moves)
    {
        if (canMove(move))
        {
            uint8_t distance = getManhattanDistance(move);
            if (distance < best_distance)
            {
                best_distance = distance;
                best_move = move;
            }
        }
    }

    return best_move;
}

// ====================================
// UTILITY & STATUS FUNCTIONS
// ====================================

bool isAtGoal()
{
    for (size_t i = 0; i < N_GOALS; ++i)
    {
        if (mouseR == GOAL_R[i] && mouseC == GOAL_C[i])
            return true;
    }
    return false;
}

bool isAtStart()
{
    return mouseR == 15 && mouseC == 0;
}

void updateMapExplored()
{
    hasBeenExplored[mouseR][mouseC] = true;
}

bool isDeadEnd()
{
    uint8_t wallCount = 0;
    if (isWallFront)
        wallCount++;
    if (isWallLeft)
        wallCount++;
    if (isWallRight)
        wallCount++;
    return wallCount >= 3;
}

bool hasExploredCell(uint8_t r, uint8_t c)
{
    return !isValidPosition(r, c) || hasBeenExplored[r][c];
}

void resetStates()
{
    mouseR = 15;
    mouseC = 0;
    mouseFace = Face::NORTH;
    isWallFront = false;
    isWallLeft = false;
    isWallRight = false;

    memset(hasBeenExplored, false, sizeof(hasBeenExplored));

    Path.clear();

    resetWalls();
    resetManhattanMap();
    reCalcManhattanMap();
}

// ====================================
// DEBUG & PRINTING FUNCTIONS
// ====================================

void printMousePosition()
{
    const char *faceNames[] = {"UNKNOWN", "EAST", "NORTH", "WEST", "SOUTH"};
    fprintf(stderr, "Mouse Position: (%2d, %2d) - Facing %s\n",
            mouseR, mouseC, faceNames[static_cast<uint8_t>(mouseFace)]);
}

void printPath()
{
    fprintf(stderr, "Path Info: %lu Steps\n", Path.size());
    fprintf(stderr, "Path:\n %s \n", Path.c_str());
}

void printMazeMap()
{
    fprintf(stderr, "\nManhattan Distance Map:\n");
    for (size_t i = 0; i < MAZE_SIZE; ++i)
    {
        for (size_t j = 0; j < MAZE_SIZE; ++j)
        {
            fprintf(stderr, "%2s ", Manhattan_Map[i][j] == INF ? "##" : std::to_string(Manhattan_Map[i][j]).c_str());
        }
        fprintf(stderr, "\n");
    }
    fprintf(stderr, "\n");
}

void printWalls()
{
    fprintf(stderr, "Horizontal Walls:\n");
    for (size_t i = 0; i <= MAZE_SIZE; ++i)
    {
        for (size_t j = 0; j < MAZE_SIZE; ++j)
        {
            fprintf(stderr, "%c ", get_h_wall(i, j) ? '1' : '0');
        }
        fprintf(stderr, "\n");
    }

    fprintf(stderr, "\nVertical Walls:\n");
    for (size_t i = 0; i < MAZE_SIZE; ++i)
    {
        for (size_t j = 0; j <= MAZE_SIZE; ++j)
        {
            fprintf(stderr, "%c ", get_v_wall(i, j) ? '1' : '0');
        }
        fprintf(stderr, "\n");
    }
    fprintf(stderr, "\n");
}

#endif // _UTIL_H_
