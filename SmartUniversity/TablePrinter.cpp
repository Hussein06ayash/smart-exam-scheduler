#include "TablePrinter.h"

#include "TextUtils.h"

#include <algorithm>
#include <sstream>
#include <utility>

TablePrinter::TablePrinter(std::vector<std::string> headers)
    : headers_(std::move(headers)), alignment_(headers_.size(), Align::Left), maxWidth_(headers_.size(), 40) {}

TablePrinter& TablePrinter::align(std::size_t column, Align alignment) {
    if (column < alignment_.size()) {
        alignment_[column] = alignment;
    }
    return *this;
}

TablePrinter& TablePrinter::maxWidth(std::size_t column, std::size_t width) {
    if (column < maxWidth_.size() && width >= 3) {
        maxWidth_[column] = width;
    }
    return *this;
}

void TablePrinter::addRow(std::vector<std::string> cells) {
    cells.resize(headers_.size());
    rows_.push_back({std::move(cells), false});
}

void TablePrinter::addSeparator() {
    rows_.push_back({{}, true});
}

std::size_t TablePrinter::rowCount() const noexcept {
    return static_cast<std::size_t>(std::count_if(rows_.begin(), rows_.end(), [](const Row& r) { return !r.separator; }));
}

std::vector<std::string> TablePrinter::wrapCell(const std::string& cell, std::size_t column) const {
    std::vector<std::string> lines = text::split(cell, '\n');
    if (lines.empty()) {
        lines.emplace_back();
    }
    for (std::string& line : lines) {
        line = text::fit(line, maxWidth_[column]);
    }
    return lines;
}

std::string TablePrinter::border(const std::vector<std::size_t>& widths) const {
    std::string line = "+";
    for (std::size_t w : widths) {
        line += text::repeat('-', w + 2) + "+";
    }
    return line;
}

std::string TablePrinter::render(const std::string& indent) const {
    const std::size_t columns = headers_.size();
    std::vector<std::size_t> widths(columns, 0);
    for (std::size_t c = 0; c < columns; ++c) {
        widths[c] = std::min(headers_[c].size(), maxWidth_[c]);
    }
    for (const Row& row : rows_) {
        if (row.separator) {
            continue;
        }
        for (std::size_t c = 0; c < columns; ++c) {
            for (const std::string& line : wrapCell(row.cells[c], c)) {
                widths[c] = std::max(widths[c], line.size());
            }
        }
    }

    auto renderLines = [&](const std::vector<std::string>& cells, bool isHeader) {
        std::vector<std::vector<std::string>> wrapped(columns);
        std::size_t height = 1;
        for (std::size_t c = 0; c < columns; ++c) {
            wrapped[c] = wrapCell(cells[c], c);
            height = std::max(height, wrapped[c].size());
        }
        std::string out;
        for (std::size_t h = 0; h < height; ++h) {
            out += indent + "|";
            for (std::size_t c = 0; c < columns; ++c) {
                const std::string piece = h < wrapped[c].size() ? wrapped[c][h] : "";
                const bool right = !isHeader && alignment_[c] == Align::Right;
                out += " " + (right ? text::padLeft(piece, widths[c]) : text::padRight(piece, widths[c])) + " |";
            }
            out += "\n";
        }
        return out;
    };

    const std::string rule = indent + border(widths) + "\n";
    std::string out = rule + renderLines(headers_, true) + rule;
    for (const Row& row : rows_) {
        out += row.separator ? rule : renderLines(row.cells, false);
    }
    out += rule;
    return out;
}
