#include "brains/etaEstimate.hpp"
#include "brains/lookTarget.hpp"
#include <algorithm>
#include <optional>
#include <vector>

namespace {

constexpr int MAX_STEPS = 100'000;

bool contains(const std::vector<Request> &requests, int id) {
    for (const Request &request : requests) {
        if (request.id == id) {
            return true;
        }
    }
    return false;
}

// Same rules as Simulator::exchangePassengers, without trip records
void exchangeOnCopy(ElevatorState &elevator, int capacity) {
    const int floor = elevator.currentFloor;
    std::erase_if(elevator.passengersInside,
                  [floor](const Request &request) { return request.endFloor == floor; });
    for (const Request &request : elevator.passengersWaiting) {
        if (request.startFloor == floor &&
            static_cast<int>(elevator.passengersInside.size()) < capacity) {
            elevator.passengersInside.push_back(request);
        }
    }
    std::erase_if(elevator.passengersWaiting, [&elevator](const Request &request) {
        return contains(elevator.passengersInside, request.id);
    });
}

} // namespace

// We simulate the elevator's behavior to estimate the time it would take to pick up the request.
TimeMs estimatePickupTime(const ElevatorState &elevator, const Request &request,
                          const BuildingParams &buildingParams, TimeMs currentTime) {
    ElevatorState elevatorCopy = elevator;
    elevatorCopy.passengersWaiting.push_back(request);
    TimeMs time = currentTime;

    // We simulate the elevator's one step so we can properly estimate the time
    if (elevator.phase == ElevatorPhase::MOVING) {
        time = elevator.nextEventMs;
        elevatorCopy.currentFloor += (elevator.direction == Direction::UP) ? 1 : -1;
    } else if (elevator.phase == ElevatorPhase::DOORS) {
        if (elevator.currentFloor == request.startFloor &&
            static_cast<int>(elevator.passengersInside.size()) < buildingParams.capacity) {
            return 0;
        }
        time = elevator.nextEventMs;
    }

    for (int step = 0; step < MAX_STEPS; step++) {
        std::optional<int> target = lookTarget(elevatorCopy, buildingParams.capacity);
        if (!target) {
            return INF_TIME;
        }
        if (*target == elevatorCopy.currentFloor) {
            exchangeOnCopy(elevatorCopy, buildingParams.capacity);
            if (contains(elevatorCopy.passengersInside, request.id)) {
                return time - currentTime;
            }
            time += buildingParams.openDoorsTime;
        } else {
            elevatorCopy.direction =
                (*target > elevatorCopy.currentFloor) ? Direction::UP : Direction::DOWN;
            elevatorCopy.currentFloor += (elevatorCopy.direction == Direction::UP) ? 1 : -1;
            time += buildingParams.floorTime;
        }
    }
    return INF_TIME;
}