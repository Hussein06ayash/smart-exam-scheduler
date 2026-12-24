#pragma once
// ---------------------------------------------------------------------------
// ConsoleApp - the text menu interface. It owns the model (University), the
// persistence layer (DataStore) and the safe input reader (ConsoleInput).
//
// The class is large, so its member functions are split by topic:
//   ConsoleApp.cpp        start-up, main menu, JSON/data menu
//   ManagementMenus.cpp   students, courses, registrations, exams (CRUD)
//   SchedulingMenus.cpp   conflict reports and the timetable / coloring
//   GroupMenu.cpp         the personal component for our group
// ---------------------------------------------------------------------------
#include "ConsoleInput.h"
#include "DataStore.h"
#include "GraphPicture.h"
#include "University.h"

#include <filesystem>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

class ConsoleApp {
public:
    ConsoleApp(std::istream& in, std::ostream& out, const std::filesystem::path& dataDirectory, bool echoInput);
    int run();

private:
    // ---- ConsoleApp.cpp -------------------------------------------------
    bool startup();
    bool loadWithRecovery();
    void printBanner();
    void printTitle(const std::string& title) const;
    int showMenu(const std::string& title, const std::vector<std::string>& options, const std::string& status = "");
    void report(const OpResult& result);
    void save();
    void dataMenu();
    void viewJsonFile();
    void showDataFolder();
    void takeSnapshot();
    void compareWithSnapshot();
    void reloadFromDisk();
    void resetToStarterData();

    // ---- ManagementMenus.cpp --------------------------------------------
    const Student* pickStudent(const std::string& prompt);
    const Course* pickCourse(const std::string& prompt);
    const Exam* pickExam(const std::string& prompt);

    void studentsMenu();
    void listStudents();
    void viewStudent();
    std::optional<std::string> addStudent();
    void modifyStudent();
    void deleteStudent();
    void searchStudents();

    void coursesMenu();
    void listCourses();
    void viewCourse();
    std::optional<std::string> addCourse(const std::string& presetCode = "");
    void modifyCourse();
    void deleteCourse();

    void registrationsMenu();
    void registerStudent();
    void dropRegistration();
    void showCoursesOfStudent();
    void showClassList();
    void listRegistrations();

    void examsMenu();
    void listExams();
    void viewExam();
    std::optional<std::string> createExam(const std::string& presetCourse = "");
    void modifyExam();
    void deleteExam();
    std::optional<OfficialSlot> askOfficialSlot(const std::string& examId);

    // ---- SchedulingMenus.cpp --------------------------------------------
    void conflictsMenu();
    void timetableMenu();
    void generateTimetable();
    void stepByStepDemo();
    void compareStrategies();
    void viewStudentTimetable();
    void moveExamToSlot();
    void timetableSettings();
    void clearTimetable();
    std::optional<StrategyId> askStrategy(StrategyId suggested);
    ColoringOptions coloringOptions(const TimetableConfig& config) const;
    std::string timetableStatusLine();
    void showColoredGraph();
    void deliverGraphPicture(const ConflictGraph& graph, const TimetableConfig& config, const GraphPictureSpec& spec,
                             const std::string& fileName);

    // ---- GroupMenu.cpp ---------------------------------------------------
    void groupMenu();
    void showGroup();
    void chooseGroupMembers();
    void enterRealExam();
    void showSharedExams();
    void generateGroupTimetable();
    void compareWithOfficial();
    void orderingExperiments();
    void tryOwnOrder();
    void showGroupGraph();
    const Student* pickGroupMember();

    University university_;
    DataStore store_;
    ConsoleInput input_;
    std::ostream& out_;
};
