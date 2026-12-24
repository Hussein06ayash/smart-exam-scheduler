#pragma once
// ---------------------------------------------------------------------------
// ConflictGraph - the graph that the coloring algorithm works on.
//
//   vertex  = one exam
//   edge    = the two exams share at least one student
//   weight  = how many students they share (kept with the student IDs, so a
//             conflict report can say exactly WHO causes each conflict)
//
// Adjacency is a vector of std::set<int>: O(log d) edge checks, ordered
// neighbours (deterministic output) and no duplicate edges.
//
// Useful facts we use for bounds:
//   * every student's exams form a clique, so  colors >= max exams per student
//   * greedy coloring never needs more than  max degree + 1  colors
// ---------------------------------------------------------------------------
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class ConflictGraph {
public:
    int addVertex(const std::string& examId, const std::string& label, int enrollment);
    void addConflict(int u, int v, const std::string& studentId);
    void noteStudentLoad(const std::string& studentId, int examCount);

    int vertexCount() const noexcept { return static_cast<int>(ids_.size()); }
    int edgeCount() const noexcept { return static_cast<int>(shared_.size()); }
    bool empty() const noexcept { return ids_.empty(); }

    int indexOf(const std::string& examId) const; // -1 if absent
    const std::string& examId(int v) const;
    const std::string& label(int v) const;
    int enrollment(int v) const;
    const std::set<int>& neighbours(int v) const;
    int degree(int v) const;
    bool adjacent(int u, int v) const;
    const std::vector<std::string>& sharedStudents(int u, int v) const; // empty if not adjacent

    std::vector<std::pair<int, int>> edges() const; // u < v, sorted
    int maxDegree() const;
    double density() const;

    // Bounds on the number of colors (time slots)
    int largestStudentLoad() const noexcept { return largestLoad_; }
    const std::string& busiestStudent() const noexcept { return busiestStudent_; }
    std::vector<int> greedyClique() const; // a large clique found heuristically
    int lowerBound() const;                // max(student load, clique size)
    int upperBound() const;                // max degree + 1

private:
    void checkVertex(int v) const;
    static std::pair<int, int> edgeKey(int u, int v);

    std::vector<std::string> ids_;
    std::vector<std::string> labels_;
    std::vector<int> enrollment_;
    std::vector<std::set<int>> adjacency_;
    std::unordered_map<std::string, int> indexOf_;
    std::map<std::pair<int, int>, std::vector<std::string>> shared_;
    int largestLoad_ = 0;
    std::string busiestStudent_;
};
