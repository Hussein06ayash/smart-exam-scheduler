#include "ColoringStrategies.h"

#include <algorithm>
#include <numeric>
#include <random>
#include <set>
#include <stdexcept>

ColoringStrategy::~ColoringStrategy() = default;

// ===========================================================================
// The greedy core
// ===========================================================================
int ColoringStrategy::smallestFreeSlot(const ConflictGraph& graph, int vertex, const std::vector<int>& colorOf,
                                       const std::vector<int>& slotLoad, int maxPerSlot, TraceStep* trace) {
    // Slots that a conflicting (already colored) neighbour is sitting in.
    std::set<int> blocked;
    for (int neighbour : graph.neighbours(vertex)) {
        const int c = colorOf[static_cast<std::size_t>(neighbour)];
        if (c >= 0) {
            blocked.insert(c);
            if (trace != nullptr) {
                trace->blocked.emplace_back(c, neighbour);
            }
        }
    }
    for (int slot = 0;; ++slot) {
        if (blocked.count(slot) > 0) {
            continue;
        }
        const bool slotExists = slot < static_cast<int>(slotLoad.size());
        if (maxPerSlot > 0 && slotExists && slotLoad[static_cast<std::size_t>(slot)] >= maxPerSlot) {
            if (trace != nullptr) {
                trace->fullSlots.push_back(slot);
            }
            continue; // free of conflicts, but the slot is full (room capacity)
        }
        return slot;
    }
}

ColoringResult ColoringStrategy::greedyInOrder(const ConflictGraph& graph, const std::vector<int>& order,
                                               const ColoringOptions& options) {
    const auto n = static_cast<std::size_t>(graph.vertexCount());
    if (order.size() != n) {
        throw std::invalid_argument("coloring order must list every exam exactly once");
    }
    ColoringResult result;
    result.colorOf.assign(n, -1);
    result.visitOrder = order;
    std::vector<int> slotLoad;

    for (int v : order) {
        if (v < 0 || static_cast<std::size_t>(v) >= n || result.colorOf[static_cast<std::size_t>(v)] != -1) {
            throw std::invalid_argument("coloring order contains an invalid or repeated exam");
        }
        TraceStep step;
        step.vertex = v;
        step.degree = graph.degree(v);
        const int slot =
            smallestFreeSlot(graph, v, result.colorOf, slotLoad, options.maxExamsPerSlot, options.recordTrace ? &step : nullptr);
        step.chosenSlot = slot;
        step.openedNewSlot = slot >= static_cast<int>(slotLoad.size());
        if (step.openedNewSlot) {
            slotLoad.resize(static_cast<std::size_t>(slot) + 1, 0);
        }
        ++slotLoad[static_cast<std::size_t>(slot)];
        result.colorOf[static_cast<std::size_t>(v)] = slot;
        if (options.recordTrace) {
            result.trace.push_back(step);
        }
    }
    result.colorsUsed = static_cast<int>(slotLoad.size());
    return result;
}

ColoringResult OrderedGreedyStrategy::color(const ConflictGraph& graph, const ColoringOptions& options) const {
    ColoringResult result = greedyInOrder(graph, makeOrder(graph, options), options);
    result.strategy = id();
    result.strategyName = name();
    return result;
}

// ===========================================================================
// Static orderings
// ===========================================================================
namespace {
std::vector<int> identityOrder(const ConflictGraph& graph) {
    std::vector<int> order(static_cast<std::size_t>(graph.vertexCount()));
    std::iota(order.begin(), order.end(), 0);
    return order;
}
} // namespace

std::string IdOrderStrategy::name() const { return "Exam ID order (plain greedy)"; }
std::string IdOrderStrategy::description() const {
    return "Colors exams in the order they are stored (sorted by exam ID). No heuristic - our baseline.";
}
std::vector<int> IdOrderStrategy::makeOrder(const ConflictGraph& graph, const ColoringOptions&) const {
    return identityOrder(graph);
}

std::string LargestDegreeFirstStrategy::name() const { return "Largest degree first (Welsh-Powell)"; }
std::string LargestDegreeFirstStrategy::description() const {
    return "Exams with the most conflicts go first, while there is still plenty of room to place them.";
}
std::vector<int> LargestDegreeFirstStrategy::makeOrder(const ConflictGraph& graph, const ColoringOptions&) const {
    std::vector<int> order = identityOrder(graph);
    std::stable_sort(order.begin(), order.end(), [&graph](int a, int b) {
        if (graph.degree(a) != graph.degree(b)) {
            return graph.degree(a) > graph.degree(b);
        }
        return graph.enrollment(a) > graph.enrollment(b);
    });
    return order;
}

std::string MostStudentsFirstStrategy::name() const { return "Most students first"; }
std::string MostStudentsFirstStrategy::description() const {
    return "Biggest exams (by enrollment) are placed first - what a registrar might do by hand.";
}
std::vector<int> MostStudentsFirstStrategy::makeOrder(const ConflictGraph& graph, const ColoringOptions&) const {
    std::vector<int> order = identityOrder(graph);
    std::stable_sort(order.begin(), order.end(), [&graph](int a, int b) {
        if (graph.enrollment(a) != graph.enrollment(b)) {
            return graph.enrollment(a) > graph.enrollment(b);
        }
        return graph.degree(a) > graph.degree(b);
    });
    return order;
}

std::string SmallestLastStrategy::name() const { return "Smallest last (degeneracy)"; }
std::string SmallestLastStrategy::description() const {
    return "Repeatedly removes the exam with the fewest remaining conflicts, then colors in reverse removal order.";
}
std::vector<int> SmallestLastStrategy::makeOrder(const ConflictGraph& graph, const ColoringOptions&) const {
    const int n = graph.vertexCount();
    std::vector<int> remainingDegree(static_cast<std::size_t>(n));
    for (int v = 0; v < n; ++v) {
        remainingDegree[static_cast<std::size_t>(v)] = graph.degree(v);
    }
    std::vector<bool> removed(static_cast<std::size_t>(n), false);
    std::vector<int> removalOrder;
    removalOrder.reserve(static_cast<std::size_t>(n));
    for (int step = 0; step < n; ++step) {
        int pick = -1;
        for (int v = 0; v < n; ++v) {
            if (removed[static_cast<std::size_t>(v)]) {
                continue;
            }
            if (pick == -1 ||
                remainingDegree[static_cast<std::size_t>(v)] < remainingDegree[static_cast<std::size_t>(pick)]) {
                pick = v;
            }
        }
        removed[static_cast<std::size_t>(pick)] = true;
        removalOrder.push_back(pick);
        for (int u : graph.neighbours(pick)) {
            if (!removed[static_cast<std::size_t>(u)]) {
                --remainingDegree[static_cast<std::size_t>(u)];
            }
        }
    }
    std::reverse(removalOrder.begin(), removalOrder.end());
    return removalOrder;
}

std::string SmallestDegreeFirstStrategy::name() const { return "Smallest degree first (naive)"; }
std::string SmallestDegreeFirstStrategy::description() const {
    return "The opposite of Welsh-Powell: easy exams first. Included to show how much a bad order can cost.";
}
std::vector<int> SmallestDegreeFirstStrategy::makeOrder(const ConflictGraph& graph, const ColoringOptions&) const {
    std::vector<int> order = identityOrder(graph);
    std::stable_sort(order.begin(), order.end(), [&graph](int a, int b) {
        if (graph.degree(a) != graph.degree(b)) {
            return graph.degree(a) < graph.degree(b);
        }
        return graph.enrollment(a) < graph.enrollment(b);
    });
    return order;
}

// ===========================================================================
// DSatur - the order is decided on the fly
// ===========================================================================
std::string DSaturStrategy::name() const { return "DSatur (saturation degree)"; }
std::string DSaturStrategy::description() const {
    return "Always colors the exam whose neighbours already use the MOST different slots (it is the most "
           "constrained); ties go to the exam with more uncolored neighbours.";
}

ColoringResult DSaturStrategy::color(const ConflictGraph& graph, const ColoringOptions& options) const {
    const int n = graph.vertexCount();
    const auto un = static_cast<std::size_t>(n);
    ColoringResult result;
    result.strategy = id();
    result.strategyName = name();
    result.colorOf.assign(un, -1);
    std::vector<std::set<int>> neighbourSlots(un);
    std::vector<int> uncoloredDegree(un);
    for (int v = 0; v < n; ++v) {
        uncoloredDegree[static_cast<std::size_t>(v)] = graph.degree(v);
    }
    std::vector<int> slotLoad;

    for (int step = 0; step < n; ++step) {
        int pick = -1;
        for (int v = 0; v < n; ++v) {
            const auto uv = static_cast<std::size_t>(v);
            if (result.colorOf[uv] != -1) {
                continue;
            }
            if (pick == -1) {
                pick = v;
                continue;
            }
            const auto up = static_cast<std::size_t>(pick);
            const std::size_t satV = neighbourSlots[uv].size();
            const std::size_t satP = neighbourSlots[up].size();
            if (satV > satP || (satV == satP && uncoloredDegree[uv] > uncoloredDegree[up])) {
                pick = v;
            }
        }
        const auto up = static_cast<std::size_t>(pick);
        TraceStep traceStep;
        traceStep.vertex = pick;
        traceStep.degree = graph.degree(pick);
        traceStep.saturation = static_cast<int>(neighbourSlots[up].size());
        const int slot = smallestFreeSlot(graph, pick, result.colorOf, slotLoad, options.maxExamsPerSlot,
                                          options.recordTrace ? &traceStep : nullptr);
        traceStep.chosenSlot = slot;
        traceStep.openedNewSlot = slot >= static_cast<int>(slotLoad.size());
        if (traceStep.openedNewSlot) {
            slotLoad.resize(static_cast<std::size_t>(slot) + 1, 0);
        }
        ++slotLoad[static_cast<std::size_t>(slot)];
        result.colorOf[up] = slot;
        result.visitOrder.push_back(pick);
        for (int u : graph.neighbours(pick)) {
            const auto uu = static_cast<std::size_t>(u);
            neighbourSlots[uu].insert(slot);
            --uncoloredDegree[uu];
        }
        if (options.recordTrace) {
            result.trace.push_back(traceStep);
        }
    }
    result.colorsUsed = static_cast<int>(slotLoad.size());
    return result;
}

// ===========================================================================
// Random orders - best of N
// ===========================================================================
std::string RandomOrderStrategy::name() const { return "Random orders (best of N)"; }
std::string RandomOrderStrategy::description() const {
    return "Shuffles the exams N times (fixed seed, so results are repeatable) and keeps the best coloring.";
}

std::vector<int> RandomOrderStrategy::shuffledOrder(int vertexCount, unsigned seed) {
    std::vector<int> order(static_cast<std::size_t>(vertexCount));
    std::iota(order.begin(), order.end(), 0);
    std::mt19937 rng(seed); // mt19937 output is fully specified by the C++ standard
    for (std::size_t i = order.size(); i > 1; --i) {
        const std::size_t j = static_cast<std::size_t>(rng() % static_cast<std::mt19937::result_type>(i));
        std::swap(order[i - 1], order[j]);
    }
    return order;
}

ColoringResult RandomOrderStrategy::color(const ConflictGraph& graph, const ColoringOptions& options) const {
    const int trials = std::max(1, options.randomTrials);
    ColoringOptions quiet = options;
    quiet.recordTrace = false;
    std::vector<int> bestOrder;
    int bestColors = -1;
    for (int t = 0; t < trials; ++t) {
        const std::vector<int> order =
            shuffledOrder(graph.vertexCount(), options.randomSeed + static_cast<unsigned>(t));
        const ColoringResult attempt = greedyInOrder(graph, order, quiet);
        if (bestColors == -1 || attempt.colorsUsed < bestColors) {
            bestColors = attempt.colorsUsed;
            bestOrder = order;
        }
    }
    ColoringResult result = greedyInOrder(graph, bestOrder, options); // re-run best order (with trace if asked)
    result.strategy = id();
    result.strategyName = name() + " [" + std::to_string(trials) + " tries]";
    return result;
}

// ===========================================================================
// Factory
// ===========================================================================
std::unique_ptr<ColoringStrategy> StrategyFactory::create(StrategyId id) {
    switch (id) {
    case StrategyId::IdOrder: return std::make_unique<IdOrderStrategy>();
    case StrategyId::LargestDegreeFirst: return std::make_unique<LargestDegreeFirstStrategy>();
    case StrategyId::MostStudentsFirst: return std::make_unique<MostStudentsFirstStrategy>();
    case StrategyId::SmallestLast: return std::make_unique<SmallestLastStrategy>();
    case StrategyId::DSatur: return std::make_unique<DSaturStrategy>();
    case StrategyId::SmallestDegreeFirst: return std::make_unique<SmallestDegreeFirstStrategy>();
    case StrategyId::RandomBestOf: return std::make_unique<RandomOrderStrategy>();
    }
    throw std::invalid_argument("unknown coloring strategy");
}

std::vector<StrategyId> StrategyFactory::allIds() {
    return {StrategyId::IdOrder,      StrategyId::LargestDegreeFirst, StrategyId::MostStudentsFirst,
            StrategyId::SmallestLast, StrategyId::DSatur,             StrategyId::SmallestDegreeFirst,
            StrategyId::RandomBestOf};
}
