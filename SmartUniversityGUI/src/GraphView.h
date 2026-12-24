#pragma once
// ---------------------------------------------------------------------------
// GraphView - draws a ConflictGraph as a picture: every exam is a circle
// filled with the color of its time slot, every conflict is a line.
//
//  * hovering a circle highlights its conflicts and dims everything else
//  * a "current" vertex gets a pulsing ring (used by the Coloring Lab)
//  * two connected exams with the SAME color are drawn as a red dashed line
//    (a clash) - a valid coloring never shows one
//
// The view only draws; the page decides what the colors mean and what the
// tooltip says, so the same widget serves the dashboard, the timetable, the
// coloring lab and the group page.
// ---------------------------------------------------------------------------
#include "ConflictGraph.h"
#include "imgui.h"

#include <string>
#include <vector>

struct GraphScene {
    const ConflictGraph* graph = nullptr;
    std::vector<ImVec2> layout;          // one position per vertex, roughly in [-1, 1]
    std::vector<int> colorOf;            // slot per vertex, -1 = not colored yet
    std::vector<bool> ring;              // dark outer ring (e.g. our group's exams)
    std::vector<std::string> captions;   // large mode: text under each circle (e.g. who sits it)
    std::vector<std::string> edgeLabels; // parallel to graph->edges(); empty = no labels
    int current = -1;                    // vertex being colored right now
    float pulse = 0.0f;                  // 0..1 animation phase of the current vertex
    bool large = false;                  // few big circles with the course code inside
};

namespace graphview {

// Places the vertices on a circle, grouped by `groupBy` (e.g. their color) so
// each color sits together; ties are broken by exam ID.
std::vector<ImVec2> circleLayout(const ConflictGraph& graph, const std::vector<int>& groupBy);

// Draws the scene in a box of `size` at the cursor and returns the vertex
// under the mouse (-1 if none).
int draw(const char* id, const GraphScene& scene, ImVec2 size);

// Short code for a vertex label "CS201 Data Structures" -> "CS201".
std::string codeOf(const ConflictGraph& graph, int v);
std::string titleOf(const ConflictGraph& graph, int v);

} // namespace graphview
