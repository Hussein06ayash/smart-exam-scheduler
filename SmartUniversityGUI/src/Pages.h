#pragma once
// ---------------------------------------------------------------------------
// Pages - one class per screen of the GUI. Each page keeps only its own view
// state (search text, selection, open dialog, animation step); the data
// itself always lives in the University model owned by App.
// ---------------------------------------------------------------------------
#include "App.h"
#include "ColoringStrategies.h"
#include "Scheduler.h"
#include "imgui.h"

#include <map>
#include <set>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
class DashboardPage final : public Page {
public:
    PageId id() const override { return PageId::Dashboard; }
    const char* title() const override { return "Dashboard"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;

private:
    int strategy_ = 4; // DSatur
};

// ---------------------------------------------------------------------------
class StudentsPage final : public Page {
public:
    PageId id() const override { return PageId::Students; }
    const char* title() const override { return "Students"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;
    int tourViews() const override { return 2; }
    void prepareTourView(App& app, int view) override;

private:
    void drawTable(App& app, float height);
    void drawDetails(App& app);
    void drawDialog(App& app);
    void openDialog(App& app, const std::string& editId);

    std::string search_;
    int filter_ = 0; // 0 all, 1 group members
    std::string selected_;
    int registerPick_ = -1;
    std::string registerSearch_;
    // dialog
    bool dialogRequested_ = false;
    bool editing_ = false;
    std::string formId_, formName_, formMajor_, formError_;
    int formYear_ = 1;
};

// ---------------------------------------------------------------------------
class CoursesPage final : public Page {
public:
    PageId id() const override { return PageId::Courses; }
    const char* title() const override { return "Courses"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;
    void prepareTourView(App& app, int view) override;

private:
    void drawDialog(App& app);
    std::string search_;
    std::string selected_;
    bool dialogRequested_ = false;
    bool editing_ = false;
    std::string formCode_, formTitle_, formDepartment_, formError_;
    int formCredits_ = 3;
};

// ---------------------------------------------------------------------------
class RegistrationsPage final : public Page {
public:
    PageId id() const override { return PageId::Registrations; }
    const char* title() const override { return "Registrations"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;

private:
    std::string search_;
    int studentPick_ = -1;
    int coursePick_ = -1;
};

// ---------------------------------------------------------------------------
class ExamsPage final : public Page {
public:
    PageId id() const override { return PageId::Exams; }
    const char* title() const override { return "Exams"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;
    int tourViews() const override { return 2; }
    void prepareTourView(App& app, int view) override;

private:
    void drawDialog(App& app);
    void openDialog(App& app, const std::string& editId);
    std::string search_;
    std::string selected_;
    bool dialogRequested_ = false;
    bool editing_ = false;
    std::string formId_, formDate_, formStart_, formEnd_, formError_;
    int formCourse_ = 0;
    int formType_ = 0;
    int formDuration_ = 120;
    bool formOfficial_ = false;
};

// ---------------------------------------------------------------------------
class ConflictsPage final : public Page {
public:
    PageId id() const override { return PageId::Conflicts; }
    const char* title() const override { return "Conflicts"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;
    int tourViews() const override { return 3; }
    void prepareTourView(App& app, int view) override;

private:
    void drawPairs(App& app);
    void drawMatrix(App& app);
    void drawInspector(App& app);
    void drawLoads(App& app);
    void drawCheck(App& app);
    int tab_ = 0;
    std::string search_;
    int inspect_ = 0;
};

// ---------------------------------------------------------------------------
class TimetablePage final : public Page {
public:
    PageId id() const override { return PageId::Timetable; }
    const char* title() const override { return "Timetable"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;
    int tourViews() const override { return 3; }
    void prepareTourView(App& app, int view) override;

private:
    void drawGenerate(App& app);
    void drawList(App& app);
    void drawStudentView(App& app);
    void drawMove(App& app);
    void drawSettings(App& app);
    void loadSettings(App& app);
    int tab_ = 0;
    int strategy_ = 4; // DSatur
    int studentPick_ = 0;
    int movePick_ = 0;
    // settings form
    int settingsRevision_ = -1;
    std::string startDate_;
    std::vector<std::pair<std::string, std::string>> periods_;
    bool excluded_[7] = {};
    int maxPerSlot_ = 0;
    std::string settingsError_;
};

// ---------------------------------------------------------------------------
class ColoringLabPage final : public Page {
public:
    PageId id() const override { return PageId::ColoringLab; }
    const char* title() const override { return "Coloring Lab"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;
    int tourViews() const override { return 3; }
    void prepareTourView(App& app, int view) override;

private:
    void rebuild(App& app);
    const ConflictGraph& activeGraph(App& app);
    void drawControls(App& app);
    void drawStepPanel(App& app);
    void drawTrace(App& app);
    void drawComparison(App& app);
    std::vector<int> colorsAtStep() const;

    int graphChoice_ = 0; // 0 university, 1 our group
    int strategy_ = 4;    // DSatur
    int builtRevision_ = -1;
    int builtGraph_ = -1;
    int builtStrategy_ = -1;
    ColoringResult result_;
    std::vector<ImVec2> layout_;
    int step_ = 0;
    bool playing_ = false;
    float speed_ = 2.0f; // steps per second
    double lastAdvance_ = 0.0;
    double stepStarted_ = 0.0;
    // comparison (cached per revision + graph)
    int comparedRevision_ = -1;
    int comparedGraph_ = -1;
    std::vector<StrategyComparison> comparison_;
    std::map<int, int> histogram_;
    int histogramTrials_ = 500;
    bool scrollToCompare_ = false;
    int lastTraceStep_ = -1;
};

// ---------------------------------------------------------------------------
class GroupPage final : public Page {
public:
    PageId id() const override { return PageId::Group; }
    const char* title() const override { return "Our Group"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;
    int tourViews() const override { return 2; }
    void prepareTourView(App& app, int view) override;

private:
    void drawMembers(App& app);
    void drawGraph(App& app);
    void drawPlan(App& app);
    void drawExamTable(App& app);
    void drawComparison(App& app);
    void drawPersonal(App& app);
    void drawMembersDialog(App& app);
    void drawExamDialog(App& app);
    int strategy_ = 4;
    int periodsPerDay_ = 3;
    bool membersRequested_ = false;
    std::set<std::string> memberPick_;
    std::string memberSearch_;
    bool examRequested_ = false;
    int formMember_ = 0;
    std::string formCode_, formTitle_, formDepartment_, formDate_, formStart_, formEnd_, formError_;
    int formCredits_ = 3;
    int formDuration_ = 120;
    bool scrollToCompare_ = false;
};

// ---------------------------------------------------------------------------
class DataFilesPage final : public Page {
public:
    PageId id() const override { return PageId::DataFiles; }
    const char* title() const override { return "Data Files"; }
    const char* subtitle() const override;
    const char* icon() const override;
    void draw(App& app) override;

private:
    int selected_ = 0;
    int loadedRevision_ = -1;
    int loadedFile_ = -1;
    std::string raw_;
    bool showDiff_ = false;
    std::vector<FileDiff> diffs_;
};

// ---------------------------------------------------------------------------
// Pieces shared by several pages (PageCommon.cpp)
// ---------------------------------------------------------------------------
namespace common {
std::vector<std::string> strategyNames();
StrategyId strategyAt(int index);
// Calendar grid: one row per exam day, one column per period. `forGroup`
// labels each exam with the members who sit it.
void calendar(App& app, const Timetable& timetable, bool forGroup, bool compact);
// Tooltip body for one exam (course, students, slot, official date).
void examTooltip(App& app, const std::string& examId, bool groupPlan);
// "Malek, Hussein" or "all 3" for the given student IDs (group members only).
std::string memberShortNames(App& app, const std::vector<std::string>& studentIds, bool initialsOnly);
// Searchable combo over a list of labels; returns true when the selection changed.
bool searchableCombo(const char* id, int& current, const std::vector<std::string>& items, std::string& filter,
                     float width, const char* placeholder);
} // namespace common
