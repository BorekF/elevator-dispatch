#include "lookTarget.hpp"
#include <optional>

std::optional<int> lookTarget(const ElevatorState &elevator, int capacity) {
    int nearestUp = -1;
    int nearestDown = -1;
    bool currentFloorStop = false;
    for (const auto &request : elevator.passengersInside) {
        if (request.endFloor > elevator.currentFloor) {
            if (nearestUp == -1 || request.endFloor < nearestUp) {
                nearestUp = request.endFloor;
            }
        } else if (request.endFloor < elevator.currentFloor) {
            if (nearestDown == -1 || request.endFloor > nearestDown) {
                nearestDown = request.endFloor;
            }
        } else {
            currentFloorStop = true;
        }
    }
    if (static_cast<int>(elevator.passengersInside.size()) < capacity) {
        for (const auto &request : elevator.passengersWaiting) {
            if (request.startFloor > elevator.currentFloor) {
                if (nearestUp == -1 || request.startFloor < nearestUp) {
                    nearestUp = request.startFloor;
                }
            } else if (request.startFloor < elevator.currentFloor) {
                if (nearestDown == -1 || request.startFloor > nearestDown) {
                    nearestDown = request.startFloor;
                }
            } else {
                currentFloorStop = true;
            }
        }
    }
    if (currentFloorStop)
        return elevator.currentFloor;
    if (elevator.direction == Direction::UP) {
        if (nearestUp != -1)
            return nearestUp;
        else if (nearestDown != -1)
            return nearestDown;
    } else if (elevator.direction == Direction::DOWN) {
        if (nearestDown != -1)
            return nearestDown;
        else if (nearestUp != -1)
            return nearestUp;
    } else { // direction NONE
        if (nearestUp != -1 && nearestDown != -1) {
            if (nearestUp - elevator.currentFloor < elevator.currentFloor - nearestDown)
                return nearestUp;
            return nearestDown; // tie -> down, deterministic
        }
        if (nearestUp != -1)
            return nearestUp;
        if (nearestDown != -1)
            return nearestDown;
    }
    return std::nullopt;
}