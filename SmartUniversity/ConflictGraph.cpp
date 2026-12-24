#include "ConflictGraph.h"

#include <algorithm>
#include <stdexcept>

int ConflictGraph::addVertex(const std::string& examId, const std::string& label, int enrollment) {
    const auto existing = indexOf_.find(examId);
    if (existing != indexOf_.end()) {
        return existing->second;
    }
    const int index = vertexCount();
    ids_.push_back(examId);
    labels_.push_back(label);
    enrollment_.push_back(enrollment);
    adjacency_.emplace_back();
    indexOf_.emplace(examId, index);
    return index;
}

std::pair<int, int> ConflictGraph::edgeKey(int u, int v) {
    return u < v ? std::make_pair(u, v) : std::make_pair(v, u);
}

void ConflictGraph::checkVertex(int v) const {
    if (v < 0 || v >= vertexCount()) {
        throw std::out_of_range("vertex index " + std::to_string(v) + " out of range");
    }
}

void ConflictGraph::addConflict(int u, int v, const std::string& studentId) {
    checkVertex(u);
    checkVertex(v);
    if (u == v) {
        return; // an exam never conflicts with itself
    }
    adjacency_[static_cast<std::size_t>(u)].insert(v);
    adjacency_[static_cast<std::size_t>(v)].insert(u);
    std::vector<std::string>& students = shared_[edgeKey(u, v)];
    if (std::find(students.begin(), students.end(), studentId) == students.end()) {
        students.push_back(studentId);
    }
}

void ConflictGraph::noteStudentLoad(const std::string& studentId, int examCount) {
    if (examCount > largestLoad_ || (examCount == largestLoad_ && studentId < busiestStudent_)) {
        largestLoad_ = examCount;
        busiestStudent_ = studentId;
    }
}

int ConflictGraph::indexOf(const std::string& examId) const {
    const auto it = indexOf_.find(examId);
    return it == indexOf_.end() ? -1 : it->second;
}

const std::string& ConflictGraph::examId(int v) const {
    checkVertex(v);
    return ids_[static_cast<std::size_t>(v)];
}

const std::string& ConflictGraph::label(int v) const {
    checkVertex(v);
    return labels_[static_cast<std::size_t>(v)];
}

int ConflictGraph::enrollment(int v) const {
    checkVertex(v);
    return enrollment_[static_cast<std::size_t>(v)];
}

const std::set<int>& ConflictGraph::neighbours(int v) const {
    checkVertex(v);
    return adjacency_[static_cast<std::size_t>(v)];
}

int ConflictGraph::degree(int v) const {
    return static_cast<int>(neighbours(v).size());
}

bool ConflictGraph::adjacent(int u, int v) const {
    checkVertex(u);
    checkVertex(v);
    return adjacency_[static_cast<std::size_t>(u)].count(v) > 0;
}

const std::vector<std::string>& ConflictGraph::sharedStudents(int u, int v) const {
    static const std::vector<std::string> kNone;
    const auto it = shared_.find(edgeKey(u, v));
    return it == shared_.end() ? kNone : it->second;
}

std::vector<std::pair<int, int>> ConflictGraph::edges() const {
    std::vector<std::pair<int, int>> out;
    out.reserve(shared_.size());
    for (const auto& entry : shared_) {
        out.push_back(entry.first);
    }
    return out;
}

int ConflictGraph::maxDegree() const {
    int best = 0;
    for (int v = 0; v < vertexCount(); ++v) {
        best = std::max(best, degree(v));
    }
    return best;
}

double ConflictGraph::density() const {
    const double n = static_cast<double>(vertexCount());
    if (n < 2.0) {
        return 0.0;
    }
    return static_cast<double>(edgeCount()) / (n * (n - 1.0) / 2.0);
}

std::vector<int> ConflictGraph::greedyClique() const {
    // Start from every vertex, keep adding the highest-degree neighbour that is
    // adjacent to everything chosen so far, and remember the largest clique.
    std::vector<int> best;
    for (int start = 0; start < vertexCount(); ++start) {
        std::vector<int> clique{start};
        std::vector<int> candidates(neighbours(start).begin(), neighbours(start).end());
        std::stable_sort(candidates.begin(), candidates.end(),
                         [this](int a, int b) { return degree(a) > degree(b); });
        for (int c : candidates) {
            const bool fits = std::all_of(clique.begin(), clique.end(), [this, c](int m) { return adjacent(c, m); });
            if (fits) {
                clique.push_back(c);
            }
        }
        if (clique.size() > best.size()) {
            best = clique;
        }
    }
    std::sort(best.begin(), best.end());
    return best;
}

int ConflictGraph::lowerBound() const {
    if (vertexCount() == 0) {
        return 0;
    }
    const int cliqueSize = static_cast<int>(greedyClique().size());
    return std::max({1, largestLoad_, cliqueSize});
}

int ConflictGraph::upperBound() const {
    return vertexCount() == 0 ? 0 : maxDegree() + 1;
}
