#include "GroupPlanner.h"

#include "DateTime.h"
#include "University.h"

#include <algorithm>
#include <map>
#include <set>

GroupPlanner::GroupPlanner(const University& university) : university_(university) {}

bool GroupPlanner::hasMembers() const {
    return !university_.groupMembers().empty();
}

std::vector<const Student*> GroupPlanner::members() const {
    return university_.groupMembers();
}

std::vector<GroupExam> GroupPlanner::groupExams() const {
    const std::set<std::string> memberIds = university_.groupMemberIds();
    std::vector<GroupExam> out;
    for (const auto& entry : university_.exams()) {
        const Exam& exam = entry.second;
        GroupExam ge;
        for (const std::string& sid : university_.registrations().studentsIn(exam.courseCode())) {
            if (memberIds.count(sid) > 0) {
                ge.memberIds.push_back(sid);
            }
        }
        if (ge.memberIds.empty()) {
            continue;
        }
        ge.examId = exam.id();
        ge.label = university_.examLabel(exam.id());
        ge.hasOfficial = exam.hasOfficialSlot();
        ge.official = exam.officialSlot();
        out.push_back(ge);
    }
    return out;
}

std::vector<GroupExam> GroupPlanner::sharedExams() const {
    std::vector<GroupExam> all = groupExams();
    all.erase(std::remove_if(all.begin(), all.end(), [](const GroupExam& g) { return g.memberIds.size() < 2; }),
              all.end());
    return all;
}

std::vector<OfficialClash> GroupPlanner::officialClashes() const {
    std::vector<OfficialClash> clashes;
    const std::vector<GroupExam> exams = groupExams();
    for (const Student* member : members()) {
        std::vector<const GroupExam*> mine;
        for (const GroupExam& ge : exams) {
            if (ge.hasOfficial && std::find(ge.memberIds.begin(), ge.memberIds.end(), member->id()) != ge.memberIds.end()) {
                mine.push_back(&ge);
            }
        }
        for (std::size_t i = 0; i < mine.size(); ++i) {
            for (std::size_t j = i + 1; j < mine.size(); ++j) {
                if (mine[i]->official.overlaps(mine[j]->official)) {
                    clashes.push_back({member->id(), mine[i]->examId, mine[j]->examId});
                }
            }
        }
    }
    return clashes;
}

ConflictGraph GroupPlanner::graph() const {
    return university_.buildConflictGraphFor(university_.groupMemberIds());
}

TimetableConfig GroupPlanner::suggestedConfig() const {
    TimetableConfig config = university_.timetable().config();
    bool found = false;
    Date earliest;
    for (const GroupExam& ge : groupExams()) {
        if (ge.hasOfficial && (!found || ge.official.date < earliest)) {
            earliest = ge.official.date;
            found = true;
        }
    }
    if (found) {
        config.setStartDate(earliest); // start on the same day the university starts
    }
    return config;
}

void GroupPlanner::buildPlan(Timetable& target, const ConflictGraph& graph, const ColoringResult& result,
                             const TimetableConfig& config) const {
    target = Timetable();
    target.config() = config;
    for (int v = 0; v < graph.vertexCount(); ++v) {
        target.assign(graph.examId(v), result.colorOf[static_cast<std::size_t>(v)]);
    }
    target.setGeneratedBy(result.strategyName, timeutil::utcTimestampNow());
}

namespace {

// Same-day load per member: sameDayPairs += k*(k-1)/2 for k exams on one day.
void addDayLoad(ScheduleShape& shape, const std::map<std::string, std::map<long long, int>>& perMemberPerDay) {
    for (const auto& member : perMemberPerDay) {
        for (const auto& day : member.second) {
            shape.maxPerDay = std::max(shape.maxPerDay, day.second);
            shape.sameDayPairs += day.second * (day.second - 1) / 2;
        }
    }
}

} // namespace

PlanComparison GroupPlanner::compare(const Timetable& plan) const {
    PlanComparison cmp;
    std::set<std::pair<long long, int>> officialSittings;
    std::set<long long> officialDays;
    std::map<std::string, std::map<long long, int>> officialLoad;
    std::set<int> ourSlots;
    std::set<long long> ourDays;
    std::map<std::string, std::map<long long, int>> ourLoad;
    bool haveOfficialRange = false;
    bool haveOurRange = false;

    for (const GroupExam& ge : groupExams()) {
        PlanRow row;
        row.exam = ge;
        row.ourSlot = plan.slotOf(ge.examId);
        if (ge.hasOfficial) {
            const long long day = ge.official.date.dayNumber();
            officialSittings.insert({day, ge.official.startMinutes});
            officialDays.insert(day);
            for (const std::string& m : ge.memberIds) {
                ++officialLoad[m][day];
            }
            if (!haveOfficialRange || ge.official.date < cmp.official.first) {
                cmp.official.first = ge.official.date;
            }
            if (!haveOfficialRange || cmp.official.last < ge.official.date) {
                cmp.official.last = ge.official.date;
            }
            haveOfficialRange = true;
            ++cmp.official.exams;
        } else {
            ++cmp.missingOfficial;
        }
        if (row.ourSlot >= 0) {
            row.ourInfo = plan.config().slotInfo(row.ourSlot);
            const long long day = row.ourInfo.date.dayNumber();
            ourSlots.insert(row.ourSlot);
            ourDays.insert(day);
            for (const std::string& m : ge.memberIds) {
                ++ourLoad[m][day];
            }
            if (!haveOurRange || row.ourInfo.date < cmp.ours.first) {
                cmp.ours.first = row.ourInfo.date;
            }
            if (!haveOurRange || cmp.ours.last < row.ourInfo.date) {
                cmp.ours.last = row.ourInfo.date;
            }
            haveOurRange = true;
            ++cmp.ours.exams;
        }
        cmp.rows.push_back(row);
    }

    cmp.official.slots = static_cast<int>(officialSittings.size());
    cmp.official.days = static_cast<int>(officialDays.size());
    cmp.official.spanDays =
        haveOfficialRange ? static_cast<int>(cmp.official.last.dayNumber() - cmp.official.first.dayNumber() + 1) : 0;
    cmp.official.clashes = static_cast<int>(officialClashes().size());
    addDayLoad(cmp.official, officialLoad);

    cmp.ours.slots = static_cast<int>(ourSlots.size());
    cmp.ours.days = static_cast<int>(ourDays.size());
    cmp.ours.spanDays = haveOurRange ? static_cast<int>(cmp.ours.last.dayNumber() - cmp.ours.first.dayNumber() + 1) : 0;
    addDayLoad(cmp.ours, ourLoad);

    // Our clashes: two of a member's exams in the same slot (should always be 0).
    const ConflictGraph g = graph();
    for (const auto& edge : g.edges()) {
        const int a = plan.slotOf(g.examId(edge.first));
        const int b = plan.slotOf(g.examId(edge.second));
        if (a >= 0 && a == b) {
            ++cmp.ours.clashes;
        }
    }
    return cmp;
}
