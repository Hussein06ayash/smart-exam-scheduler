#pragma once
// ---------------------------------------------------------------------------
// ReportBuilder - turns the model into readable text (tables, grids,
// matrices, traces). Every function returns a std::string, so the same
// report can be printed on screen or exported to a .txt file.
// ---------------------------------------------------------------------------
#include "ColoringStrategies.h"
#include "ConflictGraph.h"
#include "Scheduler.h"
#include "Timetable.h"

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

class University;
struct TimetableStatus;

class ReportBuilder {
public:
    static std::string graphSummary(const University& university, const ConflictGraph& graph);
    static std::string conflictList(const University& university, const ConflictGraph& graph, std::size_t maxNames);
    static std::string conflictMatrix(const ConflictGraph& graph);
    static std::string examConflicts(const University& university, const ConflictGraph& graph,
                                     const std::string& examId);
    static std::string studentLoads(const University& university, std::size_t top);

    static std::string timetableGrid(const University& university, const Timetable& timetable, bool showMembers);
    static std::string timetableList(const University& university, const Timetable& timetable);
    static std::string studentTimetable(const University& university, const Timetable& timetable,
                                        const std::string& studentId);
    static std::string statusReport(const University& university, const TimetableStatus& status);

    static std::string coloringTrace(const ConflictGraph& graph, const ColoringResult& result);
    static std::string comparisonTable(const ConflictGraph& graph, const std::vector<StrategyComparison>& rows);
    static std::string histogram(const std::map<int, int>& slotsToCount, int trials);

    static std::string fullConflictReport(const University& university);
    static std::string names(const University& university, const std::vector<std::string>& studentIds,
                             std::size_t maxShown);
};
