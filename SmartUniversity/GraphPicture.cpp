// GraphPicture - the colored conflict graph as a console table and as a picture (HTML + SVG).
#include "GraphPicture.h"

#include "TablePrinter.h"
#include "TextUtils.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>

namespace {

constexpr double kPi = 3.14159265358979323846;

// One fill color per time slot. Slot 3 (amber) is light, so its text is dark.
const char* const kFill[] = {"#e4572e", "#2f7fd8", "#f2b134", "#1f9e89", "#8a5cd0", "#e0558f",
                             "#5c6b7a", "#8c6d1f", "#00838f", "#c0392b", "#3949ab", "#558b2f"};
constexpr int kFillCount = static_cast<int>(sizeof(kFill) / sizeof(kFill[0]));

std::string fillOf(int slot) {
    return slot < 0 ? "#e6e8eb" : kFill[slot % kFillCount];
}

std::string textOn(int slot) {
    if (slot < 0) {
        return "#5d636b";
    }
    return slot % kFillCount == 2 ? "#1b1b1b" : "#ffffff";
}

std::string slotName(int slot) {
    return slot < 0 ? "-" : "S" + std::to_string(slot + 1);
}

std::string esc(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&#39;"; break;
        default: out += c; break;
        }
    }
    return out;
}

std::string num(double v) {
    std::ostringstream o;
    o << std::fixed << std::setprecision(1) << v;
    return o.str();
}

// Vertex labels look like "COE418 Database Systems".
std::string codeOf(const std::string& label) {
    return label.substr(0, label.find(' '));
}

std::string titleOf(const std::string& label) {
    const std::size_t space = label.find(' ');
    return space == std::string::npos ? std::string() : label.substr(space + 1);
}

int slotAt(const std::vector<int>& slotOf, int v) {
    return v >= 0 && v < static_cast<int>(slotOf.size()) ? slotOf[static_cast<std::size_t>(v)] : -1;
}

// Vertices around the circle, grouped by color so each color sits together.
std::vector<int> circleOrder(const ConflictGraph& graph, const std::vector<int>& slotOf) {
    std::vector<int> order;
    for (int v = 0; v < graph.vertexCount(); ++v) {
        order.push_back(v);
    }
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const int sa = slotAt(slotOf, a) < 0 ? 1000 : slotAt(slotOf, a);
        const int sb = slotAt(slotOf, b) < 0 ? 1000 : slotAt(slotOf, b);
        if (sa != sb) {
            return sa < sb;
        }
        return graph.examId(a) < graph.examId(b);
    });
    return order;
}

} // namespace

int GraphPicture::colorsUsed(const std::vector<int>& slotOf) {
    std::set<int> used;
    for (int s : slotOf) {
        if (s >= 0) {
            used.insert(s);
        }
    }
    return static_cast<int>(used.size());
}

int GraphPicture::clashCount(const ConflictGraph& graph, const std::vector<int>& slotOf) {
    int clashes = 0;
    for (const auto& e : graph.edges()) {
        const int su = slotAt(slotOf, e.first);
        if (su >= 0 && su == slotAt(slotOf, e.second)) {
            ++clashes;
        }
    }
    return clashes;
}

std::string GraphPicture::consoleTable(const ConflictGraph& graph, const TimetableConfig& config,
                                       const std::vector<int>& slotOf) {
    constexpr std::size_t kLinkWidth = 52;
    TablePrinter t({"Exam", "Color", "When", "Lines to (their color)"});
    t.maxWidth(3, kLinkWidth);
    for (int v : circleOrder(graph, slotOf)) {
        const int slot = slotAt(slotOf, v);
        std::vector<std::string> links;
        for (int n : graph.neighbours(v)) {
            const int ns = slotAt(slotOf, n);
            links.push_back(codeOf(graph.label(n)) + " " + slotName(ns) + (ns >= 0 && ns == slot ? " <-- SAME COLOR!" : ""));
        }
        // The table only breaks cells at '\n', so wrap the list by hand.
        std::string cell;
        std::size_t lineLength = 0;
        for (std::size_t k = 0; k < links.size(); ++k) {
            const std::string piece = links[k] + (k + 1 < links.size() ? "," : "");
            if (lineLength > 0 && lineLength + 1 + piece.size() > kLinkWidth) {
                cell += "\n";
                lineLength = 0;
            } else if (lineLength > 0) {
                cell += " ";
                ++lineLength;
            }
            cell += piece;
            lineLength += piece.size();
        }
        t.addRow({graph.examId(v), slotName(slot), slot < 0 ? "not scheduled" : config.slotInfo(slot).label(),
                  links.empty() ? "(no lines)" : cell});
    }
    std::ostringstream out;
    out << t.render();
    const int clashes = clashCount(graph, slotOf);
    out << "  " << graph.vertexCount() << " exams (circles), " << graph.edgeCount() << " conflicts (lines), "
        << colorsUsed(slotOf) << " colors (time slots).\n";
    if (clashes == 0) {
        out << "  Check: every line joins two DIFFERENT colors -> the coloring is valid.\n";
    } else {
        out << "  Check: " << clashes << " line(s) join two exams with the SAME color -> regenerate the timetable.\n";
    }
    return out.str();
}

std::string GraphPicture::html(const ConflictGraph& graph, const TimetableConfig& config, const GraphPictureSpec& spec) {
    const int n = graph.vertexCount();
    const bool big = n <= 8; // our group: large circles with names; whole university: small circles
    const double width = big ? 820.0 : 780.0;
    const double height = big ? 540.0 : 670.0;
    const double cx = width / 2.0;
    const double cy = big ? 270.0 : 335.0;
    const double ring = big ? 170.0 : 245.0;
    const double r = big ? 46.0 : 18.0;

    const std::vector<int> order = circleOrder(graph, spec.slotOf);
    std::vector<double> px(static_cast<std::size_t>(n)), py(static_cast<std::size_t>(n)), angle(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        const auto v = static_cast<std::size_t>(order[static_cast<std::size_t>(i)]);
        angle[v] = (-90.0 + 360.0 * i / std::max(1, n)) * kPi / 180.0;
        px[v] = cx + ring * std::cos(angle[v]);
        py[v] = cy + ring * std::sin(angle[v]);
    }
    const auto highlighted = [&](int v) {
        return v < static_cast<int>(spec.highlight.size()) && spec.highlight[static_cast<std::size_t>(v)];
    };

    std::ostringstream svg;
    svg << "<svg viewBox=\"0 0 " << num(width) << " " << num(height)
        << "\" xmlns=\"http://www.w3.org/2000/svg\" role=\"img\" aria-label=\"Colored conflict graph\""
           " font-family=\"Segoe UI, system-ui, sans-serif\">\n";

    // Lines (conflicts)
    const std::vector<std::pair<int, int>> edges = graph.edges();
    for (std::size_t e = 0; e < edges.size(); ++e) {
        const auto a = static_cast<std::size_t>(edges[e].first);
        const auto b = static_cast<std::size_t>(edges[e].second);
        const int sa = slotAt(spec.slotOf, edges[e].first);
        const bool clash = sa >= 0 && sa == slotAt(spec.slotOf, edges[e].second);
        svg << "<line x1=\"" << num(px[a]) << "\" y1=\"" << num(py[a]) << "\" x2=\"" << num(px[b]) << "\" y2=\""
            << num(py[b]) << "\" ";
        if (clash) {
            svg << "stroke=\"#d62828\" stroke-width=\"4\" stroke-dasharray=\"10 6\"/>\n";
        } else if (big) {
            svg << "stroke=\"#3b3f45\" stroke-opacity=\"0.6\" stroke-width=\"2.5\"/>\n";
        } else {
            svg << "stroke=\"#3b3f45\" stroke-opacity=\"0.22\" stroke-width=\"1\"/>\n";
        }
    }
    // Labels on the lines (who causes the conflict)
    if (big) {
        for (std::size_t e = 0; e < edges.size(); ++e) {
            const auto a = static_cast<std::size_t>(edges[e].first);
            const auto b = static_cast<std::size_t>(edges[e].second);
            const int sa = slotAt(spec.slotOf, edges[e].first);
            const bool clash = sa >= 0 && sa == slotAt(spec.slotOf, edges[e].second);
            std::string label = e < spec.edgeLabels.size() ? spec.edgeLabels[e] : "";
            if (clash) {
                label = label.empty() ? "CLASH" : "CLASH: " + label;
            }
            if (label.empty()) {
                continue;
            }
            const double mx = (px[a] + px[b]) / 2.0;
            const double my = (py[a] + py[b]) / 2.0;
            const double w = 8.0 * static_cast<double>(label.size()) + 16.0;
            svg << "<rect x=\"" << num(mx - w / 2) << "\" y=\"" << num(my - 12) << "\" width=\"" << num(w)
                << "\" height=\"24\" rx=\"12\" fill=\"#ffffff\" stroke=\"" << (clash ? "#d62828" : "#c9cdd2") << "\"/>"
                << "<text x=\"" << num(mx) << "\" y=\"" << num(my + 5) << "\" text-anchor=\"middle\" font-size=\"13\""
                << " font-weight=\"700\" fill=\"" << (clash ? "#d62828" : "#141517") << "\">" << esc(label)
                << "</text>\n";
        }
    }
    // Circles (exams), filled with the color of their time slot
    for (int v = 0; v < n; ++v) {
        const auto i = static_cast<std::size_t>(v);
        const int slot = slotAt(spec.slotOf, v);
        const std::string code = codeOf(graph.label(v));
        if (highlighted(v)) {
            svg << "<circle cx=\"" << num(px[i]) << "\" cy=\"" << num(py[i]) << "\" r=\"" << num(r + 5)
                << "\" fill=\"none\" stroke=\"#141517\" stroke-width=\"3\"/>\n";
        }
        svg << "<circle cx=\"" << num(px[i]) << "\" cy=\"" << num(py[i]) << "\" r=\"" << num(r) << "\" fill=\""
            << fillOf(slot) << "\"" << (slot < 0 ? " stroke=\"#8a9099\" stroke-dasharray=\"4 4\"" : "") << "/>\n";
        const double c = std::cos(angle[i]);
        const std::string anchor = c > 0.3 ? "start" : (c < -0.3 ? "end" : "middle");
        if (big) {
            svg << "<text x=\"" << num(px[i]) << "\" y=\"" << num(py[i] - 2) << "\" text-anchor=\"middle\" font-size=\"16\""
                << " font-weight=\"700\" fill=\"" << textOn(slot) << "\">" << esc(code) << "</text>\n"
                << "<text x=\"" << num(px[i]) << "\" y=\"" << num(py[i] + 17) << "\" text-anchor=\"middle\" font-size=\"13\""
                << " fill=\"" << textOn(slot) << "\">" << (slot < 0 ? "not scheduled" : slotName(slot)) << "</text>\n";
            const double lx = px[i] + 70.0 * c;
            const double ly = py[i] + 70.0 * std::sin(angle[i]) + 4.0;
            svg << "<text x=\"" << num(lx) << "\" y=\"" << num(ly) << "\" text-anchor=\"" << anchor
                << "\" font-size=\"14\" fill=\"#5d636b\">" << esc(titleOf(graph.label(v))) << "</text>\n";
            if (i < spec.nodeNotes.size() && !spec.nodeNotes[i].empty()) {
                svg << "<text x=\"" << num(lx) << "\" y=\"" << num(ly + 18) << "\" text-anchor=\"" << anchor
                    << "\" font-size=\"13\" font-weight=\"700\" fill=\"#141517\">" << esc(spec.nodeNotes[i]) << "</text>\n";
            }
        } else {
            svg << "<text x=\"" << num(px[i]) << "\" y=\"" << num(py[i] + 4) << "\" text-anchor=\"middle\" font-size=\"11\""
                << " font-weight=\"700\" fill=\"" << textOn(slot) << "\">" << (slot < 0 ? "" : slotName(slot)) << "</text>\n";
            const double lx = px[i] + (r + 12.0) * c;
            const double ly = py[i] + (r + 12.0) * std::sin(angle[i]) + 4.0;
            svg << "<text x=\"" << num(lx) << "\" y=\"" << num(ly) << "\" text-anchor=\"" << anchor << "\" font-size=\"12\""
                << " font-weight=\"" << (highlighted(v) ? 700 : 400) << "\" fill=\"#141517\">" << esc(code) << "</text>\n";
        }
    }
    svg << "</svg>\n";

    // Legend: one row per color
    std::map<int, std::vector<std::string>> bySlot;
    for (int v : order) {
        bySlot[slotAt(spec.slotOf, v)].push_back(codeOf(graph.label(v)));
    }
    std::ostringstream legend;
    for (const auto& entry : bySlot) {
        const int slot = entry.first;
        legend << "<tr><td><span class=\"sw\" style=\"background:" << fillOf(slot) << "\"></span>"
               << (slot < 0 ? "not scheduled" : slotName(slot)) << "</td><td>"
               << (slot < 0 ? "-" : esc(config.slotInfo(slot).label())) << "</td><td>" << esc(text::join(entry.second, ", "))
               << "</td></tr>\n";
    }

    const int clashes = clashCount(graph, spec.slotOf);
    const int colors = colorsUsed(spec.slotOf);
    std::ostringstream page;
    page << "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
         << "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n<title>" << esc(spec.title)
         << "</title>\n<style>\n"
         << "body{margin:0;background:#f4f5f6;color:#141517;font:16px/1.5 'Segoe UI',system-ui,sans-serif}\n"
         << ".wrap{max-width:1100px;margin:0 auto;padding:28px 20px}\n"
         << "h1{font-size:34px;line-height:1.1;margin:0 0 6px}p{margin:0 0 10px;color:#5d636b}\n"
         << ".facts{display:flex;flex-wrap:wrap;gap:8px 28px;margin:14px 0}.facts div{color:#5d636b;font-size:14px}\n"
         << ".facts b{display:block;font-size:30px;color:#141517}\n"
         << ".card{background:#fff;border:1px solid #d9dce0;border-radius:14px;padding:12px;margin-top:14px}\n"
         << "svg{width:100%;height:auto;display:block}\n"
         << ".ok{color:#1f7a4d;font-weight:600}.bad{color:#d62828;font-weight:600}\n"
         << "table{border-collapse:collapse;width:100%;font-size:15px}td,th{text-align:left;padding:6px 8px;"
            "border-bottom:1px solid #e3e5e8}th{color:#5d636b;font-weight:600}td:first-child{white-space:nowrap}\n"
         << ".sw{display:inline-block;width:14px;height:14px;border-radius:4px;margin-right:8px;vertical-align:-2px}\n"
         << "</style>\n</head>\n<body>\n<div class=\"wrap\">\n"
         << "<h1>" << esc(spec.title) << "</h1>\n<p>" << esc(spec.subtitle) << "</p>\n"
         << "<p>Each circle is an exam. A line joins two exams that share at least one student, so they cannot be at"
            " the same time. Each color is one time slot.</p>\n"
         << "<div class=\"facts\"><div><b>" << n << "</b>exams</div><div><b>" << graph.edgeCount()
         << "</b>conflicts (lines)</div><div><b>" << colors << "</b>colors (time slots)</div><div><b>"
         << graph.lowerBound() << "</b>lower bound</div></div>\n";
    if (clashes == 0) {
        page << "<p class=\"ok\">Valid coloring: every line joins two different colors.";
        if (colors == graph.lowerBound()) {
            page << " The number of colors equals the lower bound, so it is the minimum possible.";
        }
        page << "</p>\n";
    } else {
        page << "<p class=\"bad\">" << clashes << " line(s) join two exams with the same color (red, dashed)."
             << " The timetable is out of date: generate it again.</p>\n";
    }
    page << "<div class=\"card\">\n" << svg.str() << "</div>\n"
         << "<div class=\"card\"><table><tr><th>Color</th><th>When</th><th>Exams</th></tr>\n" << legend.str()
         << "</table></div>\n"
         << "<p style=\"margin-top:14px;font-size:14px\">Drawn by the Smart University Exam Scheduler from the saved"
            " timetable (greedy graph coloring).</p>\n</div>\n</body>\n</html>\n";
    return page.str();
}

bool GraphPicture::save(const std::filesystem::path& file, const std::string& content, std::string& error) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!out) {
        error = "cannot open " + file.string() + " for writing";
        return false;
    }
    out << content;
    out.close();
    if (!out) {
        error = "writing " + file.string() + " failed";
        return false;
    }
    return true;
}

void GraphPicture::openInBrowser(const std::filesystem::path& file) {
#ifdef _WIN32
    const std::string command = "start \"\" \"" + file.string() + "\"";
    const int status = std::system(command.c_str());
    static_cast<void>(status);
#else
    static_cast<void>(file);
#endif
}
