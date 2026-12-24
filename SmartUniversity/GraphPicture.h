#pragma once
// ---------------------------------------------------------------------------
// GraphPicture - shows the COLORED conflict graph.
//
// The coloring algorithm gives every exam a color (= its time slot). The
// console can only print text, so this class shows the colored graph in two
// ways:
//   * consoleTable(): every exam with its color and the colors of the exams it
//     is connected to (a line in the graph = a conflict)
//   * html(): a picture - an HTML page with an SVG drawing. Each exam is a
//     circle filled with the color of its slot and each conflict is a line.
//     A correct coloring never has a line between two circles of the same
//     color; if the timetable is out of date such a line is drawn red and
//     dashed and labelled CLASH.
// Standard library only: the page is plain text written with std::ofstream.
// ---------------------------------------------------------------------------
#include "ConflictGraph.h"
#include "Timetable.h"

#include <filesystem>
#include <string>
#include <vector>

struct GraphPictureSpec {
    std::string title;                   // page heading
    std::string subtitle;                // one line under the heading
    std::vector<int> slotOf;             // vertex -> 0-based slot (color), -1 = not scheduled
    std::vector<std::string> edgeLabels; // parallel to graph.edges(); empty = no labels on the lines
    std::vector<std::string> nodeNotes;  // per vertex, e.g. who sits the exam; may be empty
    std::vector<bool> highlight;         // per vertex, draw a thick ring (e.g. our exams); may be empty
};

class GraphPicture {
public:
    static std::string html(const ConflictGraph& graph, const TimetableConfig& config, const GraphPictureSpec& spec);
    static std::string consoleTable(const ConflictGraph& graph, const TimetableConfig& config,
                                    const std::vector<int>& slotOf);

    static int colorsUsed(const std::vector<int>& slotOf);
    static int clashCount(const ConflictGraph& graph, const std::vector<int>& slotOf);

    static bool save(const std::filesystem::path& file, const std::string& content, std::string& error);
    static void openInBrowser(const std::filesystem::path& file); // Windows: default browser; elsewhere: nothing
};
