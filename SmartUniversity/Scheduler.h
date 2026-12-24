#pragma once
// ---------------------------------------------------------------------------
// Scheduler - the facade the rest of the program talks to.
//   * runs one coloring strategy (via StrategyFactory)
//   * compares every strategy on the same graph (ordering experiments)
//   * measures a coloring: slots, days, clashes, same-day pairs
//   * samples many random orders to show how much the order matters
// ---------------------------------------------------------------------------
#include "ColoringStrategies.h"
#include "ConflictGraph.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

struct ColoringMetrics {
    int slots = 0;
    int days = 0;
    int clashes = 0;        // conflicting exams in the same slot (must be 0)
    int sameDayPairs = 0;   // a student sitting two exams on the same day
    int largestSlot = 0;    // most exams sharing one slot
};

struct StrategyComparison {
    ColoringResult result;
    ColoringMetrics metrics;
    std::string description;
};

class Scheduler {
public:
    static ColoringResult run(StrategyId strategy, const ConflictGraph& graph, const ColoringOptions& options);

    static std::vector<StrategyComparison> compareAll(const ConflictGraph& graph, const ColoringOptions& options);
    static const StrategyComparison& best(const std::vector<StrategyComparison>& rows);

    // slots used -> how many random orders produced that many slots
    static std::map<int, int> randomOrderDistribution(const ConflictGraph& graph, const ColoringOptions& options,
                                                      int trials);

    static ColoringMetrics measure(const ConflictGraph& graph, const std::vector<int>& slotOf, int periodsPerDay);
    static std::vector<std::pair<int, int>> findClashes(const ConflictGraph& graph, const std::vector<int>& slotOf);

    static std::string strategyName(StrategyId id);
};
