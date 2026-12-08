#include "simulator.hpp"
#include <cassert>

constexpr TimeMs MAX_TIME_AFTER_LAST_REQUEST = 3'600'000; // 1 hour

Simulator::Simulator(const BuildingParams &buildingParams, Brain &brain,
                     const std::vector<Request> &requests)
    : brain(brain), requests(requests) {
    simulationState.buildingParams = buildingParams;
    assert(buildingParams.elevators > 0);
    simulationState.elevators.resize(buildingParams.elevators);
    tripRecords.resize(requests.size());
    for (size_t i = 0; i < requests.size(); i++) {
        assert(requests[i].id == static_cast<int>(i));
        tripRecords[i].id = static_cast<int>(i);
    }
    timeLimit = requests.empty() ? 0 : requests.back().showUpTime + MAX_TIME_AFTER_LAST_REQUEST;
}

// Elevator drops off passengers and pick up new ones
void Simulator::exchangePassengers(int elevatorIndex) {
    ElevatorState &elevator = simulationState.elevators[elevatorIndex];
    for (Request &request : elevator.passengersInside) {
        if (request.endFloor == elevator.currentFloor) {
            tripRecords[request.id].exitTime = simulationState.currentTime;
            deliveredCount++;
        }
    }
    std::erase_if(elevator.passengersInside, [&elevator](const Request &request) {
        return request.endFloor == elevator.currentFloor;
    });

    // passengersWaiting is in id order, so lowest id boards first
    for (Request &request : elevator.passengersWaiting) {
        if (request.startFloor == elevator.currentFloor &&
            static_cast<int>(elevator.passengersInside.size()) <
                simulationState.buildingParams.capacity) {
            tripRecords[request.id].boardingTime = simulationState.currentTime;
            elevator.passengersInside.push_back(request);
        }
    }
    std::erase_if(elevator.passengersWaiting, [this, &elevator](const Request &request) {
        return request.startFloor == elevator.currentFloor &&
               tripRecords[request.id].boardingTime == simulationState.currentTime;
    });
}

// Updates elevator state based on the target floor.
void Simulator::applyTarget(int elevatorIndex, std::optional<int> targetFloor) {
    ElevatorState &elevator = simulationState.elevators[elevatorIndex];
    assert(targetFloor == std::nullopt ||
           (targetFloor >= 0 && targetFloor < simulationState.buildingParams.floors));
    if (targetFloor == std::nullopt) {
        elevator.phase = ElevatorPhase::IDLE;
        elevator.targetFloor = std::nullopt;
        elevator.nextEventMs = INF_TIME;
    } else if (targetFloor == elevator.currentFloor) {
        elevator.phase = ElevatorPhase::DOORS;
        elevator.targetFloor = std::nullopt;
        elevator.nextEventMs =
            simulationState.currentTime + simulationState.buildingParams.openDoorsTime;
        exchangePassengers(elevatorIndex);
    } else {
        elevator.phase = ElevatorPhase::MOVING;
        elevator.targetFloor = targetFloor;
        elevator.direction =
            (targetFloor > elevator.currentFloor) ? Direction::UP : Direction::DOWN;
        elevator.nextEventMs =
            simulationState.currentTime + simulationState.buildingParams.floorTime;
    }
}

SimulationResult Simulator::run() {
    while (true) {
        if (deliveredCount == requests.size()) {
            break;
        }
        TimeMs firstPersonTime = INF_TIME;
        if (nextRequestIndex < requests.size()) {
            firstPersonTime = requests[nextRequestIndex].showUpTime;
        }
        int firstElevatorIndex = 0;
        for (int i = 1; i < static_cast<int>(simulationState.buildingParams.elevators); i++) {
            if (simulationState.elevators[i].nextEventMs <
                simulationState.elevators[firstElevatorIndex].nextEventMs) {
                firstElevatorIndex = i;
            }
        }
        TimeMs nextEventTime =
            std::min(firstPersonTime, simulationState.elevators[firstElevatorIndex].nextEventMs);
        if (nextEventTime == INF_TIME) {
            return {.status = SimulationStatus::STARVATION, .records = tripRecords};
        }
        if (nextEventTime > timeLimit) {
            return {.status = SimulationStatus::TIME_LIMIT, .records = tripRecords};
        }
        simulationState.currentTime = nextEventTime;
        if (firstPersonTime <= simulationState.elevators[firstElevatorIndex].nextEventMs) {
            const Request &request = requests[nextRequestIndex];
            int elevatorIndex = brain.assignElevator(request, simulationState);
            assert(elevatorIndex >= 0 &&
                   elevatorIndex < static_cast<int>(simulationState.buildingParams.elevators));
            simulationState.elevators[elevatorIndex].passengersWaiting.push_back(request);
            if (simulationState.elevators[elevatorIndex].phase == ElevatorPhase::DOORS &&
                simulationState.elevators[elevatorIndex].currentFloor == request.startFloor) {
                exchangePassengers(elevatorIndex);
            }
            nextRequestIndex++;
            tripRecords[request.id].elevatorId = elevatorIndex;
        } else {
            ElevatorState &elevator = simulationState.elevators[firstElevatorIndex];
            if (elevator.phase == ElevatorPhase::MOVING) {
                if (elevator.direction == Direction::UP) {
                    elevator.currentFloor++;
                } else {
                    elevator.currentFloor--;
                }
            }
            std::optional<int> targetFloor =
                brain.chooseTarget(firstElevatorIndex, simulationState);
            applyTarget(firstElevatorIndex, targetFloor);
        }
        for (int i = 0; i < static_cast<int>(simulationState.buildingParams.elevators); i++) {
            ElevatorState &elevator = simulationState.elevators[i];
            if (elevator.phase == ElevatorPhase::IDLE) {
                std::optional<int> targetFloor = brain.chooseTarget(i, simulationState);
                applyTarget(i, targetFloor);
            }
        }
    }
    return {.status = SimulationStatus::OK, .records = tripRecords};
}