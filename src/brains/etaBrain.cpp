#include "brains/etaBrain.hpp"
#include "brains/etaEstimate.hpp"
#include "brains/lookTarget.hpp"

int EtaBrain::assignElevator(const Request &request, const SimulationState &simulationState) {
    const auto &elevatorStates = simulationState.elevators;
    TimeMs minTime = INF_TIME;
    int bestElevatorIndex = 0;
    for (size_t i = 0; i < elevatorStates.size(); i++) {
        const auto &elevator = elevatorStates[i];
        TimeMs time = estimatePickupTime(elevator, request, simulationState.buildingParams,
                                         simulationState.currentTime);
        if (time < minTime) {
            minTime = time;
            bestElevatorIndex = static_cast<int>(i);
        }
    }
    return bestElevatorIndex;
}

std::optional<int> EtaBrain::chooseTarget(int elevatorIndex,
                                          const SimulationState &simulationState) {
    return lookTarget(simulationState.elevators[elevatorIndex],
                      simulationState.buildingParams.capacity);
}