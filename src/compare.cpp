#include "brains/collectiveBrain.hpp"
#include "brains/etaBrain.hpp"
#include "brains/nearestBrain.hpp"
#include "generator.hpp"
#include "metrics.hpp"
#include "simulator.hpp"
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string_view>
#include <vector>

constexpr uint32_t SEEDS = 30;

void printMetricsCsv(const Metrics &metrics, std::ostream &os) {
    os << metrics.waitTime.mean / 1000.0 << "," << metrics.waitTime.p95 / 1000.0 << ","
       << metrics.waitTime.max / 1000.0 << "," << metrics.totalTime.mean / 1000.0 << ","
       << metrics.totalTime.p95 / 1000.0 << "," << metrics.totalTime.max / 1000.0;
}

void runAndPrintCase(std::string_view brainName, Brain &brain, uint32_t seed,
                     double peoplePerMinute, const std::vector<Request> &requests,
                     const BuildingParams &buildingParams) {
    Simulator simulator(buildingParams, brain, requests);
    SimulationResult result = simulator.run();
    std::optional<Metrics> metrics = computeMetrics(requests, result);

    std::cout << brainName << "," << seed << "," << peoplePerMinute << ","
              << toString(result.status) << "," << requests.size() << ",";
    if (metrics) {
        printMetricsCsv(*metrics, std::cout);
    } else {
        std::cout << ",,,,,";
    }
    std::cout << "\n";
}

int main() {
    BuildingParams buildingParams;
    GeneratorParams params{.peoplePerMinute = 3, .simulationLength = 10'800'000}; // 3 hours

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "brain,seed,peoplePerMinute,status,requests,"
                 "waitMean,waitP95,waitMax,totalMean,totalP95,totalMax\n";

    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        std::vector<Request> requests = generateRequests(seed, params, buildingParams);

        NearestBrain nearest;
        CollectiveBrain collective;
        EtaBrain eta;
        runAndPrintCase("Nearest", nearest, seed, params.peoplePerMinute, requests, buildingParams);
        runAndPrintCase("Collective", collective, seed, params.peoplePerMinute, requests,
                        buildingParams);
        runAndPrintCase("ETA", eta, seed, params.peoplePerMinute, requests, buildingParams);
    }
}
