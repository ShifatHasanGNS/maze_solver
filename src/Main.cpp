#include "Handler.h"

int main()
{
    while (CurrentPhase != Phase::ALL_DONE)
    {
        // Display current phase
        const char *phaseStr = (CurrentPhase == Phase::EXPLORATION_TO_GOAL) ? "EXPLORING" : "SPEED RUN";
        API::setText(0, 8, phaseStr);
        API::setColor(0, 8, (CurrentPhase == Phase::EXPLORATION_TO_GOAL) ? 'Y' : 'C');

        // Switch to Suitable Phase (automatically)
        switch (CurrentPhase)
        {
        case Phase::EXPLORATION_TO_GOAL:
            fprintf(stderr, "\nStarting Exploration...\n\n");
            // CurrentPhase = runExploration() ? Phase::SPEED_RUN_TO_START_1 : Phase::EXPLORATION_TO_GOAL;
            CurrentPhase = runExploration() ? Phase::ALL_DONE : Phase::EXPLORATION_TO_GOAL;
            printPath();
            compressPath();
            printPath();
            break;
        // case Phase::SPEED_RUN_TO_START_1:
        //     fprintf(stderr, "\nReturning Starting Point for Speed Run...\n\n");
        //     turnBack();
        //     CurrentPhase = runSpeedGoToStart() ? Phase::SPEED_RUN_TO_GOAL : Phase::SPEED_RUN_TO_START_1;
        //     break;
        // case Phase::SPEED_RUN_TO_GOAL:
        //     fprintf(stderr, "\nStarting Speed Run...\n\n");
        //     turnBack();
        //     CurrentPhase = runSpeedGoToGoal() ? Phase::SPEED_RUN_TO_START_2 : Phase::SPEED_RUN_TO_GOAL;
        //     break;
        // case Phase::SPEED_RUN_TO_START_2:
        //     fprintf(stderr, "\nReturning Home...\n\n");
        //     turnBack();
        //     CurrentPhase = runSpeedGoToStart() ? Phase::ALL_DONE : Phase::SPEED_RUN_TO_START_2;
        //     break;
        default:
            break;
        }
    }

    fprintf(stderr, "\n\nDone!\n\n");

    turnBack();

    return 0; // All are Done
}
