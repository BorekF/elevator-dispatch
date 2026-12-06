#include "brains/nearestBrain.hpp"
#include "generator.hpp"
#include "metrics.hpp"
#include "simulator.hpp"
#include <iomanip>
#include <iostream>
#include <optional>
#include <ostream>
#include <vector>

void printStatsSeconds(const Metrics &metrics, std::ostream &os) {
    os << std::fixed << std::setprecision(1) << " waitTime: mean=" << metrics.waitTime.mean / 1000.0
       << " p95=" << metrics.waitTime.p95 / 1000.0 << " max=" << metrics.waitTime.max / 1000.0
       << "\n";
    os << std::fixed << std::setprecision(1)
       << " totalTime: mean=" << metrics.totalTime.mean / 1000.0
       << " p95=" << metrics.totalTime.p95 / 1000.0 << " max=" << metrics.totalTime.max / 1000.0
       << "\n";
}

int main() {
    GeneratorParams params{.peoplePerMinute = 3, .simulationLength = 10'800'000}; // 3 hours
    BuildingParams buildingParams;
    uint32_t seed = 1;
    std::vector<Request> requests = generateRequests(seed, params, buildingParams);

    std::cout << " seed: " << seed << " floors: " << buildingParams.floors
              << " elevators: " << buildingParams.elevators
              << " capacity: " << buildingParams.capacity
              << " peoplePerMinute: " << params.peoplePerMinute
              << " simulationLength: " << params.simulationLength << "\n";
    NearestBrain brain;
    Simulator simulator(buildingParams, brain, requests);
    SimulationResult result = simulator.run();
    std::cout << "Simulation status: " << toString(result.status) << "\n";
    std::optional<Metrics> metrics = computeMetrics(requests, result);
    if (metrics == std::nullopt) {
        return 1;
    }
    printStatsSeconds(*metrics, std::cout);
}