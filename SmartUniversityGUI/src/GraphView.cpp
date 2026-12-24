// GraphView - the colored conflict graph as an interactive picture.
#include "GraphView.h"

#include "Theme.h"

#include <algorithm>
#include <cmath>
#include <set>

using theme::px;
namespace col = theme::color;

namespace graphview {
namespace {

constexpr float kPi = 3.14159265358979f;

void dashedLine(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 color, float thickness, float dash, float gap) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) {
        return;
    }
    const float ux = dx / len;
    const float uy = dy / len;
    for (float t = 0.0f; t < len; t += dash + gap) {
        const float e = std::min(len, t + dash);
        dl->AddLine(ImVec2(a.x + ux * t, a.y + uy * t), ImVec2(a.x + ux * e, a.y + uy * e), color, thickness);
    }
}

ImU32 fade(ImU32 c, float alpha) { return theme::withAlpha(c, alpha); }

} // namespace

std::string codeOf(const ConflictGraph& graph, int v) {
    const std::string& label = graph.label(v);
    const std::size_t space = label.find(' ');
    return space == std::string::npos ? label : label.substr(0, space);
}

std::string titleOf(const ConflictGraph& graph, int v) {
    const std::string& label = graph.label(v);
    const std::size_t space = label.find(' ');
    return space == std::string::npos ? std::string() : label.substr(space + 1);
}

std::vector<ImVec2> circleLayout(const ConflictGraph& graph, const std::vector<int>& groupBy) {
    const int n = graph.vertexCount();
    std::vector<int> order;
    for (int v = 0; v < n; ++v) {
        order.push_back(v);
    }
    auto key = [&](int v) {
        const int g = v < static_cast<int>(groupBy.size()) ? groupBy[static_cast<std::size_t>(v)] : -1;
        return g < 0 ? 1000 : g;
    };
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        if (key(a) != key(b)) {
            return key(a) < key(b);
        }
        return graph.examId(a) < graph.examId(b);
    });
    std::vector<ImVec2> pos(static_cast<std::size_t>(n), ImVec2(0, 0));
    for (int i = 0; i < n; ++i) {
        const float angle = (-90.0f + 360.0f * static_cast<float>(i) / static_cast<float>(std::max(1, n))) * kPi / 180.0f;
        pos[static_cast<std::size_t>(order[static_cast<std::size_t>(i)])] =
            n == 1 ? ImVec2(0, 0) : ImVec2(std::cos(angle), std::sin(angle));
    }
    return pos;
}

int draw(const char* id, const GraphScene& scene, ImVec2 size) {
    const ConflictGraph* g = scene.graph;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, size);
    if (g == nullptr || g->empty()) {
        return -1;
    }
    const int n = g->vertexCount();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->PushClipRect(origin, ImVec2(origin.x + size.x, origin.y + size.y), true);

    // ---- geometry ----
    const float r = scene.large ? px(36) : std::clamp(std::min(size.x, size.y) * 0.030f, px(12), px(19));
    const float marginX = scene.large ? px(165) : px(54);
    const float marginY = scene.large ? px(92) : px(34);
    const float radius = std::max(px(40), std::min(size.x * 0.5f - marginX, size.y * 0.5f - marginY));
    const ImVec2 center(origin.x + size.x * 0.5f, origin.y + size.y * 0.5f);
    std::vector<ImVec2> p(static_cast<std::size_t>(n));
    for (int v = 0; v < n; ++v) {
        const ImVec2 l = v < static_cast<int>(scene.layout.size()) ? scene.layout[static_cast<std::size_t>(v)] : ImVec2(0, 0);
        p[static_cast<std::size_t>(v)] = ImVec2(center.x + l.x * radius, center.y + l.y * radius);
    }
    auto colorAt = [&](int v) {
        return v < static_cast<int>(scene.colorOf.size()) ? scene.colorOf[static_cast<std::size_t>(v)] : -1;
    };

    // ---- hover ----
    int hovered = -1;
    if (ImGui::IsItemHovered()) {
        const ImVec2 m = ImGui::GetIO().MousePos;
        float best = r * r * 1.3f;
        for (int v = 0; v < n; ++v) {
            const float dx = m.x - p[static_cast<std::size_t>(v)].x;
            const float dy = m.y - p[static_cast<std::size_t>(v)].y;
            if (dx * dx + dy * dy < best) {
                best = dx * dx + dy * dy;
                hovered = v;
            }
        }
    }
    const int focus = hovered >= 0 ? hovered : -1;
    std::set<int> focusNeighbours;
    if (focus >= 0) {
        focusNeighbours = g->neighbours(focus);
    }

    // ---- edges ----
    const std::vector<std::pair<int, int>> edges = g->edges();
    for (std::size_t e = 0; e < edges.size(); ++e) {
        const int u = edges[e].first;
        const int v = edges[e].second;
        const ImVec2 a = p[static_cast<std::size_t>(u)];
        const ImVec2 b = p[static_cast<std::size_t>(v)];
        const int cu = colorAt(u);
        const int cv = colorAt(v);
        const bool clash = cu >= 0 && cu == cv;
        const bool touchesFocus = focus >= 0 && (u == focus || v == focus);
        const bool touchesCurrent = scene.current >= 0 && (u == scene.current || v == scene.current);
        if (clash) {
            dashedLine(dl, a, b, col::danger, px(3.2f), px(9), px(6));
            continue;
        }
        ImU32 c = scene.large ? fade(IM_COL32(71, 85, 105, 255), 0.55f) : fade(IM_COL32(100, 116, 139, 255), 0.22f);
        float t = scene.large ? px(2.4f) : px(1.1f);
        if (focus >= 0) {
            if (touchesFocus) {
                c = col::accent;
                t = scene.large ? px(3.6f) : px(2.2f);
            } else {
                c = fade(c, 0.35f);
            }
        } else if (touchesCurrent) {
            const int other = u == scene.current ? v : u;
            const int oc = colorAt(other);
            c = oc >= 0 ? theme::slotColor(oc) : fade(IM_COL32(100, 116, 139, 255), 0.55f);
            t = scene.large ? px(3.6f) : px(2.4f);
        }
        dl->AddLine(a, b, c, t);
    }

    // ---- edge labels (who causes the conflict) ----
    if (scene.large && !scene.edgeLabels.empty()) {
        ImGui::PushFont(theme::fonts().captionBold);
        for (std::size_t e = 0; e < edges.size() && e < scene.edgeLabels.size(); ++e) {
            const std::string& label = scene.edgeLabels[e];
            if (label.empty()) {
                continue;
            }
            const ImVec2 a = p[static_cast<std::size_t>(edges[e].first)];
            const ImVec2 b = p[static_cast<std::size_t>(edges[e].second)];
            const ImVec2 m((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
            const int cu = colorAt(edges[e].first);
            const bool clash = cu >= 0 && cu == colorAt(edges[e].second);
            const std::string text = clash ? "CLASH: " + label : label;
            const ImVec2 ts = ImGui::CalcTextSize(text.c_str());
            const ImVec2 pad(px(8), px(3));
            const ImVec2 lo(m.x - ts.x * 0.5f - pad.x, m.y - ts.y * 0.5f - pad.y);
            const ImVec2 hi(m.x + ts.x * 0.5f + pad.x, m.y + ts.y * 0.5f + pad.y);
            dl->AddRectFilled(lo, hi, col::surface, (hi.y - lo.y) * 0.5f);
            dl->AddRect(lo, hi, clash ? col::danger : col::borderStrong, (hi.y - lo.y) * 0.5f);
            dl->AddText(ImVec2(lo.x + pad.x, lo.y + pad.y), clash ? col::dangerText : col::text, text.c_str());
        }
        ImGui::PopFont();
    }

    // ---- vertices ----
    for (int v = 0; v < n; ++v) {
        const ImVec2 c = p[static_cast<std::size_t>(v)];
        const int slot = colorAt(v);
        const bool dim = focus >= 0 && v != focus && focusNeighbours.count(v) == 0;
        const float alpha = dim ? 0.30f : 1.0f;
        float rr = r;
        if (v == focus) {
            rr *= 1.10f;
        }
        if (v == scene.current) {
            rr *= 1.0f + 0.12f * std::sin(scene.pulse * kPi);
            const float ringR = rr + px(6) + scene.pulse * px(10);
            dl->AddCircle(c, ringR, fade(col::accent, 1.0f - scene.pulse), 48, px(3));
            dl->AddCircle(c, rr + px(4), col::accent, 48, px(3));
        }
        if (v < static_cast<int>(scene.ring.size()) && scene.ring[static_cast<std::size_t>(v)]) {
            dl->AddCircle(c, rr + px(4.5f), fade(col::text, alpha), 48, px(2.5f));
        }
        // soft shadow, fill, outline
        dl->AddCircleFilled(ImVec2(c.x, c.y + px(2)), rr, fade(IM_COL32(15, 23, 42, 40), alpha), 40);
        if (slot >= 0) {
            dl->AddCircleFilled(c, rr, fade(theme::slotColor(slot), alpha), 40);
            dl->AddCircle(c, rr, fade(IM_COL32_WHITE, alpha), 40, px(2));
        } else {
            dl->AddCircleFilled(c, rr, fade(col::surface, alpha), 40);
            dl->AddCircle(c, rr, fade(col::borderStrong, alpha), 40, px(2));
        }
        const ImU32 inside = slot >= 0 ? fade(theme::slotTextColor(slot), alpha) : fade(col::textMuted, alpha);
        const std::string code = codeOf(*g, v);
        const float cosA = (c.x - center.x) / std::max(1.0f, radius);
        const float sinA = (c.y - center.y) / std::max(1.0f, radius);
        if (scene.large) {
            ImGui::PushFont(theme::fonts().bodyBold);
            const ImVec2 cs = ImGui::CalcTextSize(code.c_str());
            dl->AddText(ImVec2(c.x - cs.x * 0.5f, c.y - cs.y * 0.5f - px(7)), inside, code.c_str());
            ImGui::PopFont();
            ImGui::PushFont(theme::fonts().caption);
            const std::string sl = slot >= 0 ? "S" + std::to_string(slot + 1) : "?";
            const ImVec2 ss = ImGui::CalcTextSize(sl.c_str());
            dl->AddText(ImVec2(c.x - ss.x * 0.5f, c.y + px(5)), inside, sl.c_str());
            // title + caption outside the circle, pushed away from the center
            const std::string title = titleOf(*g, v);
            const float dist = rr + px(14);
            const ImVec2 anchor(c.x + cosA * dist, c.y + sinA * dist);
            const ImVec2 tsz = ImGui::CalcTextSize(title.c_str());
            ImGui::PopFont();
            const std::string caption = v < static_cast<int>(scene.captions.size()) ? scene.captions[static_cast<std::size_t>(v)] : "";
            ImGui::PushFont(theme::fonts().captionBold);
            const ImVec2 csz = ImGui::CalcTextSize(caption.c_str());
            ImGui::PopFont();
            const float blockW = std::max(tsz.x, csz.x);
            const float blockH = tsz.y + (caption.empty() ? 0.0f : csz.y + px(1));
            float x = anchor.x - blockW * 0.5f;
            if (cosA > 0.35f) {
                x = anchor.x;
            } else if (cosA < -0.35f) {
                x = anchor.x - blockW;
            }
            float y = anchor.y - blockH * 0.5f;
            if (sinA < -0.5f) {
                y = anchor.y - blockH;
            } else if (sinA > 0.5f) {
                y = anchor.y;
            }
            auto alignX = [&](float w) {
                if (cosA > 0.35f) {
                    return x;
                }
                if (cosA < -0.35f) {
                    return x + blockW - w;
                }
                return x + (blockW - w) * 0.5f;
            };
            ImGui::PushFont(theme::fonts().caption);
            dl->AddText(ImVec2(alignX(tsz.x), y), fade(col::textMuted, alpha), title.c_str());
            ImGui::PopFont();
            if (!caption.empty()) {
                ImGui::PushFont(theme::fonts().captionBold);
                dl->AddText(ImVec2(alignX(csz.x), y + tsz.y + px(1)), fade(col::text, alpha), caption.c_str());
                ImGui::PopFont();
            }
        } else {
            if (slot >= 0) {
                ImGui::PushFont(theme::fonts().captionBold);
                const std::string sl = std::to_string(slot + 1);
                const ImVec2 ss = ImGui::CalcTextSize(sl.c_str());
                dl->AddText(ImVec2(c.x - ss.x * 0.5f, c.y - ss.y * 0.5f), inside, sl.c_str());
                ImGui::PopFont();
            }
            const bool strong = v == focus || v == scene.current ||
                                (v < static_cast<int>(scene.ring.size()) && scene.ring[static_cast<std::size_t>(v)]);
            ImGui::PushFont(strong ? theme::fonts().captionBold : theme::fonts().caption);
            const ImVec2 ts = ImGui::CalcTextSize(code.c_str());
            const float dist = rr + px(8);
            ImVec2 tp(c.x + cosA * dist, c.y + sinA * dist);
            tp.x += cosA > 0.3f ? 0.0f : (cosA < -0.3f ? -ts.x : -ts.x * 0.5f);
            tp.y += sinA > 0.3f ? 0.0f : (sinA < -0.3f ? -ts.y : -ts.y * 0.5f);
            dl->AddText(tp, fade(strong ? col::text : col::textMuted, alpha), code.c_str());
            ImGui::PopFont();
        }
    }
    dl->PopClipRect();
    if (hovered >= 0) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    return hovered;
}

} // namespace graphview
