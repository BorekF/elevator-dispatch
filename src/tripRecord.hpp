#pragma once
#include "types.hpp"

struct TripRecord {
        int id;
        TimeMs boardingTime = INF_TIME;
        TimeMs exitTime = INF_TIME;
        int elevatorId = -1;

        bool operator==(const TripRecord &other) const = default;
};
