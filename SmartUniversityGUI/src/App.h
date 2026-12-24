#pragma once
// ---------------------------------------------------------------------------
// App - the graphical front-end of the Smart University Exam Scheduler.
//
// It owns the SAME model the console program uses (University + DataStore),
// so both programs read and write the same JSON files and share every rule:
// validation, cascading deletes, the conflict graph, the greedy coloring and
// the group planner. The GUI only adds a new way to look at and drive them.
//
//   App   - window layout (sidebar, header, status bar), navigation, saving,
//           toasts, confirmation dialogs and cached derived data
//   Page  - abstract base class; one subclass per screen (see Pages.h)
//
// Every change goes through App::commit / App::changed, which saves the JSON
// files immediately (like the console program) and refreshes the caches.
// ---------------------------------------------------------------------------
#include "ConflictGraph.h"
#include "DataStore.h"
#include "University.h"

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

enum class PageId {
    Dashboard,
    Students,
    Courses,
    Registrations,
    Exams,
    Conflicts,
    Timetable,
    ColoringLab,
    Group,
    DataFiles,
    Count
};

class App;

class Page {
public:
    virtual ~Page();
    virtual PageId id() const = 0;
    virtual const char* title() const = 0;
    virtual const char* subtitle() const = 0;
    virtual const char* icon() const = 0;
    virtual void draw(App& app) = 0;

    // Screenshot tour (--screenshots): number of interesting views and how to show one.
    virtual int tourViews() const { return 1; }
    virtual void prepareTourView(App& app, int view);

protected:
    Page() = default;
    Page(const Page&) = default;
    Page& operator=(const Page&) = default;
};

enum class ToastKind { Success, Info, Warning, Error };

class App {
public:
    App(std::filesystem::path dataDirectory, bool readOnly);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    // Loads the JSON files, or creates the starter data on the first run. Never throws.
    void startup();
    // Draws one frame of the whole user interface (between ImGui::NewFrame and ImGui::Render).
    void frame();

    void navigate(PageId page);
    PageId currentPage() const noexcept { return current_; }
    Page& page(PageId id);

    // ---- model ----
    University& university() noexcept { return university_; }
    const University& university() const noexcept { return university_; }
    DataStore& store() noexcept { return store_; }
    bool readOnly() const noexcept { return readOnly_; }

    // Applies the result of a model operation: saves on success and shows a toast either way.
    bool commit(const OpResult& result);
    // The model was changed directly (e.g. a coloring was applied): save, refresh, optional toast.
    void changed(const std::string& message = std::string());
    bool save();
    bool reloadFromDisk();
    void resetToStarterData();
    int revision() const noexcept { return revision_; }

    // ---- cached derived data, rebuilt only when the data changes ----
    const ConflictGraph& graph();
    const TimetableStatus& status();
    const ConflictGraph& groupGraph();
    ColoringOptions coloringOptions(const TimetableConfig& config) const;

    // ---- formatting helpers shared by the pages ----
    std::string slotLabel(int slot) const;          // "Wed 09 Dec 12:30-14:30"
    std::string groupSlotLabel(int slot) const;     // same, with the group plan's settings
    std::string studentName(const std::string& id) const;
    std::string courseTitle(const std::string& code) const;

    // ---- feedback ----
    void notify(ToastKind kind, const std::string& text);
    void confirm(const std::string& title, const std::string& message, const std::string& confirmLabel, bool danger,
                 std::function<void()> action);
    double now() const;

    // ---- screenshot tour ----
    struct TourShot {
        std::string name;
        std::function<void(App&)> prepare;
    };
    std::vector<TourShot> screenshotTour();

    // Opens a file or folder with the operating system (implemented by the platform layer).
    static std::function<void(const std::string&)> openWithSystem;

private:
    void drawSidebar(float width);
    void drawHeader(Page& page);
    void drawStatusBar();
    void drawToasts();
    void drawConfirm();
    void drawStartupReport();
    void bumpRevision();

    University university_;
    DataStore store_;
    bool readOnly_ = false;
    std::vector<std::unique_ptr<Page>> pages_;
    PageId current_ = PageId::Dashboard;

    int revision_ = 0;
    int graphRevision_ = -1;
    int statusRevision_ = -1;
    int groupRevision_ = -1;
    ConflictGraph graph_;
    ConflictGraph groupGraph_;
    TimetableStatus status_;

    struct Toast {
        ToastKind kind;
        std::string text;
        double born;
    };
    std::vector<Toast> toasts_;

    struct ConfirmRequest {
        std::string title;
        std::string message;
        std::string confirmLabel;
        bool danger = false;
        std::function<void()> action;
    };
    ConfirmRequest confirm_;
    bool confirmPending_ = false;
    bool confirmOpen_ = false;

    std::vector<std::string> startupWarnings_;
    std::string startupError_;
    std::string brokenFile_;
    bool startupReportPending_ = false;
    double lastSave_ = -1.0;
};
