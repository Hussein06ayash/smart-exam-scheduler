#include "ConsoleApp.h"

#include "ReportBuilder.h"
#include "SeedData.h"
#include "TablePrinter.h"
#include "TextUtils.h"

#include <algorithm>
#include <cstddef>
#include <ostream>

namespace {
const std::size_t kWidth = 78;
} // namespace

ConsoleApp::ConsoleApp(std::istream& in, std::ostream& out, const std::filesystem::path& dataDirectory, bool echoInput)
    : store_(dataDirectory), input_(in, out, echoInput), out_(out) {}

// ===========================================================================
// Start-up and main loop
// ===========================================================================
int ConsoleApp::run() {
    try {
        if (!startup()) {
            return 1;
        }
        for (;;) {
            printBanner();
            const int choice = input_.readMenuChoice(0, 8);
            try {
                switch (choice) {
                case 1: studentsMenu(); break;
                case 2: coursesMenu(); break;
                case 3: registrationsMenu(); break;
                case 4: examsMenu(); break;
                case 5: conflictsMenu(); break;
                case 6: timetableMenu(); break;
                case 7: groupMenu(); break;
                case 8: dataMenu(); break;
                default:
                    save();
                    out_ << "\n  All data saved to " << store_.absoluteDirectory() << "\n  Goodbye!\n";
                    return 0;
                }
            } catch (const InputClosed&) {
                throw;
            } catch (const std::exception& ex) {
                out_ << "\n  ! Unexpected problem: " << ex.what() << "\n";
            }
        }
    } catch (const InputClosed&) {
        // End of input (Ctrl+Z or end of a test script): save and leave quietly.
        try {
            save();
        } catch (const std::exception& ex) {
            out_ << "  ! Could not save on exit: " << ex.what() << "\n";
        }
        out_ << "  Input ended - data saved. Goodbye!\n";
        return 0;
    }
}

bool ConsoleApp::startup() {
    out_ << "\n" << text::repeat('=', kWidth) << "\n  SMART UNIVERSITY EXAM SCHEDULER - starting up\n"
         << text::repeat('=', kWidth) << "\n";
    out_ << "  Data folder: " << store_.absoluteDirectory() << "\n";
    if (!store_.hasExistingData()) {
        out_ << "  No data found here, so we are creating the starter dataset\n"
             << "  (30 students, 16 courses, a 3-person study group with its own exams)...\n";
        SeedData::populate(university_);
        save();
        out_ << "  Done. The JSON files are ready - the timetable is still empty until you generate it.\n";
        input_.pause();
        return true;
    }
    return loadWithRecovery();
}

bool ConsoleApp::loadWithRecovery() {
    for (;;) {
        try {
            const LoadReport report = store_.load(university_);
            out_ << "  Loaded " << university_.students().size() << " students, " << university_.courses().size()
                 << " courses, " << university_.registrations().size() << " registrations, "
                 << university_.exams().size() << " exams.\n";
            if (!report.warnings.empty()) {
                out_ << "  " << text::plural(report.warnings.size(), "warning", "warnings")
                     << " while loading (bad records were skipped, nothing crashed):\n";
                for (std::size_t i = 0; i < report.warnings.size() && i < 12; ++i) {
                    out_ << "    - " << report.warnings[i] << "\n";
                }
                if (report.warnings.size() > 12) {
                    out_ << "    ... and " << (report.warnings.size() - 12) << " more\n";
                }
            }
            return true;
        } catch (const DataFileError& error) {
            out_ << "\n  ! Could not read the data files.\n  ! " << error.what() << "\n\n";
            out_ << "    1  I fixed the file in Notepad - try again\n";
            out_ << "    2  Keep a backup of the broken file and rebuild the starter data\n";
            out_ << "    0  Exit without changing anything\n";
            const int choice = input_.readMenuChoice(0, 2);
            if (choice == 0) {
                return false;
            }
            if (choice == 2) {
                const std::string backup = store_.backupBrokenFile(error.fileName());
                if (!backup.empty()) {
                    out_ << "  Broken file kept as " << backup << "\n";
                }
                SeedData::populate(university_);
                save();
                out_ << "  Starter data rebuilt.\n";
                return true;
            }
        }
    }
}

void ConsoleApp::printTitle(const std::string& title) const {
    out_ << "\n" << text::repeat('-', kWidth) << "\n  " << title << "\n" << text::repeat('-', kWidth) << "\n";
}

std::string ConsoleApp::timetableStatusLine() {
    const Timetable& tt = university_.timetable();
    if (tt.empty()) {
        return "not generated yet (menu 6 > 1)";
    }
    const TimetableStatus status = university_.timetableStatus();
    std::string line = std::to_string(status.slotsUsed) + " slots over " + std::to_string(status.daysUsed) + " day(s)";
    if (status.isValid()) {
        line += " - VALID";
    } else {
        line += " - " + std::to_string(status.clashes.size()) + " clash(es), " +
                std::to_string(status.unscheduled.size()) + " unscheduled: REGENERATE";
    }
    if (!tt.strategy().empty()) {
        line += "  [" + tt.strategy() + "]";
    }
    return line;
}

void ConsoleApp::printBanner() {
    const std::string rule(kWidth, '=');
    out_ << "\n" << rule << "\n";
    out_ << "   SMART UNIVERSITY EXAM SCHEDULER" << text::padLeft("greedy graph coloring  ", kWidth - 33) << "\n";
    out_ << rule << "\n";
    out_ << "   Data      : " << store_.absoluteDirectory() << "\n";
    out_ << "   Records   : " << university_.students().size() << " students | " << university_.courses().size()
         << " courses | " << university_.registrations().size() << " registrations | " << university_.exams().size()
         << " exams\n";
    out_ << "   Timetable : " << timetableStatusLine() << "\n";
    out_ << text::repeat('-', kWidth) << "\n";
    const std::vector<std::pair<std::string, std::string>> rows = {
        {"1  Students", "5  Conflict detection & reports"},
        {"2  Courses", "6  Timetable (greedy graph coloring)"},
        {"3  Registrations", "7  Our group - personal exam plan"},
        {"4  Exams", "8  JSON files (view / reload / before-after)"},
    };
    for (const auto& row : rows) {
        out_ << "    " << text::padRight(row.first, 30) << row.second << "\n";
    }
    out_ << "    0  Save and exit\n";
}

int ConsoleApp::showMenu(const std::string& title, const std::vector<std::string>& options, const std::string& status) {
    printTitle(title);
    if (!status.empty()) {
        out_ << status << "\n\n";
    }
    for (std::size_t i = 0; i < options.size(); ++i) {
        out_ << "    " << (i + 1) << "  " << options[i] << "\n";
    }
    out_ << "    0  Back\n";
    return input_.readMenuChoice(0, static_cast<int>(options.size()));
}

void ConsoleApp::report(const OpResult& result) {
    out_ << "\n  " << (result.ok ? "OK: " : "! ") << result.message << "\n";
    if (result.ok) {
        save();
    }
}

void ConsoleApp::save() {
    store_.save(university_);
    out_ << "  [saved to JSON]\n";
}

// ===========================================================================
// Data / JSON menu
// ===========================================================================
void ConsoleApp::dataMenu() {
    for (;;) {
        std::string status = "  Folder: " + store_.absoluteDirectory();
        status += store_.hasSnapshot() ? "\n  BEFORE snapshot taken at " + store_.snapshotTakenAt()
                                       : "\n  No BEFORE snapshot yet (option 3)";
        const int choice = showMenu("JSON DATA FILES",
                                    {"View a JSON file", "File overview (sizes and record counts)",
                                     "Take a BEFORE snapshot of all JSON files",
                                     "Compare JSON files now (AFTER) with the snapshot",
                                     "Reload all data from disk (after editing a file by hand)", "Save all data now",
                                     "Reset everything to the starter data"},
                                    status);
        switch (choice) {
        case 0: return;
        case 1: viewJsonFile(); break;
        case 2: showDataFolder(); break;
        case 3: takeSnapshot(); break;
        case 4: compareWithSnapshot(); break;
        case 5: reloadFromDisk(); break;
        case 6: save(); break;
        case 7: resetToStarterData(); break;
        default: break;
        }
        input_.pause();
    }
}

void ConsoleApp::viewJsonFile() {
    const std::vector<std::string> files = DataStore::dataFiles();
    out_ << "\n";
    for (std::size_t i = 0; i < files.size(); ++i) {
        out_ << "    " << (i + 1) << "  " << files[i] << "\n";
    }
    const std::optional<int> pick =
        input_.readInt("  Which file? (1-" + std::to_string(files.size()) + ", Enter = cancel): ", 1,
                       static_cast<int>(files.size()), true);
    if (!pick) {
        return;
    }
    const std::string& name = files[static_cast<std::size_t>(*pick - 1)];
    const std::string content = store_.readRaw(name);
    if (content.empty()) {
        out_ << "  (" << name << " does not exist yet or is empty)\n";
        return;
    }
    const std::vector<std::string> lines = text::split(content, '\n');
    out_ << "\n  ----- " << name << "  (" << lines.size() << " lines) -----\n";
    const std::size_t page = 60;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        out_ << "  " << text::padLeft(std::to_string(i + 1), 4) << " | " << lines[i] << "\n";
        if ((i + 1) % page == 0 && i + 1 < lines.size()) {
            const std::string more =
                input_.readLine("  -- " + std::to_string(lines.size() - i - 1) + " more lines: Enter = next page, q = stop -- ");
            if (text::toLower(more) == "q") {
                return;
            }
        }
    }
    out_ << "  ----- end of " << name << " -----\n";
}

void ConsoleApp::showDataFolder() {
    out_ << "\n  Data folder: " << store_.absoluteDirectory() << "\n"
         << "  (open it in File Explorer to show the files live during the demo)\n\n";
    TablePrinter t({"File", "Exists", "Size (bytes)", "Records"});
    t.align(2, TablePrinter::Align::Right).align(3, TablePrinter::Align::Right);
    for (const FileInfo& info : store_.describeFiles()) {
        t.addRow({info.name, info.exists ? "yes" : "no", info.exists ? std::to_string(info.bytes) : "-",
                  info.records < 0 ? (info.exists ? "unreadable" : "-") : std::to_string(info.records)});
    }
    out_ << t.render();
    out_ << "  Records = array items; for the timetables it is the number of scheduled exams.\n";
}

void ConsoleApp::takeSnapshot() {
    save();
    store_.takeSnapshot();
    out_ << "  BEFORE snapshot saved in data/snapshots/before/ (" << store_.snapshotTakenAt() << ").\n"
         << "  Now change things (add a student, generate the timetable...) and use option 4 to see the difference.\n";
}

void ConsoleApp::compareWithSnapshot() {
    if (!store_.hasSnapshot()) {
        out_ << "  ! No snapshot yet - use option 3 first.\n";
        return;
    }
    save();
    const std::vector<FileDiff> diffs = store_.compareWithSnapshot();
    out_ << "\n  BEFORE = snapshot from " << store_.snapshotTakenAt() << "   AFTER = files on disk right now\n\n";
    TablePrinter t({"File", "Before", "After", "Added", "Removed", "Changed"});
    for (std::size_t c = 1; c <= 5; ++c) {
        t.align(c, TablePrinter::Align::Right);
    }
    for (const FileDiff& d : diffs) {
        t.addRow({d.name, std::to_string(d.recordsBefore), std::to_string(d.recordsNow), std::to_string(d.added.size()),
                  std::to_string(d.removed.size()), std::to_string(d.changed.size())});
    }
    out_ << t.render();
    auto show = [this](const char* label, const std::vector<std::string>& items) {
        if (items.empty()) {
            return;
        }
        out_ << "      " << label << ": ";
        std::vector<std::string> shown(items.begin(), items.begin() + static_cast<std::ptrdiff_t>(std::min<std::size_t>(items.size(), 6)));
        out_ << text::join(shown, " | ");
        if (items.size() > 6) {
            out_ << " | ... (+" << (items.size() - 6) << ")";
        }
        out_ << "\n";
    };
    bool anyChange = false;
    for (const FileDiff& d : diffs) {
        if (d.added.empty() && d.removed.empty() && d.changed.empty()) {
            continue;
        }
        anyChange = true;
        out_ << "\n  " << d.name << "\n";
        show("+ added  ", d.added);
        show("- removed", d.removed);
        show("~ changed", d.changed);
    }
    if (!anyChange) {
        out_ << "\n  No differences - the files are identical to the snapshot.\n";
    }
}

void ConsoleApp::reloadFromDisk() {
    out_ << "  Reloading every JSON file from " << store_.absoluteDirectory() << " ...\n";
    if (!loadWithRecovery()) {
        out_ << "  Reload cancelled - the data in memory was NOT changed.\n";
    }
}

void ConsoleApp::resetToStarterData() {
    out_ << "  This replaces ALL current data (students, courses, exams, timetables) with the starter dataset.\n";
    if (!input_.confirm("  Are you sure?")) {
        out_ << "  Cancelled.\n";
        return;
    }
    SeedData::populate(university_);
    save();
    out_ << "  Starter data restored. The timetable is empty again.\n";
}
