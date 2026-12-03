#include "brains/nearestBrain.hpp"
#include <cstdlib>
#include <limits>

int NearestBrain::assignElevator(const Request &request, const SimulationState &simulationState) {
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

// Fifo strategy - first request first, if elevator is full, only consider passengers inside
std::optional<int> NearestBrain::chooseTarget(int elevatorIndex,
                                              const SimulationState &simulationState) {
    const auto &elevator = simulationState.elevators[elevatorIndex];
    int smallestId = std::numeric_limits<int>::max();
    std::optional<int> targetFloor = std::nullopt;
    if (static_cast<int>(elevator.passengersInside.size()) <
        simulationState.buildingParams.capacity) {
        for (const auto &request : elevator.passengersWaiting) {
            if (request.id < smallestId) {
                smallestId = request.id;
                targetFloor = request.startFloor;
            }
        }
    }
    for (const auto &request : elevator.passengersInside) {
        if (request.id < smallestId) {
            smallestId = request.id;
            targetFloor = request.endFloor;
        }
    }

    return targetFloor;
}