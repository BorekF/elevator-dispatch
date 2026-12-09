#pragma once
#include "request.hpp"
#include "simulationResult.hpp"
#include "types.hpp"
#include <optional>
#include <ostream>
#include <vector>

struct Stats {
        double mean;
        // p95 is the smallest value that is greater than or equal to 95% of the values
        TimeMs p95;
        TimeMs max;

        bool operator==(const Stats &other) const = default;
};

struct Metrics {
        Stats waitTime;
        Stats totalTime;
        // Time when the last person left an elevator. Together with the number of requests it
        // tells how many people per minute the elevators really delivered
        TimeMs lastExit;
};

Stats computeStats(std::vector<TimeMs> values);

std::optional<Metrics> computeMetrics(const std::vector<Request> &requests,
                                      const SimulationResult &result);

void printStats(const Stats &stats, std::ostream &os);
