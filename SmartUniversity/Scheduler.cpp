#include "Scheduler.h"

#include <algorithm>
#include <set>
#include <stdexcept>

ColoringResult Scheduler::run(StrategyId strategy, const ConflictGraph& graph, const ColoringOptions& options) {
    const std::unique_ptr<ColoringStrategy> algorithm = StrategyFactory::create(strategy);
    ColoringResult result = algorithm->color(graph, options);
    const std::vector<std::pair<int, int>> clashes = findClashes(graph, result.colorOf);
    if (!clashes.empty()) {
        // Should be impossible - greedy never reuses a neighbour's slot. This is a safety net.
        throw std::logic_error("internal error: coloring produced " + std::to_string(clashes.size()) + " clashes");
    }
    return result;
}

std::vector<StrategyComparison> Scheduler::compareAll(const ConflictGraph& graph, const ColoringOptions& options) {
    std::vector<StrategyComparison> rows;
    ColoringOptions quiet = options;
    quiet.recordTrace = false;
    for (StrategyId id : StrategyFactory::allIds()) {
        const std::unique_ptr<ColoringStrategy> algorithm = StrategyFactory::create(id);
        StrategyComparison row;
        row.result = algorithm->color(graph, quiet);
        row.metrics = measure(graph, row.result.colorOf, options.periodsPerDay);
        row.description = algorithm->description();
        rows.push_back(row);
    }
    return rows;
}

const StrategyComparison& Scheduler::best(const std::vector<StrategyComparison>& rows) {
    if (rows.empty()) {
        throw std::invalid_argument("no strategies to compare");
    }
    // Fewest slots wins; ties are broken by fewer students with two exams on one day.
    return *std::min_element(rows.begin(), rows.end(), [](const StrategyComparison& a, const StrategyComparison& b) {
        if (a.metrics.slots != b.metrics.slots) {
            return a.metrics.slots < b.metrics.slots;
        }
        return a.metrics.sameDayPairs < b.metrics.sameDayPairs;
    });
}

std::map<int, int> Scheduler::randomOrderDistribution(const ConflictGraph& graph, const ColoringOptions& options,
                                                      int trials) {
    std::map<int, int> histogram;
    ColoringOptions quiet = options;
    quiet.recordTrace = false;
    for (int t = 0; t < trials; ++t) {
        const std::vector<int> order =
            RandomOrderStrategy::shuffledOrder(graph.vertexCount(), options.randomSeed + static_cast<unsigned>(t));
        const ColoringResult r = ColoringStrategy::greedyInOrder(graph, order, quiet);
        ++histogram[r.colorsUsed];
    }
    return histogram;
}

ColoringMetrics Scheduler::measure(const ConflictGraph& graph, const std::vector<int>& slotOf, int periodsPerDay) {
    ColoringMetrics m;
    const int perDay = periodsPerDay > 0 ? periodsPerDay : 1;
    std::set<int> slots;
    std::set<int> days;
    std::map<int, int> perSlot;
    for (int s : slotOf) {
        if (s >= 0) {
            slots.insert(s);
            days.insert(s / perDay);
            ++perSlot[s];
        }
    }
    m.slots = static_cast<int>(slots.size());
    m.days = static_cast<int>(days.size());
    for (const auto& entry : perSlot) {
        m.largestSlot = std::max(m.largestSlot, entry.second);
    }
    for (const auto& edge : graph.edges()) {
        const int a = slotOf[static_cast<std::size_t>(edge.first)];
        const int b = slotOf[static_cast<std::size_t>(edge.second)];
        if (a < 0 || b < 0) {
            continue;
        }
        const int shared = static_cast<int>(graph.sharedStudents(edge.first, edge.second).size());
        if (a == b) {
            ++m.clashes;
        } else if (a / perDay == b / perDay) {
            m.sameDayPairs += shared;
        }
    }
    return m;
}

std::vector<std::pair<int, int>> Scheduler::findClashes(const ConflictGraph& graph, const std::vector<int>& slotOf) {
    std::vector<std::pair<int, int>> clashes;
    for (const auto& edge : graph.edges()) {
        const int a = slotOf[static_cast<std::size_t>(edge.first)];
        const int b = slotOf[static_cast<std::size_t>(edge.second)];
        if (a >= 0 && a == b) {
            clashes.push_back(edge);
        }
    }
    return clashes;
}

std::string Scheduler::strategyName(StrategyId id) {
    return StrategyFactory::create(id)->name();
}
