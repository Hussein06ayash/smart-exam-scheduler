#pragma once
// ---------------------------------------------------------------------------
// ColoringStrategies - the Greedy Graph Coloring algorithm and the different
// ways of choosing the ORDER in which exams are colored.
//
// Greedy rule (same for every strategy):
//     take the next exam, look at the slots already used by its conflicting
//     neighbours, and put it in the smallest slot that is still free.
//
// The order matters a lot - that is the point of the experiments - so the
// order is a pluggable strategy:
//
//   ColoringStrategy (abstract)                 <- interface used by Scheduler
//     |- OrderedGreedyStrategy (abstract)       <- template method: order, then greedy
//     |    |- IdOrderStrategy                   (plain: exams in ID order)
//     |    |- LargestDegreeFirstStrategy        (Welsh-Powell)
//     |    |- MostStudentsFirstStrategy         (biggest exams first)
//     |    |- SmallestLastStrategy              (Matula-Beck degeneracy order)
//     |    |- SmallestDegreeFirstStrategy       (deliberately naive baseline)
//     |- DSaturStrategy                         (Brelaz: dynamic order by saturation)
//     |- RandomOrderStrategy                    (best of N shuffled orders)
// ---------------------------------------------------------------------------
#include "ConflictGraph.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

enum class StrategyId {
    IdOrder = 1,
    LargestDegreeFirst,
    MostStudentsFirst,
    SmallestLast,
    DSatur,
    SmallestDegreeFirst,
    RandomBestOf
};

struct ColoringOptions {
    int maxExamsPerSlot = 0;   // 0 = unlimited (otherwise acts like room capacity)
    int periodsPerDay = 3;     // only used to measure "same-day" pairs
    unsigned randomSeed = 2026;
    int randomTrials = 200;
    bool recordTrace = false;
};

// One line of the step-by-step demo: which exam, which slots were blocked and why.
struct TraceStep {
    int vertex = -1;
    int degree = 0;
    int saturation = -1;                       // DSatur only
    std::vector<std::pair<int, int>> blocked;  // (slot, neighbour vertex that uses it)
    std::vector<int> fullSlots;                // conflict-free slots skipped because they were full
    int chosenSlot = -1;
    bool openedNewSlot = false;
};

struct ColoringResult {
    StrategyId strategy = StrategyId::IdOrder;
    std::string strategyName;
    std::vector<int> colorOf;     // vertex -> slot (0-based)
    std::vector<int> visitOrder;  // order in which vertices were colored
    int colorsUsed = 0;
    std::vector<TraceStep> trace;
};

class ColoringStrategy {
public:
    virtual ~ColoringStrategy();

    virtual StrategyId id() const = 0;
    virtual std::string name() const = 0;
    virtual std::string description() const = 0;
    virtual ColoringResult color(const ConflictGraph& graph, const ColoringOptions& options) const = 0;

    // The shared greedy step, used by every strategy.
    static ColoringResult greedyInOrder(const ConflictGraph& graph, const std::vector<int>& order,
                                        const ColoringOptions& options);

protected:
    ColoringStrategy() = default;
    ColoringStrategy(const ColoringStrategy&) = default;
    ColoringStrategy& operator=(const ColoringStrategy&) = default;

    static int smallestFreeSlot(const ConflictGraph& graph, int vertex, const std::vector<int>& colorOf,
                                const std::vector<int>& slotLoad, int maxPerSlot, TraceStep* trace);
};

class OrderedGreedyStrategy : public ColoringStrategy {
public:
    ColoringResult color(const ConflictGraph& graph, const ColoringOptions& options) const override;
    virtual std::vector<int> makeOrder(const ConflictGraph& graph, const ColoringOptions& options) const = 0;
};

class IdOrderStrategy final : public OrderedGreedyStrategy {
public:
    StrategyId id() const override { return StrategyId::IdOrder; }
    std::string name() const override;
    std::string description() const override;
    std::vector<int> makeOrder(const ConflictGraph& graph, const ColoringOptions& options) const override;
};

class LargestDegreeFirstStrategy final : public OrderedGreedyStrategy {
public:
    StrategyId id() const override { return StrategyId::LargestDegreeFirst; }
    std::string name() const override;
    std::string description() const override;
    std::vector<int> makeOrder(const ConflictGraph& graph, const ColoringOptions& options) const override;
};

class MostStudentsFirstStrategy final : public OrderedGreedyStrategy {
public:
    StrategyId id() const override { return StrategyId::MostStudentsFirst; }
    std::string name() const override;
    std::string description() const override;
    std::vector<int> makeOrder(const ConflictGraph& graph, const ColoringOptions& options) const override;
};

class SmallestLastStrategy final : public OrderedGreedyStrategy {
public:
    StrategyId id() const override { return StrategyId::SmallestLast; }
    std::string name() const override;
    std::string description() const override;
    std::vector<int> makeOrder(const ConflictGraph& graph, const ColoringOptions& options) const override;
};

class SmallestDegreeFirstStrategy final : public OrderedGreedyStrategy {
public:
    StrategyId id() const override { return StrategyId::SmallestDegreeFirst; }
    std::string name() const override;
    std::string description() const override;
    std::vector<int> makeOrder(const ConflictGraph& graph, const ColoringOptions& options) const override;
};

class DSaturStrategy final : public ColoringStrategy {
public:
    StrategyId id() const override { return StrategyId::DSatur; }
    std::string name() const override;
    std::string description() const override;
    ColoringResult color(const ConflictGraph& graph, const ColoringOptions& options) const override;
};

class RandomOrderStrategy final : public ColoringStrategy {
public:
    StrategyId id() const override { return StrategyId::RandomBestOf; }
    std::string name() const override;
    std::string description() const override;
    ColoringResult color(const ConflictGraph& graph, const ColoringOptions& options) const override;

    // Deterministic Fisher-Yates shuffle (same result on MSVC, GCC and Clang).
    static std::vector<int> shuffledOrder(int vertexCount, unsigned seed);
};

class StrategyFactory {
public:
    static std::unique_ptr<ColoringStrategy> create(StrategyId id);
    static std::vector<StrategyId> allIds();
};
