#include "DataStore.h"

#include "DateTime.h"
#include "TextUtils.h"
#include "University.h"

#include <algorithm>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

DataFileError::DataFileError(const std::string& fileName, const std::string& message)
    : std::runtime_error(fileName + ": " + message), fileName_(fileName) {}

DataStore::DataStore(fs::path directory) : directory_(std::move(directory)) {
    std::error_code ec;
    fs::create_directories(directory_, ec);
    if (ec) {
        throw DataFileError(directory_.string(), "cannot create data folder (" + ec.message() + ")");
    }
}

std::vector<std::string> DataStore::dataFiles() {
    return {kStudents, kCourses, kRegistrations, kExams, kTimetable, kGroupTimetable};
}

fs::path DataStore::locateDataDirectory(const std::string& overridePath) {
    if (!overridePath.empty()) {
        return fs::path(overridePath);
    }
    // Visual Studio runs the program from the project folder (F5), but the .exe
    // itself sits in x64\Debug - so look in a few likely places.
    const std::vector<fs::path> candidates = {
        "data", "SmartUniversity/data", "../data", "../SmartUniversity/data", "../../data", "../../SmartUniversity/data",
        "../../../SmartUniversity/data"};
    for (const fs::path& candidate : candidates) {
        std::error_code ec;
        if (fs::exists(candidate / kStudents, ec)) {
            return candidate;
        }
    }
    return fs::path("data");
}

std::string DataStore::absoluteDirectory() const {
    std::error_code ec;
    const fs::path absolute = fs::weakly_canonical(fs::absolute(directory_, ec), ec);
    return ec ? directory_.string() : absolute.string();
}

bool DataStore::hasExistingData() const {
    std::error_code ec;
    return fs::exists(directory_ / kStudents, ec);
}

// ===========================================================================
// Low-level file IO
// ===========================================================================
JsonValue DataStore::readJson(const fs::path& path, const std::string& displayName) const {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw DataFileError(displayName, "cannot open file");
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    try {
        return JsonValue::parse(buffer.str());
    } catch (const JsonParseError& ex) {
        throw DataFileError(displayName, ex.what());
    }
}

void DataStore::writeJson(const std::string& fileName, const JsonValue& value) const {
    writeText(fileName, value.dump(2));
}

void DataStore::writeText(const std::string& fileName, const std::string& content) const {
    const fs::path target = directory_ / fileName;
    fs::path temp = target;
    temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) {
            throw DataFileError(fileName, "cannot write to the data folder");
        }
        out << content;
        if (!out) {
            throw DataFileError(fileName, "write failed (disk full?)");
        }
    }
    // Write-then-rename: a crash mid-save never leaves a half-written file.
    std::error_code ec;
    fs::rename(temp, target, ec);
    if (ec) {
        std::error_code ignore;
        fs::remove(temp, ignore);
        std::ofstream out(target, std::ios::binary | std::ios::trunc);
        out << content;
        if (!out) {
            throw DataFileError(fileName, "cannot replace file (is it locked by another program?)");
        }
    }
}

std::string DataStore::readRaw(const std::string& fileName) const {
    std::ifstream in(directory_ / fileName, std::ios::binary);
    if (!in) {
        return "";
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    std::string content = buffer.str();
    content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
    return content;
}

std::string DataStore::backupBrokenFile(const std::string& fileName) const {
    std::string stamp = timeutil::utcTimestampNow(); // 2026-12-02T09:15:00Z -> 20261202-091500
    stamp.erase(std::remove_if(stamp.begin(), stamp.end(), [](char c) { return c == '-' || c == ':' || c == 'Z'; }),
                stamp.end());
    std::replace(stamp.begin(), stamp.end(), 'T', '-');
    const std::string backupName = fileName + ".broken-" + stamp;
    std::error_code ec;
    fs::rename(directory_ / fileName, directory_ / backupName, ec);
    return ec ? std::string() : backupName;
}

// ===========================================================================
// Timetable <-> JSON
// ===========================================================================
JsonValue DataStore::timetableToJson(const University& university, const Timetable& timetable, const std::string& title,
                                     bool forGroup) {
    JsonValue root = JsonValue::makeObject();
    root.set("title", title);
    root.set("generatedAt", timetable.generatedAt().empty() ? JsonValue(nullptr) : JsonValue(timetable.generatedAt()));
    root.set("strategy", timetable.strategy().empty() ? JsonValue(nullptr) : JsonValue(timetable.strategy()));
    root.set("totalSlots", timetable.slotsUsed());
    root.set("examDays", timetable.daysUsed());
    root.set("config", timetable.config().toJson());

    std::set<std::string> members;
    if (forGroup) {
        members = university.groupMemberIds();
    }
    JsonValue slots = JsonValue::makeArray();
    for (const auto& entry : timetable.examsBySlot()) {
        const SlotInfo info = timetable.config().slotInfo(entry.first);
        JsonValue slot = JsonValue::makeObject();
        slot.set("slot", entry.first + 1);
        slot.set("date", info.date.iso());
        slot.set("day", timeutil::weekdayShortName(info.date.weekday()));
        slot.set("start", timeutil::formatClock(info.period.startMinutes));
        slot.set("end", timeutil::formatClock(info.period.endMinutes));
        JsonValue exams = JsonValue::makeArray();
        for (const std::string& examId : entry.second) {
            JsonValue e = JsonValue::makeObject();
            e.set("examId", examId);
            e.set("course", university.examLabel(examId));
            const std::vector<std::string> students = university.studentsOfExam(examId);
            if (forGroup) {
                JsonValue who = JsonValue::makeArray();
                for (const std::string& sid : students) {
                    if (members.count(sid) > 0) {
                        who.push(university.students().find(sid)->name());
                    }
                }
                e.set("members", who);
            } else {
                e.set("students", static_cast<int>(students.size()));
            }
            exams.push(e);
        }
        slot.set("exams", exams);
        slots.push(slot);
    }
    root.set("slots", slots);
    return root;
}

void DataStore::timetableFromJson(const JsonValue& json, const University& university, Timetable& timetable,
                                  const std::string& fileName, std::vector<std::string>& warnings) {
    timetable = Timetable();
    if (!json.isObject()) {
        warnings.push_back(fileName + ": expected a JSON object - timetable ignored");
        return;
    }
    if (json.has("config")) {
        timetable.config() = TimetableConfig::fromJson(json.get("config"), warnings);
    }
    if (!json.has("slots") || !json.get("slots").isArray()) {
        return;
    }
    for (const JsonValue& slot : json.get("slots").elements()) {
        if (!slot.isObject() || !slot.has("exams") || !slot.get("exams").isArray()) {
            warnings.push_back(fileName + ": a slot entry is malformed and was skipped");
            continue;
        }
        const int number = slot.getInt("slot", 0);
        if (number < 1 || number > 200) {
            warnings.push_back(fileName + ": slot number " + std::to_string(number) + " is invalid - skipped");
            continue;
        }
        for (const JsonValue& e : slot.get("exams").elements()) {
            const std::string examId =
                text::normalizeId(e.isString() ? e.asString() : (e.isObject() ? e.getString("examId") : ""));
            if (!university.exams().contains(examId)) {
                warnings.push_back(fileName + ": exam \"" + examId + "\" no longer exists - removed from timetable");
                continue;
            }
            if (timetable.isScheduled(examId)) {
                warnings.push_back(fileName + ": exam " + examId + " listed twice - first slot kept");
                continue;
            }
            timetable.assign(examId, number - 1);
        }
    }
    timetable.setGeneratedBy(json.getString("strategy"), json.getString("generatedAt"));
}

// ===========================================================================
// Load / save everything
// ===========================================================================
LoadReport DataStore::load(University& university) const {
    LoadReport report;
    University fresh; // load into a temporary - if anything throws, the current data is untouched

    auto readArrayFile = [this, &report](const char* name) {
        const fs::path path = directory_ / name;
        std::error_code ec;
        if (!fs::exists(path, ec)) {
            report.warnings.push_back(std::string(name) + " not found - starting with an empty list");
            return JsonValue::makeArray();
        }
        return readJson(path, name);
    };

    const JsonValue coursesJson = readArrayFile(kCourses);
    const JsonValue studentsJson = readArrayFile(kStudents);
    const JsonValue registrationsJson = readArrayFile(kRegistrations);
    const JsonValue examsJson = readArrayFile(kExams);

    try {
        fresh.mutableCourses().loadFromJson(coursesJson, "course", report.warnings);
    } catch (const JsonError& ex) {
        throw DataFileError(kCourses, ex.what());
    }
    try {
        fresh.mutableStudents().loadFromJson(studentsJson, "student", report.warnings);
    } catch (const JsonError& ex) {
        throw DataFileError(kStudents, ex.what());
    }

    if (!registrationsJson.isArray()) {
        throw DataFileError(kRegistrations, "file must contain a JSON array [ ... ]");
    }
    for (std::size_t i = 0; i < registrationsJson.size(); ++i) {
        const std::string where = "registration #" + std::to_string(i + 1);
        try {
            const Registration reg = Registration::fromJson(registrationsJson.at(i));
            if (!fresh.students().contains(reg.studentId())) {
                report.warnings.push_back(where + " skipped: unknown student " + reg.studentId());
            } else if (!fresh.courses().contains(reg.courseCode())) {
                report.warnings.push_back(where + " skipped: unknown course " + reg.courseCode());
            } else if (!fresh.mutableRegistrations().add(reg.studentId(), reg.courseCode())) {
                report.warnings.push_back(where + " skipped: duplicate");
            }
        } catch (const std::exception& ex) {
            report.warnings.push_back(where + " skipped: " + ex.what());
        }
    }

    try {
        fresh.mutableExams().loadFromJson(examsJson, "exam", report.warnings);
    } catch (const JsonError& ex) {
        throw DataFileError(kExams, ex.what());
    }
    for (const std::string& examId : fresh.exams().keys()) {
        const Exam* exam = fresh.exams().find(examId);
        if (!fresh.courses().contains(exam->courseCode())) {
            report.warnings.push_back("exam " + examId + " skipped: unknown course " + exam->courseCode());
            fresh.mutableExams().remove(examId);
        }
    }

    std::error_code ec;
    if (fs::exists(directory_ / kTimetable, ec)) {
        timetableFromJson(readJson(directory_ / kTimetable, kTimetable), fresh, fresh.timetable(), kTimetable,
                          report.warnings);
    }
    if (fs::exists(directory_ / kGroupTimetable, ec)) {
        timetableFromJson(readJson(directory_ / kGroupTimetable, kGroupTimetable), fresh, fresh.groupTimetable(),
                          kGroupTimetable, report.warnings);
    }

    university = std::move(fresh);
    return report;
}

void DataStore::save(const University& university) const {
    writeJson(kStudents, university.students().toJson());
    writeJson(kCourses, university.courses().toJson());
    writeJson(kRegistrations, university.registrations().toJson());
    writeJson(kExams, university.exams().toJson());
    writeJson(kTimetable, timetableToJson(university, university.timetable(), "University exam timetable", false));
    writeJson(kGroupTimetable,
              timetableToJson(university, university.groupTimetable(), "Personal timetable for our group", true));
}

// ===========================================================================
// File overview
// ===========================================================================
std::vector<FileInfo> DataStore::describeFiles() const {
    std::vector<FileInfo> infos;
    for (const std::string& name : dataFiles()) {
        FileInfo info;
        info.name = name;
        std::error_code ec;
        const fs::path path = directory_ / name;
        info.exists = fs::exists(path, ec);
        if (info.exists) {
            info.bytes = fs::file_size(path, ec);
            try {
                const JsonValue json = readJson(path, name);
                if (json.isArray()) {
                    info.records = static_cast<int>(json.size());
                } else if (json.isObject() && json.has("slots") && json.get("slots").isArray()) {
                    int exams = 0;
                    for (const JsonValue& slot : json.get("slots").elements()) {
                        exams += slot.isObject() && slot.has("exams") ? static_cast<int>(slot.get("exams").size()) : 0;
                    }
                    info.records = exams;
                }
            } catch (const std::exception&) {
                info.records = -1;
            }
        }
        infos.push_back(info);
    }
    return infos;
}

// ===========================================================================
// Snapshots ("JSON before and after")
// ===========================================================================
fs::path DataStore::snapshotDirectory() const {
    return directory_ / "snapshots" / "before";
}

void DataStore::takeSnapshot() const {
    const fs::path snap = snapshotDirectory();
    std::error_code ec;
    fs::create_directories(snap, ec);
    if (ec) {
        throw DataFileError("snapshots", "cannot create snapshot folder (" + ec.message() + ")");
    }
    for (const std::string& name : dataFiles()) {
        std::error_code fileEc;
        if (fs::exists(directory_ / name, fileEc)) {
            fs::copy_file(directory_ / name, snap / name, fs::copy_options::overwrite_existing, fileEc);
            if (fileEc) {
                throw DataFileError(name, "snapshot copy failed (" + fileEc.message() + ")");
            }
        } else {
            fs::remove(snap / name, fileEc);
        }
    }
    std::ofstream stamp(snap / "taken_at.txt", std::ios::binary | std::ios::trunc);
    stamp << timeutil::utcTimestampNow();
}

bool DataStore::hasSnapshot() const {
    std::error_code ec;
    return fs::exists(snapshotDirectory() / "taken_at.txt", ec);
}

std::string DataStore::snapshotTakenAt() const {
    std::ifstream in(snapshotDirectory() / "taken_at.txt");
    std::string stamp;
    std::getline(in, stamp);
    return stamp;
}

namespace {

// Flattens a data file into "record key -> record content" so two versions can be diffed.
std::map<std::string, std::string> recordMap(const std::string& fileName, const JsonValue& json) {
    std::map<std::string, std::string> records;
    if (json.isArray()) {
        for (const JsonValue& item : json.elements()) {
            if (!item.isObject()) {
                continue;
            }
            std::string key;
            if (fileName == DataStore::kRegistrations) {
                key = item.getString("studentId") + " -> " + item.getString("courseCode");
            } else if (fileName == DataStore::kCourses) {
                key = item.getString("code");
            } else {
                key = item.getString("id");
            }
            records[key] = item.dump(0);
        }
    } else if (json.isObject() && json.has("slots") && json.get("slots").isArray()) {
        for (const JsonValue& slot : json.get("slots").elements()) {
            if (!slot.isObject() || !slot.has("exams") || !slot.get("exams").isArray()) {
                continue;
            }
            const std::string where = "slot " + std::to_string(slot.getInt("slot", 0)) + " (" +
                                      slot.getString("day") + " " + slot.getString("date") + " " +
                                      slot.getString("start") + ")";
            for (const JsonValue& e : slot.get("exams").elements()) {
                if (e.isObject()) {
                    records[e.getString("examId")] = where;
                }
            }
        }
    }
    return records;
}

} // namespace

std::vector<FileDiff> DataStore::compareWithSnapshot() const {
    std::vector<FileDiff> diffs;
    for (const std::string& name : dataFiles()) {
        FileDiff diff;
        diff.name = name;
        std::map<std::string, std::string> before;
        std::map<std::string, std::string> now;
        std::error_code ec;
        diff.inSnapshot = fs::exists(snapshotDirectory() / name, ec);
        diff.existsNow = fs::exists(directory_ / name, ec);
        try {
            if (diff.inSnapshot) {
                before = recordMap(name, readJson(snapshotDirectory() / name, name));
            }
            if (diff.existsNow) {
                now = recordMap(name, readJson(directory_ / name, name));
            }
        } catch (const std::exception& ex) {
            diff.changed.push_back(std::string("(could not compare: ") + ex.what() + ")");
        }
        diff.recordsBefore = static_cast<int>(before.size());
        diff.recordsNow = static_cast<int>(now.size());
        for (const auto& entry : now) {
            const auto old = before.find(entry.first);
            if (old == before.end()) {
                diff.added.push_back(entry.first);
            } else if (old->second != entry.second) {
                const bool isTimetable = (name == kTimetable || name == kGroupTimetable);
                diff.changed.push_back(isTimetable ? entry.first + ": " + old->second + " -> " + entry.second
                                                   : entry.first);
            }
        }
        for (const auto& entry : before) {
            if (now.count(entry.first) == 0) {
                diff.removed.push_back(entry.first);
            }
        }
        diffs.push_back(diff);
    }
    return diffs;
}
