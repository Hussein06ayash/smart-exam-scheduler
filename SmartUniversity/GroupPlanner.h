#pragma once
// ---------------------------------------------------------------------------
// GroupPlanner - logic for the PERSONAL COMPONENT (our 3-person group).
//
// It reuses the exact same ConflictGraph + Scheduler as the university
// timetable, but builds the graph only from the group members' registrations:
// an edge means "one of US has both of these exams". It can then:
//   * list each member's exams and the exams we share
//   * check the university's official schedule for clashes among us
//   * build a personalized timetable for the three of us
//   * compare that timetable with the official one (slots, days, same-day load)
// ---------------------------------------------------------------------------
#include "ColoringStrategies.h"
#include "ConflictGraph.h"
#include "Exam.h"
#include "Timetable.h"

#include <string>
#include <vector>

class University;
class Student;

struct GroupExam {
    std::string examId;
    std::string label;
    std::vector<std::string> memberIds;
    bool hasOfficial = false;
    OfficialSlot official;
};

struct OfficialClash {
    std::string memberId;
    std::string examA;
    std::string examB;
};

struct ScheduleShape {
    int exams = 0;
    int slots = 0;        // distinct sittings (date + start time / our slot)
    int days = 0;         // distinct exam days
    int spanDays = 0;     // calendar days from first to last exam, inclusive
    int sameDayPairs = 0; // a member sitting two exams on the same day
    int maxPerDay = 0;    // most exams one member has on one day
    int clashes = 0;      // a member with two exams at the same time
    Date first;
    Date last;
};

struct PlanRow {
    GroupExam exam;
    int ourSlot = -1;
    SlotInfo ourInfo;
};

struct PlanComparison {
    std::vector<PlanRow> rows;
    ScheduleShape official;
    ScheduleShape ours;
    int missingOfficial = 0;
};

class GroupPlanner {
public:
    explicit GroupPlanner(const University& university);

    bool hasMembers() const;
    std::vector<const Student*> members() const;
    std::vector<GroupExam> groupExams() const;   // every exam at least one member takes
    std::vector<GroupExam> sharedExams() const;  // exams two or more members take
    std::vector<OfficialClash> officialClashes() const;
    ConflictGraph graph() const;

    TimetableConfig suggestedConfig() const;     // main settings, starting on the first official exam day
    void buildPlan(Timetable& target, const ConflictGraph& graph, const ColoringResult& result,
                   const TimetableConfig& config) const;
    PlanComparison compare(const Timetable& plan) const;

private:
    const University& university_;
};
