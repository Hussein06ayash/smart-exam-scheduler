// App - window layout, navigation, persistence and feedback of the GUI.
#include "App.h"

#include "GroupPlanner.h"
#include "Icons.h"
#include "Pages.h"
#include "SeedData.h"
#include "Theme.h"
#include "Widgets.h"
#include "imgui.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

using theme::px;
namespace col = theme::color;

Page::~Page() = default;
void Page::prepareTourView(App&, int) {}

std::function<void(const std::string&)> App::openWithSystem;

// ===========================================================================
// Construction and start-up
// ===========================================================================
App::App(std::filesystem::path dataDirectory, bool readOnly) : store_(std::move(dataDirectory)), readOnly_(readOnly) {
    pages_.push_back(std::make_unique<DashboardPage>());
    pages_.push_back(std::make_unique<StudentsPage>());
    pages_.push_back(std::make_unique<CoursesPage>());
    pages_.push_back(std::make_unique<RegistrationsPage>());
    pages_.push_back(std::make_unique<ExamsPage>());
    pages_.push_back(std::make_unique<ConflictsPage>());
    pages_.push_back(std::make_unique<TimetablePage>());
    pages_.push_back(std::make_unique<ColoringLabPage>());
    pages_.push_back(std::make_unique<GroupPage>());
    pages_.push_back(std::make_unique<DataFilesPage>());
}

App::~App() = default;

void App::startup() {
    try {
        if (!store_.hasExistingData()) {
            SeedData::populate(university_);
            save();
            notify(ToastKind::Info, "No data found - the starter dataset was created in " + store_.absoluteDirectory());
        } else {
            const LoadReport report = store_.load(university_);
            startupWarnings_ = report.warnings;
            startupReportPending_ = !startupWarnings_.empty();
        }
    } catch (const DataFileError& error) {
        startupError_ = error.what();
        brokenFile_ = error.fileName();
        startupReportPending_ = true;
    } catch (const std::exception& error) {
        startupError_ = error.what();
        startupReportPending_ = true;
    }
    bumpRevision();
}

Page& App::page(PageId id) { return *pages_[static_cast<std::size_t>(id)]; }

void App::navigate(PageId page) { current_ = page; }

double App::now() const { return ImGui::GetTime(); }

// ===========================================================================
// Model changes and persistence
// ===========================================================================
void App::bumpRevision() { ++revision_; }

bool App::commit(const OpResult& result) {
    if (!result.ok) {
        notify(ToastKind::Error, result.message);
        return false;
    }
    bumpRevision();
    if (save()) {
        notify(ToastKind::Success, result.message);
    }
    return true;
}

void App::changed(const std::string& message) {
    bumpRevision();
    if (save() && !message.empty()) {
        notify(ToastKind::Success, message);
    }
}

bool App::save() {
    if (readOnly_) {
        lastSave_ = now();
        return true;
    }
    try {
        store_.save(university_);
        lastSave_ = now();
        return true;
    } catch (const std::exception& error) {
        notify(ToastKind::Error, std::string("Could not save the JSON files: ") + error.what());
        return false;
    }
}

bool App::reloadFromDisk() {
    try {
        University fresh;
        const LoadReport report = store_.load(fresh);
        university_ = fresh;
        bumpRevision();
        if (report.warnings.empty()) {
            notify(ToastKind::Success, "Reloaded all JSON files from disk.");
        } else {
            notify(ToastKind::Warning, "Reloaded with " + std::to_string(report.warnings.size()) +
                                           " warning(s) - bad records were skipped.");
        }
        return true;
    } catch (const std::exception& error) {
        notify(ToastKind::Error, std::string("Reload failed: ") + error.what());
        return false;
    }
}

void App::resetToStarterData() {
    SeedData::populate(university_);
    changed("Starter data restored. The timetable is empty again - generate it from the Timetable page.");
}

// ===========================================================================
// Cached derived data
// ===========================================================================
const ConflictGraph& App::graph() {
    if (graphRevision_ != revision_) {
        graph_ = university_.buildConflictGraph();
        graphRevision_ = revision_;
    }
    return graph_;
}

const TimetableStatus& App::status() {
    if (statusRevision_ != revision_) {
        status_ = university_.timetableStatus();
        statusRevision_ = revision_;
    }
    return status_;
}

const ConflictGraph& App::groupGraph() {
    if (groupRevision_ != revision_) {
        groupGraph_ = GroupPlanner(university_).graph();
        groupRevision_ = revision_;
    }
    return groupGraph_;
}

ColoringOptions App::coloringOptions(const TimetableConfig& config) const {
    ColoringOptions options;
    options.maxExamsPerSlot = config.maxExamsPerSlot();
    options.periodsPerDay = config.periodsPerDay();
    options.randomSeed = 2026;
    options.randomTrials = 200;
    return options;
}

std::string App::slotLabel(int slot) const {
    return slot < 0 ? std::string("not scheduled") : university_.timetable().config().slotInfo(slot).label();
}

std::string App::groupSlotLabel(int slot) const {
    return slot < 0 ? std::string("not scheduled") : university_.groupTimetable().config().slotInfo(slot).label();
}

std::string App::studentName(const std::string& id) const {
    const Student* s = university_.students().find(id);
    return s == nullptr ? id : s->name();
}

std::string App::courseTitle(const std::string& code) const { return university_.courseTitle(code); }

// ===========================================================================
// Feedback
// ===========================================================================
void App::notify(ToastKind kind, const std::string& text) {
    toasts_.push_back({kind, text, now()});
    if (toasts_.size() > 4) {
        toasts_.erase(toasts_.begin());
    }
}

void App::confirm(const std::string& title, const std::string& message, const std::string& confirmLabel, bool danger,
                  std::function<void()> action) {
    confirm_ = {title, message, confirmLabel, danger, std::move(action)};
    confirmPending_ = true;
}

// ===========================================================================
// Frame
// ===========================================================================
void App::frame() {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    const ImGuiWindowFlags rootFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
                                       ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
    ImGui::Begin("##root", nullptr, rootFlags);
    ImGui::PopStyleVar(3);

    drawSidebar(px(248));
    ImGui::SameLine(0, 0);

    ImGui::BeginChild("##main", ImVec2(0, 0), ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    Page& current = page(current_);
    drawHeader(current);
    const float statusHeight = px(34);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(28), px(4)));
    ImGui::BeginChild("##content", ImVec2(0, -statusHeight), ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleVar();
    ImGui::PushID(static_cast<int>(current_));
    current.draw(*this);
    ImGui::PopID();
    ImGui::Dummy(ImVec2(0, px(16)));
    ImGui::EndChild();
    drawStatusBar();
    ImGui::EndChild();
    ImGui::End();

    drawConfirm();
    drawStartupReport();
    drawToasts();
}

// ---------------------------------------------------------------------------
// Sidebar
// ---------------------------------------------------------------------------
namespace {

bool navItem(const char* id, const char* icon, const char* text, const std::string& count, bool selected) {
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = px(38);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool pressed = ImGui::InvisibleButton(id, ImVec2(w, h));
    const bool hovered = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (selected) {
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), col::sidebarActive, px(8));
    } else if (hovered) {
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), col::sidebarHover, px(8));
    }
    if (hovered) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    const ImU32 fg = selected ? IM_COL32_WHITE : (hovered ? IM_COL32(241, 245, 249, 255) : col::sidebarText);
    ImGui::PushFont(theme::fonts().icon);
    const ImVec2 is = ImGui::CalcTextSize(icon);
    dl->AddText(ImVec2(p.x + px(14) + (px(20) - is.x) * 0.5f, p.y + (h - is.y) * 0.5f), fg, icon);
    ImGui::PopFont();
    ImGui::PushFont(selected ? theme::fonts().bodyBold : theme::fonts().body);
    const ImVec2 ts = ImGui::CalcTextSize(text);
    dl->AddText(ImVec2(p.x + px(46), p.y + (h - ts.y) * 0.5f), fg, text);
    ImGui::PopFont();
    if (!count.empty()) {
        ImGui::PushFont(theme::fonts().captionBold);
        const ImVec2 cs = ImGui::CalcTextSize(count.c_str());
        const float bw = cs.x + px(14);
        const float bh = cs.y + px(4);
        const ImVec2 a(p.x + w - bw - px(10), p.y + (h - bh) * 0.5f);
        dl->AddRectFilled(a, ImVec2(a.x + bw, a.y + bh),
                          selected ? IM_COL32(255, 255, 255, 50) : col::sidebarCard, bh * 0.5f);
        dl->AddText(ImVec2(a.x + px(7), a.y + px(2)), selected ? IM_COL32_WHITE : col::sidebarText, count.c_str());
        ImGui::PopFont();
    }
    return pressed;
}

void navSection(const char* text) {
    ImGui::Dummy(ImVec2(0, px(10)));
    ImGui::PushFont(theme::fonts().captionBold);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + px(10));
    ui::textColored(col::sidebarMuted, text);
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, px(2)));
}

void drawLogo(ImDrawList* dl, ImVec2 p, float size) {
    dl->AddRectFilled(p, ImVec2(p.x + size, p.y + size), col::accent, size * 0.26f);
    const ImVec2 a(p.x + size * 0.30f, p.y + size * 0.32f);
    const ImVec2 b(p.x + size * 0.72f, p.y + size * 0.38f);
    const ImVec2 c(p.x + size * 0.46f, p.y + size * 0.72f);
    const ImU32 line = IM_COL32(255, 255, 255, 170);
    dl->AddLine(a, b, line, px(1.8f));
    dl->AddLine(b, c, line, px(1.8f));
    dl->AddLine(a, c, line, px(1.8f));
    dl->AddCircleFilled(a, size * 0.12f, theme::slotColor(0), 20);
    dl->AddCircleFilled(b, size * 0.12f, theme::slotColor(2), 20);
    dl->AddCircleFilled(c, size * 0.12f, theme::slotColor(3), 20);
    dl->AddCircle(a, size * 0.12f, IM_COL32_WHITE, 20, px(1.5f));
    dl->AddCircle(b, size * 0.12f, IM_COL32_WHITE, 20, px(1.5f));
    dl->AddCircle(c, size * 0.12f, IM_COL32_WHITE, 20, px(1.5f));
}

} // namespace

void App::drawSidebar(float width) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, col::sidebar);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(14), px(20)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(px(8), px(3)));
    ImGui::BeginChild("##sidebar", ImVec2(width, 0), ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // ---- brand ----
    const ImVec2 bp = ImGui::GetCursorScreenPos();
    const float logo = px(40);
    drawLogo(dl, ImVec2(bp.x + px(4), bp.y), logo);
    ImGui::PushFont(theme::fonts().heading);
    dl->AddText(ImVec2(bp.x + px(4) + logo + px(12), bp.y - px(1)), IM_COL32_WHITE, "Smart University");
    ImGui::PopFont();
    ImGui::PushFont(theme::fonts().caption);
    dl->AddText(ImVec2(bp.x + px(4) + logo + px(12), bp.y + px(22)), col::sidebarMuted, "Exam Scheduler");
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, logo + px(10)));

    // ---- navigation ----
    const University& u = university_;
    const GroupPlanner planner(u);
    struct Item {
        PageId id;
        const char* section;
        std::string count;
    };
    const std::vector<Item> items = {
        {PageId::Dashboard, "OVERVIEW", ""},
        {PageId::Students, "MANAGE", std::to_string(u.students().size())},
        {PageId::Courses, nullptr, std::to_string(u.courses().size())},
        {PageId::Registrations, nullptr, std::to_string(u.registrations().size())},
        {PageId::Exams, nullptr, std::to_string(u.exams().size())},
        {PageId::Conflicts, "SCHEDULE", std::to_string(graph().edgeCount())},
        {PageId::Timetable, nullptr, u.timetable().empty() ? std::string("-") : std::to_string(u.timetable().slotsUsed())},
        {PageId::ColoringLab, nullptr, ""},
        {PageId::Group, "PERSONAL", std::to_string(planner.members().size())},
        {PageId::DataFiles, "SYSTEM", ""},
    };
    for (const Item& item : items) {
        if (item.section != nullptr) {
            navSection(item.section);
        }
        Page& p = page(item.id);
        const std::string navId = std::string("##nav") + p.title();
        if (navItem(navId.c_str(), p.icon(), p.title(), item.count, current_ == item.id)) {
            navigate(item.id);
        }
    }

    // ---- timetable health card, pinned to the bottom ----
    const float cardH = px(118);
    const float bottomY = ImGui::GetWindowHeight() - cardH - px(20);
    if (ImGui::GetCursorPosY() < bottomY) {
        ImGui::SetCursorPosY(bottomY);
    }
    const ImVec2 cp = ImGui::GetCursorScreenPos();
    const float cw = ImGui::GetContentRegionAvail().x;
    dl->AddRectFilled(cp, ImVec2(cp.x + cw, cp.y + cardH), col::sidebarCard, px(10));
    const TimetableStatus& st = status();
    const bool generated = !u.timetable().empty();
    const bool valid = generated && st.isValid();
    const ImU32 stateColor = !generated ? col::warning : (valid ? IM_COL32(74, 222, 128, 255) : IM_COL32(248, 113, 113, 255));
    const std::string state = !generated ? "Not generated" : (valid ? "Valid timetable" : "Needs regenerating");
    float y = cp.y + px(12);
    ImGui::PushFont(theme::fonts().captionBold);
    dl->AddText(ImVec2(cp.x + px(14), y), col::sidebarMuted, "TIMETABLE");
    ImGui::PopFont();
    y += px(20);
    dl->AddCircleFilled(ImVec2(cp.x + px(18), y + px(9)), px(4.5f), stateColor, 16);
    ImGui::PushFont(theme::fonts().bodyBold);
    dl->AddText(ImVec2(cp.x + px(30), y), IM_COL32_WHITE, state.c_str());
    ImGui::PopFont();
    y += px(22);
    ImGui::PushFont(theme::fonts().caption);
    const std::string line1 = generated ? ui::format("%d slots  ·  %d exam days", st.slotsUsed, st.daysUsed)
                                        : std::string("Open Timetable to generate it");
    dl->AddText(ImVec2(cp.x + px(14), y), col::sidebarText, line1.c_str());
    y += px(18);
    const ConflictGraph& g = graph();
    const std::string line2 = ui::format("Lower bound %d  ·  %d conflicts", g.lowerBound(), g.edgeCount());
    dl->AddText(ImVec2(cp.x + px(14), y), col::sidebarMuted, line2.c_str());
    if (!generated || !valid) {
        y += px(18);
        const std::string line3 = !generated ? "" : ui::format("%d clash(es), %d unscheduled",
                                                              static_cast<int>(st.clashes.size()),
                                                              static_cast<int>(st.unscheduled.size()));
        dl->AddText(ImVec2(cp.x + px(14), y), IM_COL32(248, 113, 113, 255), line3.c_str());
    }
    ImGui::PopFont();
    ImGui::SetCursorScreenPos(cp);
    if (ImGui::InvisibleButton("##healthcard", ImVec2(cw, cardH))) {
        navigate(PageId::Timetable);
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }

    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}

// ---------------------------------------------------------------------------
// Header and status bar
// ---------------------------------------------------------------------------
void App::drawHeader(Page& current) {
    ImGui::Dummy(ImVec2(0, px(22)));
    ImGui::SetCursorPosX(px(28));
    ImGui::BeginGroup();
    ImGui::PushFont(theme::fonts().title);
    ImGui::TextUnformatted(current.title());
    ImGui::PopFont();
    ImGui::PushFont(theme::fonts().body);
    ui::textMuted(current.subtitle());
    ImGui::PopFont();
    ImGui::EndGroup();

    // right side: save indicator
    const float headerBottom = ImGui::GetCursorPosY();
    const std::string saved = lastSave_ < 0.0 ? std::string(ICON_FLOPPY_DISK "  Auto-save on")
                                               : std::string(ICON_CIRCLE_CHECK "  ") +
                                                     (now() - lastSave_ < 60.0
                                                          ? "Saved just now"
                                                          : ui::format("Saved %d min ago",
                                                                       static_cast<int>((now() - lastSave_) / 60.0)));
    ImGui::PushFont(theme::fonts().caption);
    const ImVec2 ss = ImGui::CalcTextSize(saved.c_str());
    ImGui::PopFont();
    const float right = ImGui::GetWindowWidth() - px(28);
    ImGui::SetCursorPos(ImVec2(right - ss.x - px(16), px(30)));
    ui::badge(saved.c_str(), readOnly_ ? col::warningSoft : col::neutralSoft,
              readOnly_ ? col::warningText : col::textMuted, false);
    ImGui::SetCursorPosY(headerBottom + px(12));
}

void App::drawStatusBar() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, col::surface);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(20), px(8)));
    ImGui::BeginChild("##statusbar", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    const ImVec2 wp = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddLine(wp, ImVec2(wp.x + ImGui::GetWindowWidth(), wp.y), col::border, 1.0f);
    ImGui::PushFont(theme::fonts().caption);
    const University& u = university_;
    ui::textColored(col::textFaint, ICON_FOLDER_OPEN);
    ImGui::SameLine(0, px(6));
    std::string folder = store_.absoluteDirectory();
    if (folder.size() > 70) {
        folder = "..." + folder.substr(folder.size() - 67);
    }
    ui::textMuted(folder.c_str());
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", store_.absoluteDirectory().c_str());
    }
    ImGui::SameLine(0, px(18));
    const std::string counts =
        ui::format("%d students  ·  %d courses  ·  %d registrations  ·  %d exams",
                   static_cast<int>(u.students().size()), static_cast<int>(u.courses().size()),
                   static_cast<int>(u.registrations().size()), static_cast<int>(u.exams().size()));
    ui::textMuted(counts.c_str());
    const TimetableStatus& st = status();
    const bool generated = !u.timetable().empty();
    const bool valid = generated && st.isValid();
    const std::string state = !generated ? "Timetable not generated"
                                         : (valid ? ui::format("Timetable valid  ·  %d slots", st.slotsUsed)
                                                  : ui::format("Timetable has %d clash(es)",
                                                               static_cast<int>(st.clashes.size())));
    const float w = ImGui::CalcTextSize(state.c_str()).x + px(16);
    ImGui::SameLine();
    ui::rightAlign(w);
    ui::dot(!generated ? col::warning : (valid ? col::success : col::danger), 4.0f);
    ImGui::SameLine(0, px(6));
    ui::textMuted(state.c_str());
    ImGui::PopFont();
    ImGui::EndChild();
}

// ---------------------------------------------------------------------------
// Overlays: toasts, confirmation dialog, start-up report
// ---------------------------------------------------------------------------
void App::drawToasts() {
    const double t = now();
    toasts_.erase(std::remove_if(toasts_.begin(), toasts_.end(),
                                 [&](const Toast& toast) {
                                     const double life = toast.kind == ToastKind::Error ? 7.0 : 4.5;
                                     return t - toast.born > life;
                                 }),
                  toasts_.end());
    if (toasts_.empty()) {
        return;
    }
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    float y = vp->WorkPos.y + px(18);
    const float maxW = px(420);
    ImGui::PushFont(theme::fonts().body);
    for (auto it = toasts_.rbegin(); it != toasts_.rend(); ++it) {
        const Toast& toast = *it;
        const double life = toast.kind == ToastKind::Error ? 7.0 : 4.5;
        const double age = t - toast.born;
        float alpha = 1.0f;
        if (age < 0.18) {
            alpha = static_cast<float>(age / 0.18);
        } else if (age > life - 0.6) {
            alpha = static_cast<float>(std::max(0.0, (life - age) / 0.6));
        }
        ImU32 accent = col::success;
        const char* icon = ICON_CIRCLE_CHECK;
        switch (toast.kind) {
        case ToastKind::Success: break;
        case ToastKind::Info: accent = col::accent; icon = ICON_CIRCLE_INFO; break;
        case ToastKind::Warning: accent = col::warning; icon = ICON_TRIANGLE_EXCLAMATION; break;
        case ToastKind::Error: accent = col::danger; icon = ICON_CIRCLE_EXCLAMATION; break;
        }
        const float wrap = maxW - px(58);
        const ImVec2 ts = ImGui::CalcTextSize(toast.text.c_str(), nullptr, false, wrap);
        const float w = ts.x + px(58);
        const float h = ts.y + px(26);
        const float slide = (1.0f - std::min(1.0f, alpha)) * px(16);
        const ImVec2 a(vp->WorkPos.x + vp->WorkSize.x - w - px(22) + slide, y);
        const ImVec2 b(a.x + w, a.y + h);
        dl->AddRectFilled(ImVec2(a.x, a.y + px(3)), ImVec2(b.x, b.y + px(4)), theme::withAlpha(IM_COL32(15, 23, 42, 40), alpha), px(10));
        dl->AddRectFilled(a, b, theme::withAlpha(col::surface, alpha), px(10));
        dl->AddRect(a, b, theme::withAlpha(col::border, alpha), px(10));
        dl->AddRectFilled(a, ImVec2(a.x + px(4), b.y), theme::withAlpha(accent, alpha), px(10), ImDrawFlags_RoundCornersLeft);
        dl->AddText(ImVec2(a.x + px(18), a.y + px(13)), theme::withAlpha(accent, alpha), icon);
        dl->AddText(nullptr, 0.0f, ImVec2(a.x + px(44), a.y + px(13)), theme::withAlpha(col::text, alpha),
                    toast.text.c_str(), nullptr, wrap);
        y += h + px(10);
    }
    ImGui::PopFont();
}

void App::drawConfirm() {
    if (confirmPending_) {
        ImGui::OpenPopup("##confirm");
        confirmPending_ = false;
        confirmOpen_ = true;
    }
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(26), px(22)));
    if (ImGui::BeginPopupModal("##confirm", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar |
                                   ImGuiWindowFlags_NoMove)) {
        ImGui::PushFont(theme::fonts().heading);
        ui::textColored(confirm_.danger ? col::danger : col::accent,
                        confirm_.danger ? ICON_TRIANGLE_EXCLAMATION : ICON_CIRCLE_INFO);
        ImGui::SameLine(0, px(10));
        ImGui::TextUnformatted(confirm_.title.c_str());
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(px(440), px(4)));
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(440));
        ui::textMuted(confirm_.message.c_str());
        ImGui::PopTextWrapPos();
        ImGui::Dummy(ImVec2(0, px(12)));
        const float bw = ui::buttonWidth("Cancel") + ui::buttonWidth(confirm_.confirmLabel.c_str()) + px(10);
        ui::rightAlign(bw);
        if (ui::button("Cancel")) {
            ImGui::CloseCurrentPopup();
            confirmOpen_ = false;
        }
        ImGui::SameLine();
        if (ui::button(confirm_.confirmLabel.c_str(), confirm_.danger ? ui::ButtonKind::Danger : ui::ButtonKind::Primary)) {
            std::function<void()> action = confirm_.action;
            ImGui::CloseCurrentPopup();
            confirmOpen_ = false;
            if (action) {
                action();
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

void App::drawStartupReport() {
    if (startupReportPending_ && !confirmOpen_) {
        ImGui::OpenPopup("##startup");
        startupReportPending_ = false;
    }
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(26), px(22)));
    if (ImGui::BeginPopupModal("##startup", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar |
                                   ImGuiWindowFlags_NoMove)) {
        const bool failed = !startupError_.empty();
        ImGui::PushFont(theme::fonts().heading);
        ui::textColored(failed ? col::danger : col::warning, ICON_TRIANGLE_EXCLAMATION);
        ImGui::SameLine(0, px(10));
        ImGui::TextUnformatted(failed ? "The data files could not be read" : "Some records were skipped");
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(px(500), px(4)));
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + px(500));
        if (failed) {
            ui::textMuted(startupError_.c_str());
            ImGui::Dummy(ImVec2(0, px(6)));
            ui::textMuted("Fix the file in a text editor and try again, or keep a backup of the broken file and "
                          "rebuild the starter data.");
        } else {
            ui::textMuted("The program kept running and skipped these bad records:");
            for (std::size_t i = 0; i < startupWarnings_.size() && i < 10; ++i) {
                ImGui::Bullet();
                ImGui::TextUnformatted(startupWarnings_[i].c_str());
            }
            if (startupWarnings_.size() > 10) {
                ui::textMuted(ui::format("... and %d more", static_cast<int>(startupWarnings_.size() - 10)).c_str());
            }
        }
        ImGui::PopTextWrapPos();
        ImGui::Dummy(ImVec2(0, px(12)));
        if (failed) {
            const float bw = ui::buttonWidth("Try again") + ui::buttonWidth("Rebuild starter data") + px(10);
            ui::rightAlign(bw);
            if (ui::button("Try again")) {
                startupError_.clear();
                ImGui::CloseCurrentPopup();
                startup();
            }
            ImGui::SameLine();
            if (ui::button("Rebuild starter data", ui::ButtonKind::Danger)) {
                const std::string backup = brokenFile_.empty() ? std::string() : store_.backupBrokenFile(brokenFile_);
                startupError_.clear();
                SeedData::populate(university_);
                changed(backup.empty() ? "Starter data rebuilt." : "Starter data rebuilt. Broken file kept as " + backup);
                ImGui::CloseCurrentPopup();
            }
        } else {
            ui::rightAlign(ui::buttonWidth("Continue"));
            if (ui::primaryButton("Continue")) {
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

// ===========================================================================
// Screenshot tour
// ===========================================================================
std::vector<App::TourShot> App::screenshotTour() {
    std::vector<TourShot> shots;
    int index = 1;
    for (const auto& p : pages_) {
        std::string slug;
        for (const char* c = p->title(); *c != '\0'; ++c) {
            slug += *c == ' ' ? '_' : static_cast<char>(std::tolower(static_cast<unsigned char>(*c)));
        }
        for (int view = 0; view < p->tourViews(); ++view) {
            const PageId id = p->id();
            std::string name = ui::format("%02d_%s", index++, slug.c_str());
            if (view > 0) {
                name += "_" + std::to_string(view + 1);
            }
            shots.push_back({name, [id, view](App& app) {
                                 app.navigate(id);
                                 app.page(id).prepareTourView(app, view);
                             }});
        }
    }
    return shots;
}
