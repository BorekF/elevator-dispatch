#include "brains/collectiveBrain.hpp"
#include "brains/etaBrain.hpp"
#include "brains/nearestBrain.hpp"
#include "generator.hpp"
#include "metrics.hpp"
#include "simulator.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string_view>
#include <vector>

constexpr uint32_t SEEDS = 30;
constexpr double LOADS[] = {1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 20, 25, 30}; // people per minute

void printMetricsCsv(const Metrics &metrics, std::ostream &os) {
    os << metrics.lastExit / 1000.0 << "," << metrics.waitTime.mean / 1000.0 << ","
       << metrics.waitTime.p95 / 1000.0 << "," << metrics.waitTime.max / 1000.0 << ","
       << metrics.totalTime.mean / 1000.0 << "," << metrics.totalTime.p95 / 1000.0 << ","
       << metrics.totalTime.max / 1000.0;
}

// Sums over seeds for one (brain, load), used for the console summary
struct Summary {
        double waitMean = 0;
        double waitP95 = 0;
        double totalMean = 0;
        double delivered = 0; // people per minute
        int okRuns = 0;
        int failedRuns = 0;
};

void addToSummary(Summary &summary, const std::optional<Metrics> &metrics, size_t requestCount) {
    if (!metrics) {
        summary.failedRuns++;
        return;
    }
    summary.waitMean += metrics->waitTime.mean / 1000.0;
    summary.waitP95 += metrics->waitTime.p95 / 1000.0;
    summary.totalMean += metrics->totalTime.mean / 1000.0;
    summary.delivered += static_cast<double>(requestCount) / (metrics->lastExit / 60'000.0);
    summary.okRuns++;
}

void printSummaryCase(std::string_view brainName, double peoplePerMinute, const Summary &summary,
                      std::ostream &os) {
    os << std::setw(5) << peoplePerMinute << "  " << std::left << std::setw(12) << brainName
       << std::right;
    if (summary.okRuns > 0) {
        os << std::setw(8) << summary.waitMean / summary.okRuns << std::setw(9)
           << summary.waitP95 / summary.okRuns << std::setw(9) << summary.totalMean / summary.okRuns
           << std::setw(11) << summary.delivered / summary.okRuns;
    } else {
        os << std::setw(8) << "-" << std::setw(9) << "-" << std::setw(9) << "-" << std::setw(11)
           << "-";
    }
    os << std::setw(8) << summary.failedRuns << "\n";
}

std::optional<Metrics> runAndPrintCase(std::string_view brainName, Brain &brain, uint32_t seed,
                                       double peoplePerMinute, const std::vector<Request> &requests,
                                       const BuildingParams &buildingParams, std::ostream &os) {
    Simulator simulator(buildingParams, brain, requests);
    SimulationResult result = simulator.run();
    std::optional<Metrics> metrics = computeMetrics(requests, result);

    os << brainName << "," << seed << "," << std::defaultfloat << peoplePerMinute << std::fixed
       << "," << toString(result.status) << "," << requests.size() << ",";
    if (metrics) {
        printMetricsCsv(*metrics, os);
    } else {
        os << ",,,,,,";
    }
    os << "\n";
    return metrics;
}

int main() {
    std::filesystem::create_directories("results");
    std::ofstream csv("results/compare.csv");
    if (!csv) {
        std::cerr << "Cannot open results/compare.csv\n";
        return 1;
    }

    BuildingParams buildingParams;
    GeneratorParams params{.peoplePerMinute = 3, .simulationLength = 10'800'000}; // 3 hours

    csv << std::fixed << std::setprecision(3);
    csv << "brain,seed,peoplePerMinute,status,requests,lastExit,"
           "waitMean,waitP95,waitMax,totalMean,totalP95,totalMax\n";

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "Mean over " << SEEDS << " seeds, times in seconds\n";
    std::cout << " load  brain           wait  waitP95    total  deliv/min  failed\n";

    for (double peoplePerMinute : LOADS) {
        params.peoplePerMinute = peoplePerMinute;
        Summary nearestSummary;
        Summary collectiveSummary;
        Summary etaSummary;
        for (uint32_t seed = 1; seed <= SEEDS; seed++) {
            std::vector<Request> requests = generateRequests(seed, params, buildingParams);

            NearestBrain nearest;
            CollectiveBrain collective;
            EtaBrain eta;
            addToSummary(nearestSummary,
                         runAndPrintCase("Nearest", nearest, seed, peoplePerMinute, requests,
                                         buildingParams, csv),
                         requests.size());
            addToSummary(collectiveSummary,
                         runAndPrintCase("Collective", collective, seed, peoplePerMinute, requests,
                                         buildingParams, csv),
                         requests.size());
            addToSummary(
                etaSummary,
                runAndPrintCase("ETA", eta, seed, peoplePerMinute, requests, buildingParams, csv),
                requests.size());
        }
        printSummaryCase("Nearest", peoplePerMinute, nearestSummary, std::cout);
        printSummaryCase("Collective", peoplePerMinute, collectiveSummary, std::cout);
        printSummaryCase("ETA", peoplePerMinute, etaSummary, std::cout);
    }
    std::cout << "Results written to results/compare.csv\n";
}
