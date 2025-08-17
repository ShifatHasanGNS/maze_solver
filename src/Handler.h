#ifndef _HANDLER_H_
#define _HANDLER_H_

#include "API.h"
#include "Util.h"

// Optimization Parameters
constexpr int MAX_MOVES = 500; // Switch to speed run after this many moves
Move CurrentMove = Move::NONE;
int MoveCount = 0;

enum class Phase
{
    EXPLORATION_TO_GOAL,
    SPEED_RUN_TO_START_1,
    SPEED_RUN_TO_GOAL,
    SPEED_RUN_TO_START_2,
    ALL_DONE
};

Phase CurrentPhase = Phase::EXPLORATION_TO_GOAL; // Never Reset in Contest

void turnBack()
{
    API::setText(0, 1, "Turning around");
    API::setColor(0, 1, 'Y');
    API::turnRight();
    API::turnRight();
    if (CurrentPhase == Phase::EXPLORATION_TO_GOAL)
        addMoveToPath(Move::BACK);
    updateMouseFace(Move::BACK);
}

bool handleMove()
{
    switch (CurrentMove)
    {
    case Move::NONE:
        API::setText(0, 1, "No valid move available!");
        API::setColor(0, 1, 'R');
        return true;

    case Move::FRONT:
        API::setText(0, 1, "Moving forward");
        API::setColor(0, 1, 'G');
        break;

    case Move::LEFT:
        API::setText(0, 1, "Turning left");
        API::setColor(0, 1, 'Y');
        API::turnLeft();
        if (CurrentPhase == Phase::EXPLORATION_TO_GOAL)
            addMoveToPath(Move::LEFT);
        updateMouseFace(Move::LEFT);
        break;

    case Move::RIGHT:
        API::setText(0, 1, "Turning right");
        API::setColor(0, 1, 'Y');
        API::turnRight();
        if (CurrentPhase == Phase::EXPLORATION_TO_GOAL)
            addMoveToPath(Move::RIGHT);
        updateMouseFace(Move::RIGHT);
        break;

    case Move::BACK:
        turnBack();
        break;
    }

    // Move Forward and Update Position
    API::moveForward();
    if (!updateMousePosition()) // This indicates a Serious Problem - Sensors vs Reality misMatch
    {
        API::setText(0, 2, "Movement failed!");
        API::setColor(0, 2, 'R');
        return false;
    }
    if (CurrentPhase == Phase::EXPLORATION_TO_GOAL)
        addMoveToPath(Move::FRONT);

    MoveCount++;

    // Display Status Information
    char moveStr[50];
    snprintf(moveStr, sizeof(moveStr), "Moves: %d", MoveCount);
    API::setText(0, 4, moveStr);
    API::setColor(0, 4, 'C');

    return true;
}

bool keepExploring()
{
    // Get Wall information from Sensors
    SET_WALL_DIRECTIONS(API::wallFront(), API::wallLeft(), API::wallRight());

    if (setWallsBasedOnMouse())
    {
        reCalcManhattanMap();
        API::setText(0, 3, "Map updated");
        API::setColor(0, 3, 'Y');
    }

    // Update Exploration Tracking
    updateMapExplored();

    CurrentMove = getBestMove(); // Uses Exploration Bias

    return handleMove();
}

bool keepRunningToStart(int step_id)
{
    switch (Path[step_id])
    {
    case 'F':
        CurrentMove = Move::FRONT;
        break;
    case 'L':
        CurrentMove = Move::RIGHT;
        break;
    case 'R':
        CurrentMove = Move::LEFT;
        break;
    default:
        CurrentMove = Move::NONE;
        break;
    }
    return handleMove();
}

bool keepRunningToGoal(int step_id)
{
    switch (Path[step_id])
    {
    case 'F':
        CurrentMove = Move::FRONT;
        break;
    case 'L':
        CurrentMove = Move::LEFT;
        break;
    case 'R':
        CurrentMove = Move::RIGHT;
        break;
    default:
        CurrentMove = Move::NONE;
        break;
    }
    return handleMove();
}

bool runExploration()
{
    resetStates(); // Only before Exploring, Not for Speed-Run
    MoveCount = 0;
    CurrentMove = Move::NONE;

    // Initialize display
    API::setText(0, 0, "MicroMouse Maze Solver");
    API::setColor(0, 0, 'G');

    while (true)
    {
        // Handle Reset
        if (API::wasReset())
        {
            API::ackReset();

            API::clearAllText();
            API::setText(0, 0, "MicroMouse Maze Solver");
            API::setColor(0, 0, 'G');

            resetStates();
            MoveCount = 0;
            CurrentMove = Move::NONE;

            continue;
        }

        // Safety Check for Infinite Loops
        if (MoveCount >= MAX_MOVES)
        {
            API::setText(0, 2, "Max Moves Reached!");
            API::setColor(0, 2, 'R');
            return false;
        }

        // Update Debug Information
        printMousePosition();

        // Check if we've reached the Goal
        if (isAtGoal())
        {
            API::setText(0, 6, "Exploration Complete!");
            API::setColor(0, 6, 'G');

            API::setText(0, 5, "Switching to Speed Run!");
            API::setColor(0, 5, 'C');

            return true;
        }

        // Uses Exploration Bias
        if (!keepExploring())
            return false;
    }

    return false;
}

bool runSpeedGoToStart()
{
    MoveCount = 0;
    CurrentMove = Move::NONE;

    int step_id = Path.length();

    // Initialize display
    API::setText(0, 0, "MicroMouse Maze Solver");
    API::setColor(0, 0, 'G');

    while (true)
    {
        // Handle Reset
        if (API::wasReset())
        {
            API::ackReset();
            API::clearAllText();
            API::setText(0, 0, "MicroMouse Maze Solver");
            API::setColor(0, 0, 'G');

            MoveCount = 0;
            CurrentMove = Move::NONE;

            continue;
        }

        // Safety Check for Infinite Loops
        if (MoveCount >= MAX_MOVES)
        {
            API::setText(0, 2, "Max Moves Reached!");
            API::setColor(0, 2, 'R');
            return false;
        }

        // Update Debug Information
        printMousePosition();

        // Check if we've reached the Goal
        if (isAtStart())
        {
            API::setText(0, 6, "Reached Starting Point!");
            API::setColor(0, 6, 'G');
            return true;
        }

        if (!keepRunningToStart(--step_id))
            return false;
    }

    return false;
}

bool runSpeedGoToGoal()
{
    MoveCount = 0;
    CurrentMove = Move::NONE;

    int step_id = -1;

    // Initialize display
    API::setText(0, 0, "MicroMouse Maze Solver");
    API::setColor(0, 0, 'G');

    while (true)
    {
        // Handle Reset
        if (API::wasReset())
        {
            API::ackReset();
            API::clearAllText();
            API::setText(0, 0, "MicroMouse Maze Solver");
            API::setColor(0, 0, 'G');

            MoveCount = 0;
            CurrentMove = Move::NONE;

            continue;
        }

        // Safety Check for Infinite Loops
        if (MoveCount >= MAX_MOVES)
        {
            API::setText(0, 2, "Max Moves Reached!");
            API::setColor(0, 2, 'R');
            return false;
        }

        // Update Debug Information
        printMousePosition();

        // Check if we've reached the Goal
        if (isAtGoal())
        {
            API::setText(0, 6, "Reached Goal!");
            API::setColor(0, 6, 'G');

            API::setText(0, 5, "Ready to Return!");
            API::setColor(0, 5, 'C');

            return true;
        }

        if (!keepRunningToGoal(++step_id))
            return false;
    }

    return false;
}

#endif // _HANDLER_H_
