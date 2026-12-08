#include "brains/collectiveBrain.hpp"
#include "brains/lookTarget.hpp"
#include <cstdlib>

int CollectiveBrain::assignElevator(const Request &request,
                                    const SimulationState &simulationState) {
    const auto &elevatorStates = simulationState.elevators;
    int minDistance = simulationState.buildingParams.floors;
    int bestElevatorIndex = -1;
    for (size_t i = 0; i < elevatorStates.size(); i++) {
        const auto &elevator = elevatorStates[i];
        int distance = std::abs(elevator.currentFloor - request.startFloor);
        if (distance < minDistance) {
            minDistance = distance;
            bestElevatorIndex = static_cast<int>(i);
        }
    }
    return bestElevatorIndex;
}

std::optional<int> CollectiveBrain::chooseTarget(int elevatorIndex,
                                                 const SimulationState &simulationState) {
    return lookTarget(simulationState.elevators[elevatorIndex],
                      simulationState.buildingParams.capacity);
}