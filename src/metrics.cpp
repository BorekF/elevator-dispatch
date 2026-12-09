#include "metrics.hpp"
#include <algorithm>
#include <cassert>
#include <optional>
#include <ostream>
#include <vector>

Stats computeStats(std::vector<TimeMs> values) {
    // No values means no trips, so mean, p95 and max are all 0
    if (values.empty()) {
        return {0.0, 0, 0};
    }
    double sum = 0.0;
    for (TimeMs value : values) {
        sum += value;
    }
    double mean = sum / static_cast<double>(values.size());
    std::sort(values.begin(), values.end());
    // p95 is the smallest value that is greater than or equal to 95% of the values
    TimeMs p95 = values[(95 * (values.size()) + 99) / 100 - 1];
    return {mean, p95, values.back()};
}

std::optional<Metrics> computeMetrics(const std::vector<Request> &requests,
                                      const SimulationResult &result) {
    assert(requests.size() == result.records.size());
    if (result.status != SimulationStatus::OK) {
        return std::nullopt;
    }
    std::vector<TimeMs> waitTimes;
    std::vector<TimeMs> totalTimes;
    TimeMs lastExit = 0;
    for (const TripRecord &record : result.records) {
        const Request &request = requests[record.id];
        TimeMs waitTime = record.boardingTime - request.showUpTime;
        TimeMs totalTime = record.exitTime - request.showUpTime;
        waitTimes.push_back(waitTime);
        totalTimes.push_back(totalTime);
        if (record.exitTime > lastExit) {
            lastExit = record.exitTime;
        }
    }
    return Metrics{computeStats(waitTimes), computeStats(totalTimes), lastExit};
}

void printStats(const Stats &stats, std::ostream &os) {
    os << "mean=" << stats.mean << " p95=" << stats.p95 << " max=" << stats.max << "\n";
}
