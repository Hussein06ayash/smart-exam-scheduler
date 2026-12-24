// ColoringLabPage - watch the greedy coloring algorithm work, step by step, and compare the orderings.
#include "GraphView.h"
#include "GroupPlanner.h"
#include "Icons.h"
#include "Pages.h"
#include "TextUtils.h"
#include "Theme.h"
#include "Widgets.h"

#include <algorithm>
#include <cmath>

using theme::px;
namespace col = theme::color;

const char* ColoringLabPage::subtitle() const { return "Watch greedy graph coloring decide, one exam at a time - and see why the order matters"; }
const char* ColoringLabPage::icon() const { return ICON_PALETTE; }

void ColoringLabPage::prepareTourView(App& app, int view) {
    graphChoice_ = view == 1 ? 1 : 0;
    strategy_ = 4;
    rebuild(app);
    const int n = static_cast<int>(result_.trace.size());
    step_ = view == 1 ? std::min(n, 4) : std::min(n, 13);
    stepStarted_ = app.now() - 0.2;
    scrollToCompare_ = view == 2;
}

const ConflictGraph& ColoringLabPage::activeGraph(App& app) { return graphChoice_ == 1 ? app.groupGraph() : app.graph(); }

void ColoringLabPage::rebuild(App& app) {
    const ConflictGraph& g = activeGraph(app);
    ColoringOptions options = app.coloringOptions(app.university().timetable().config());
    options.recordTrace = true;
    result_ = g.empty() ? ColoringResult{} : Scheduler::run(common::strategyAt(strategy_), g, options);
    layout_ = graphview::circleLayout(g, result_.colorOf);
    step_ = 0;
    playing_ = false;
    lastTraceStep_ = -1;
    builtRevision_ = app.revision();
    builtGraph_ = graphChoice_;
    builtStrategy_ = strategy_;
}

std::vector<int> ColoringLabPage::colorsAtStep() const {
    std::vector<int> colorOf(result_.colorOf.size(), -1);
    for (int i = 0; i < step_ && i < static_cast<int>(result_.trace.size()); ++i) {
        const TraceStep& t = result_.trace[static_cast<std::size_t>(i)];
        if (t.vertex >= 0 && t.vertex < static_cast<int>(colorOf.size())) {
            colorOf[static_cast<std::size_t>(t.vertex)] = t.chosenSlot;
        }
    }
    return colorOf;
}

void ColoringLabPage::draw(App& app) {
    if (builtRevision_ != app.revision() || builtGraph_ != graphChoice_ || builtStrategy_ != strategy_) {
        rebuild(app);
    }
    const ConflictGraph& g = activeGraph(app);
    const int n = static_cast<int>(result_.trace.size());
    // ---- playback clock ----
    const double now = app.now();
    if (playing_) {
        if (now - lastAdvance_ >= 1.0 / static_cast<double>(speed_)) {
            if (step_ < n) {
                ++step_;
                stepStarted_ = now;
            }
            lastAdvance_ = now;
            if (step_ >= n) {
                playing_ = false;
            }
        }
    }

    drawControls(app);
    ImGui::Dummy(ImVec2(0, px(4)));
    if (g.empty()) {
        ui::beginCard("##labempty", 0.0f);
        ui::emptyState(ICON_PALETTE, "Nothing to color", graphChoice_ == 1 ? "Our group has no exams yet." : "There are no exams yet.");
        ui::endCard();
        return;
    }

    // ---- graph + step panel ----
    const float avail = ImGui::GetContentRegionAvail().x;
    const float panelW = std::max(px(360), avail * 0.34f);
    const float graphW = avail - panelW - px(16);
    ImGui::BeginGroup();
    ui::beginCard("##labgraph", graphW, 16.0f);
    GraphScene scene;
    scene.graph = &g;
    scene.layout = layout_;
    scene.colorOf = colorsAtStep();
    scene.large = graphChoice_ == 1;
    if (step_ > 0 && step_ <= n) {
        scene.current = result_.trace[static_cast<std::size_t>(step_ - 1)].vertex;
        scene.pulse = static_cast<float>(std::clamp((now - stepStarted_) * 1.8, 0.0, 1.0));
    }
    if (graphChoice_ == 1) {
        for (int v = 0; v < g.vertexCount(); ++v) {
            scene.captions.push_back(common::memberShortNames(app, app.university().studentsOfExam(g.examId(v)), false));
        }
        for (const auto& e : g.edges()) {
            scene.edgeLabels.push_back(common::memberShortNames(app, g.sharedStudents(e.first, e.second), true));
        }
    }
    const int hovered = graphview::draw("##labcanvas", scene, ImVec2(ImGui::GetContentRegionAvail().x, px(graphChoice_ == 1 ? 470.0f : 520.0f)));
    if (hovered >= 0) {
        ImGui::BeginTooltip();
        ui::textBold(g.label(hovered).c_str());
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(ui::format("%d students  ·  conflicts with %d exams", g.enrollment(hovered), g.degree(hovered)).c_str());
        for (int i = 0; i < n; ++i) {
            if (result_.trace[static_cast<std::size_t>(i)].vertex == hovered) {
                ui::textMuted(i < step_ ? ui::format("Colored at step %d -> S%d", i + 1, result_.trace[static_cast<std::size_t>(i)].chosenSlot + 1).c_str()
                                        : ui::format("Will be colored at step %d", i + 1).c_str());
            }
        }
        ImGui::PopFont();
        ImGui::EndTooltip();
    }
    ui::endCard();
    ImGui::EndGroup();
    ImGui::SameLine(0, px(16));
    ImGui::BeginGroup();
    drawStepPanel(app);
    ImGui::EndGroup();

    ImGui::Dummy(ImVec2(0, px(4)));
    drawTrace(app);
    ImGui::Dummy(ImVec2(0, px(4)));
    if (scrollToCompare_) {
        ImGui::SetScrollHereY(0.0f);
        scrollToCompare_ = false;
    }
    drawComparison(app);
}

void ColoringLabPage::drawControls(App& app) {
    University& u = app.university();
    const int n = static_cast<int>(result_.trace.size());
    ui::beginCard("##labcontrols", 0.0f, 16.0f);
    const int gu = app.graph().vertexCount();
    const int gg = app.groupGraph().vertexCount();
    ui::segmented("##labgraphchoice", {ui::format("Whole university  ·  %d exams", gu), ui::format("Our group  ·  %d exams", gg)},
                  graphChoice_);
    ImGui::SameLine(0, px(14));
    const std::vector<std::string> names = common::strategyNames();
    const float comboY = ImGui::GetCursorPosY();
    ImGui::SetCursorPosY(comboY + px(2));
    if (ui::beginCombo("##labstrategy", names[static_cast<std::size_t>(strategy_)].c_str(), px(270))) {
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (ImGui::Selectable(names[i].c_str(), static_cast<int>(i) == strategy_)) {
                strategy_ = static_cast<int>(i);
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    const char* applyLabel = ICON_CHECK "  Use this coloring";
    ui::rightAlign(ui::buttonWidth(applyLabel));
    ImGui::BeginDisabled(n == 0);
    if (ui::button(applyLabel, ui::ButtonKind::Success)) {
        const ConflictGraph& g = activeGraph(app);
        if (graphChoice_ == 0) {
            u.applyColoring(g, result_);
            app.changed(ui::format("Timetable updated from the lab: %d slots (%s).", result_.colorsUsed, result_.strategyName.c_str()));
        } else {
            const GroupPlanner planner(u);
            const ConflictGraph graph = g;
            const ColoringResult result = result_;
            planner.buildPlan(u.groupTimetable(), graph, result, planner.suggestedConfig());
            app.changed(ui::format("Our plan updated from the lab: %d slots (%s).", result.colorsUsed, result.strategyName.c_str()));
        }
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("%s", graphChoice_ == 0 ? "Save this coloring as the university timetable"
                                                  : "Save this coloring as our group's plan");
    }

    ImGui::Dummy(ImVec2(0, px(6)));
    if (ui::button(ICON_ROTATE_LEFT "  Reset")) {
        step_ = 0;
        playing_ = false;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(step_ == 0);
    if (ui::button(ICON_BACKWARD_STEP "  Back")) {
        step_ = std::max(0, step_ - 1);
        playing_ = false;
        stepStarted_ = app.now();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    const bool done = step_ >= n;
    if (ui::primaryButton(playing_ ? ICON_PAUSE "  Pause" : (done ? ICON_ROTATE_LEFT "  Replay" : ICON_PLAY "  Play"), ImVec2(px(120), 0))) {
        if (playing_) {
            playing_ = false;
        } else {
            if (done) {
                step_ = 0;
            }
            playing_ = true;
            lastAdvance_ = app.now() - 1.0;
        }
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(done);
    if (ui::button(ICON_FORWARD_STEP "  Step")) {
        step_ = std::min(n, step_ + 1);
        playing_ = false;
        stepStarted_ = app.now();
    }
    ImGui::SameLine();
    if (ui::button(ICON_FLAG_CHECKERED "  Finish")) {
        step_ = n;
        playing_ = false;
        stepStarted_ = app.now();
    }
    ImGui::EndDisabled();
    ImGui::SameLine(0, px(24));
    ImGui::AlignTextToFramePadding();
    ui::textMuted("Speed");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(px(160));
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + px(4));
    ImGui::SliderFloat("##speed", &speed_, 0.5f, 8.0f, "%.1f steps/s", ImGuiSliderFlags_Logarithmic);
    ImGui::SameLine(0, px(24));
    ImGui::AlignTextToFramePadding();
    ui::textBold(ui::format("Step %d / %d", step_, n).c_str());
    ImGui::SameLine(0, px(12));
    ui::centerY(px(8));
    ui::progressBar(n == 0 ? 0.0f : static_cast<float>(step_) / static_cast<float>(n), col::accent, 8.0f);
    ui::endCard();
}

void ColoringLabPage::drawStepPanel(App& app) {
    const ConflictGraph& g = activeGraph(app);
    const int n = static_cast<int>(result_.trace.size());
    ui::beginCard("##labstep", ImGui::GetContentRegionAvail().x, 18.0f);
    int used = 0;
    for (int i = 0; i < step_ && i < n; ++i) {
        used = std::max(used, result_.trace[static_cast<std::size_t>(i)].chosenSlot + 1);
    }
    if (step_ == 0) {
        ui::heading(ICON_PLAY "  Ready");
        ImGui::PushTextWrapPos(0.0f);
        ui::textMuted("Nothing is colored yet. Press Play or Step to watch the algorithm place the exams one at a time.");
        ImGui::PopTextWrapPos();
    } else {
        const TraceStep& t = result_.trace[static_cast<std::size_t>(step_ - 1)];
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(step_ >= n ? "LAST STEP" : ui::format("STEP %d OF %d", step_, n).c_str());
        ImGui::PopFont();
        ui::heading(g.label(t.vertex).c_str());
        ImGui::PushFont(theme::fonts().caption);
        std::string facts = ui::format("%d students  ·  conflicts with %d exams", g.enrollment(t.vertex), t.degree);
        if (t.saturation >= 0) {
            facts += ui::format("  ·  saturation %d", t.saturation);
        }
        ui::textMuted(facts.c_str());
        ImGui::PopFont();
        ui::separator(6, 6);
        ImGui::PushTextWrapPos(0.0f);
        if (t.blocked.empty() && t.fullSlots.empty()) {
            ImGui::TextUnformatted("None of its conflicting exams is colored yet, so it takes the first slot.");
        } else {
            std::vector<std::string> parts;
            for (const auto& b : t.blocked) {
                parts.push_back(ui::format("S%d (%s)", b.first + 1,
                                           g.label(b.second).substr(0, g.label(b.second).find(' ')).c_str()));
            }
            std::string sentence = "Its conflicting exams already use " + text::join(parts, ", ") + ".";
            if (!t.fullSlots.empty()) {
                sentence += ui::format(" %d free slot(s) were skipped because they are full.", static_cast<int>(t.fullSlots.size()));
            }
            ImGui::TextUnformatted(sentence.c_str());
        }
        ImGui::PopTextWrapPos();
        ImGui::Dummy(ImVec2(0, px(4)));
        ImGui::PushFont(theme::fonts().bodyBold);
        ui::textColored(t.openedNewSlot ? col::accentText : col::successText,
                        t.openedNewSlot ? ui::format(ICON_PLUS "  Smallest free slot: S%d - a new color", t.chosenSlot + 1).c_str()
                                        : ui::format(ICON_CHECK "  Smallest free slot: S%d - reuses a color", t.chosenSlot + 1).c_str());
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(0, px(6)));
        // the slot row, like the console's "x . #" table
        const int shown = std::max(used, t.chosenSlot + 1);
        std::map<int, int> blockedBy;
        for (const auto& b : t.blocked) {
            blockedBy[b.first] = b.second;
        }
        for (int s = 0; s < shown; ++s) {
            if (s > 0) {
                ImGui::SameLine(0, px(6));
            }
            ImGui::PushID(s);
            if (s == t.chosenSlot) {
                ui::slotChip(s, nullptr, true);
            } else if (blockedBy.count(s) > 0) {
                ui::hatchedChip(ui::format("S%d", s + 1).c_str());
                if (ImGui::IsItemHovered()) {
                    const int w = blockedBy[s];
                    ImGui::SetTooltip("Blocked by %s", g.label(w).c_str());
                }
            } else {
                ui::badge(ui::format("S%d", s + 1).c_str(), col::surfaceAlt, col::textFaint);
            }
            ImGui::PopID();
        }
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted("hatched = blocked by a conflicting exam, colored = chosen");
        ImGui::PopFont();
    }
    ui::separator(8, 8);
    ui::label("Progress");
    ui::keyValue("Exams colored", ui::format("%d of %d", step_, n).c_str(), 150);
    ui::keyValue("Colors used so far", std::to_string(used).c_str(), 150);
    ui::keyValue("Lower bound", std::to_string(g.lowerBound()).c_str(), 150);
    if (step_ >= n && n > 0) {
        ImGui::Dummy(ImVec2(0, px(4)));
        if (result_.colorsUsed == g.lowerBound()) {
            ui::callout(ICON_TROPHY, col::success, col::successSoft,
                        ui::format("Done: %d colors = the lower bound, so this coloring is optimal.", result_.colorsUsed).c_str());
        } else {
            ui::callout(ICON_LIGHTBULB, col::warning, col::warningSoft,
                        ui::format("Done: %d colors, %d more than the lower bound. Try DSatur or Welsh-Powell.",
                                   result_.colorsUsed, result_.colorsUsed - g.lowerBound())
                            .c_str());
        }
    }
    ui::separator(8, 8);
    ImGui::PushFont(theme::fonts().caption);
    ImGui::PushTextWrapPos(0.0f);
    ui::textMuted("Greedy rule (the same for every strategy): take the next exam, look at the slots its conflicting "
                  "exams already use, and put it in the smallest slot that is still free. Only the ORDER changes.");
    ImGui::PopTextWrapPos();
    ImGui::PopFont();
    ui::endCard();
}

void ColoringLabPage::drawTrace(App& app) {
    const ConflictGraph& g = activeGraph(app);
    const int n = static_cast<int>(result_.trace.size());
    ui::beginCard("##labtrace", 0.0f, 16.0f);
    ui::sectionTitle(ICON_LIST_CHECK "  Decisions so far", "One row per step - the same table the console program prints.");
    const int slots = std::max(1, result_.colorsUsed);
    const bool dsatur = n > 0 && result_.trace.front().saturation >= 0;
    const int columns = 3 + (dsatur ? 1 : 0) + slots + 1;
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##trace", columns, flags, ImVec2(0, px(260)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Step", ImGuiTableColumnFlags_WidthFixed, px(46));
        ImGui::TableSetupColumn("Exam", ImGuiTableColumnFlags_WidthFixed, px(210));
        ImGui::TableSetupColumn("Degree", ImGuiTableColumnFlags_WidthFixed, px(60));
        if (dsatur) {
            ImGui::TableSetupColumn("Sat.", ImGuiTableColumnFlags_WidthFixed, px(44));
        }
        for (int s = 0; s < slots; ++s) {
            ImGui::TableSetupColumn(ui::format("S%d", s + 1).c_str(), ImGuiTableColumnFlags_WidthFixed, px(46));
        }
        ImGui::TableSetupColumn("Result", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ui::tableHeaderRow();
        for (int i = 0; i < step_ && i < n; ++i) {
            const TraceStep& t = result_.trace[static_cast<std::size_t>(i)];
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            if (i == step_ - 1) {
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, theme::withAlpha(col::accentSoft, 0.8f));
            }
            int c = 0;
            ImGui::TableSetColumnIndex(c++);
            ImGui::AlignTextToFramePadding();
            ui::textMuted(std::to_string(i + 1).c_str());
            ImGui::TableSetColumnIndex(c++);
            ImGui::AlignTextToFramePadding();
            ui::textBold(g.label(t.vertex).substr(0, g.label(t.vertex).find(' ')).c_str());
            ImGui::SameLine(0, px(6));
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted(g.label(t.vertex).substr(g.label(t.vertex).find(' ') + 1).c_str());
            ImGui::PopFont();
            ImGui::TableSetColumnIndex(c++);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%d", t.degree);
            if (dsatur) {
                ImGui::TableSetColumnIndex(c++);
                ImGui::AlignTextToFramePadding();
                ImGui::Text("%d", t.saturation);
            }
            std::set<int> blocked;
            for (const auto& b : t.blocked) {
                blocked.insert(b.first);
            }
            for (int s = 0; s < slots; ++s) {
                ImGui::TableSetColumnIndex(c++);
                ui::centerY(ImGui::GetTextLineHeight());
                if (s == t.chosenSlot) {
                    ui::slotChip(s, "#", true);
                } else if (blocked.count(s) > 0) {
                    ui::hatchedChip("x");
                } else {
                    ImGui::AlignTextToFramePadding();
                    ui::textColored(col::textFaint, "  .");
                }
            }
            ImGui::TableSetColumnIndex(c++);
            ImGui::AlignTextToFramePadding();
            if (t.openedNewSlot) {
                ui::textColored(col::accentText, ui::format("S%d  new color", t.chosenSlot + 1).c_str());
            } else {
                ui::textMuted(ui::format("S%d", t.chosenSlot + 1).c_str());
            }
            if (i == step_ - 1 && lastTraceStep_ != step_) {
                ImGui::SetScrollHereY(1.0f);
                lastTraceStep_ = step_;
            }
        }
        ImGui::EndTable();
    }
    if (step_ == 0) {
        ui::textMuted("No decisions yet.");
    }
    ui::endCard();
}

void ColoringLabPage::drawComparison(App& app) {
    const ConflictGraph& g = activeGraph(app);
    if (comparedRevision_ != app.revision() || comparedGraph_ != graphChoice_) {
        const ColoringOptions options = app.coloringOptions(app.university().timetable().config());
        comparison_ = Scheduler::compareAll(g, options);
        histogramTrials_ = graphChoice_ == 1 ? 200 : 500;
        histogram_ = Scheduler::randomOrderDistribution(g, options, histogramTrials_);
        comparedRevision_ = app.revision();
        comparedGraph_ = graphChoice_;
    }
    const float avail = ImGui::GetContentRegionAvail().x;
    const float leftW = (avail - px(16)) * 0.56f;
    const float rightW = avail - leftW - px(16);

    // ---- strategies ----
    ImGui::BeginGroup();
    ui::beginCard("##compare", leftW, 18.0f);
    ui::sectionTitle(ICON_SCALE_BALANCED "  Same rule, different order",
                     "Slots needed by each strategy on this graph. Green bars reach the lower bound (the dashed line).");
    int maxSlots = g.lowerBound();
    for (const StrategyComparison& r : comparison_) {
        maxSlots = std::max(maxSlots, r.metrics.slots);
    }
    float nameW = px(120);
    for (const StrategyComparison& r : comparison_) {
        nameW = std::max(nameW, ImGui::CalcTextSize(r.result.strategyName.c_str()).x + px(16));
    }
    nameW = std::min(nameW, ImGui::GetContentRegionAvail().x * 0.55f);
    const float barMax = ImGui::GetContentRegionAvail().x - nameW - px(60);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 top = ImGui::GetCursorScreenPos();
    for (const StrategyComparison& r : comparison_) {
        const bool best = r.metrics.slots == g.lowerBound();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(r.result.strategyName.c_str());
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", r.description.c_str());
        }
        ImGui::SameLine(nameW);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float h = px(18);
        const float y = p.y + (ImGui::GetFrameHeight() - h) * 0.5f;
        const float w = barMax * static_cast<float>(r.metrics.slots) / static_cast<float>(std::max(1, maxSlots));
        dl->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + barMax, y + h), col::surfaceAlt, px(5));
        dl->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + w, y + h), best ? col::success : IM_COL32(245, 158, 11, 255), px(5));
        ImGui::Dummy(ImVec2(barMax, ImGui::GetFrameHeight()));
        ImGui::SameLine(0, px(10));
        ImGui::AlignTextToFramePadding();
        ui::textBold(ui::format("%d", r.metrics.slots).c_str());
    }
    // lower bound marker
    const float lbX = top.x + nameW + barMax * static_cast<float>(g.lowerBound()) / static_cast<float>(std::max(1, maxSlots));
    const float bottom = ImGui::GetCursorScreenPos().y;
    for (float y = top.y - px(4); y < bottom; y += px(8)) {
        dl->AddLine(ImVec2(lbX, y), ImVec2(lbX, std::min(bottom, y + px(4))), col::text, px(1.5f));
    }
    ImGui::PushFont(theme::fonts().caption);
    ui::textMuted(ui::format("Lower bound = %d slots. Hover a strategy name for how it orders the exams.", g.lowerBound()).c_str());
    ImGui::PopFont();
    ui::endCard();
    ImGui::EndGroup();

    // ---- random orders ----
    ImGui::SameLine(0, px(16));
    ImGui::BeginGroup();
    ui::beginCard("##histogram", rightW, 18.0f);
    ui::sectionTitle(ICON_SHUFFLE "  Random orders",
                     ui::format("The greedy rule run on %d shuffled orders of the same exams.", histogramTrials_).c_str());
    int maxCount = 1;
    int lo = 1000, hi = 0;
    for (const auto& e : histogram_) {
        maxCount = std::max(maxCount, e.second);
        lo = std::min(lo, e.first);
        hi = std::max(hi, e.first);
    }
    if (!histogram_.empty()) {
        const float chartH = px(170);
        const float chartW = ImGui::GetContentRegionAvail().x;
        const int buckets = hi - lo + 1;
        const float bw = std::min(px(64), (chartW - px(10)) / static_cast<float>(buckets));
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(chartW, chartH + px(40)));
        ImDrawList* hdl = ImGui::GetWindowDrawList();
        hdl->AddLine(ImVec2(p.x, p.y + chartH), ImVec2(p.x + chartW, p.y + chartH), col::border, 1.0f);
        ImGui::PushFont(theme::fonts().caption);
        for (int s = lo; s <= hi; ++s) {
            const auto it = histogram_.find(s);
            const int count = it == histogram_.end() ? 0 : it->second;
            const float x = p.x + static_cast<float>(s - lo) * bw + px(6);
            const float bh = (chartH - px(22)) * static_cast<float>(count) / static_cast<float>(maxCount);
            const ImU32 color = s == g.lowerBound() ? col::success : (s == g.lowerBound() + 1 ? IM_COL32(245, 158, 11, 255) : col::danger);
            hdl->AddRectFilled(ImVec2(x, p.y + chartH - bh), ImVec2(x + bw - px(12), p.y + chartH), color, px(4), ImDrawFlags_RoundCornersTop);
            const std::string pct = ui::format("%d%%", static_cast<int>(std::lround(100.0 * count / histogramTrials_)));
            const ImVec2 ts = ImGui::CalcTextSize(pct.c_str());
            hdl->AddText(ImVec2(x + (bw - px(12) - ts.x) * 0.5f, p.y + chartH - bh - ts.y - px(3)), col::textMuted, pct.c_str());
            const std::string lab = ui::format("%d slots", s);
            const ImVec2 ls = ImGui::CalcTextSize(lab.c_str());
            hdl->AddText(ImVec2(x + (bw - px(12) - ls.x) * 0.5f, p.y + chartH + px(6)), col::text, lab.c_str());
        }
        ImGui::PopFont();
        const auto atBound = histogram_.find(g.lowerBound());
        const int hits = atBound == histogram_.end() ? 0 : atBound->second;
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(ui::format("Only %d%% of random orders reach the minimum of %d slots - "
                                          "putting the most constrained exams first (DSatur, Welsh-Powell) does it every time.",
                                          static_cast<int>(std::lround(100.0 * hits / histogramTrials_)), g.lowerBound())
                                   .c_str());
        ImGui::PopTextWrapPos();
    }
    ui::endCard();
    ImGui::EndGroup();
}
