#pragma once
// ---------------------------------------------------------------------------
// DataStore - reads and writes the JSON files in the data folder.
//
//   students.json        [ {id, name, major, year, groupMember} ]
//   courses.json         [ {code, title, credits, department} ]
//   registrations.json   [ {studentId, courseCode} ]
//   exams.json           [ {id, courseCode, type, durationMinutes, official} ]
//   timetable.json       { strategy, totalSlots, config, slots:[...] }
//   group_timetable.json { the personalized timetable for our group }
//
// Loading is defensive: a syntax error reports file + line + column, and a
// record that points at something missing (e.g. a registration for a deleted
// student) is skipped with a warning instead of crashing the program.
//
// It also keeps a "before" snapshot so the demo can show exactly which
// records changed in each file after running the program.
// ---------------------------------------------------------------------------
#include "Json.h"
#include "Timetable.h"

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

class University;

class DataFileError : public std::runtime_error {
public:
    DataFileError(const std::string& fileName, const std::string& message);
    const std::string& fileName() const noexcept { return fileName_; }

private:
    std::string fileName_;
};

struct LoadReport {
    std::vector<std::string> warnings;
};

struct FileInfo {
    std::string name;
    bool exists = false;
    std::uintmax_t bytes = 0;
    int records = -1; // -1 = unreadable
};

struct FileDiff {
    std::string name;
    bool inSnapshot = false;
    bool existsNow = false;
    int recordsBefore = 0;
    int recordsNow = 0;
    std::vector<std::string> added;
    std::vector<std::string> removed;
    std::vector<std::string> changed;
};

class DataStore {
public:
    static constexpr const char* kStudents = "students.json";
    static constexpr const char* kCourses = "courses.json";
    static constexpr const char* kRegistrations = "registrations.json";
    static constexpr const char* kExams = "exams.json";
    static constexpr const char* kTimetable = "timetable.json";
    static constexpr const char* kGroupTimetable = "group_timetable.json";

    explicit DataStore(std::filesystem::path directory);

    // Finds the data folder whether the program runs from Visual Studio (F5),
    // from x64\Debug, or from the command line.
    static std::filesystem::path locateDataDirectory(const std::string& overridePath);
    static std::vector<std::string> dataFiles();

    const std::filesystem::path& directory() const noexcept { return directory_; }
    std::string absoluteDirectory() const;
    bool hasExistingData() const;

    LoadReport load(University& university) const; // throws DataFileError on malformed JSON
    void save(const University& university) const;

    std::vector<FileInfo> describeFiles() const;
    std::string readRaw(const std::string& fileName) const;
    void writeText(const std::string& fileName, const std::string& content) const;
    std::string backupBrokenFile(const std::string& fileName) const;

    // ---- before / after snapshots ----
    void takeSnapshot() const;
    bool hasSnapshot() const;
    std::string snapshotTakenAt() const;
    std::vector<FileDiff> compareWithSnapshot() const;

private:
    JsonValue readJson(const std::filesystem::path& path, const std::string& displayName) const;
    void writeJson(const std::string& fileName, const JsonValue& value) const;
    static JsonValue timetableToJson(const University& university, const Timetable& timetable, const std::string& title,
                                     bool forGroup);
    static void timetableFromJson(const JsonValue& json, const University& university, Timetable& timetable,
                                  const std::string& fileName, std::vector<std::string>& warnings);
    std::filesystem::path snapshotDirectory() const;

    std::filesystem::path directory_;
};
