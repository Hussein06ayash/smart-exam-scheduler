#pragma once
// ---------------------------------------------------------------------------
// TablePrinter - renders ASCII tables for the console (and for the exported
// text reports). Cells may contain '\n' to stack several lines, which is how
// the timetable grid shows more than one exam per period.
// ---------------------------------------------------------------------------
#include <cstddef>
#include <string>
#include <vector>

class TablePrinter {
public:
    enum class Align { Left, Right };

    explicit TablePrinter(std::vector<std::string> headers);

    TablePrinter& align(std::size_t column, Align alignment);
    TablePrinter& maxWidth(std::size_t column, std::size_t width);

    void addRow(std::vector<std::string> cells);
    void addSeparator();
    std::size_t rowCount() const noexcept;

    std::string render(const std::string& indent = "  ") const;

private:
    struct Row {
        std::vector<std::string> cells;
        bool separator = false;
    };

    std::vector<std::string> wrapCell(const std::string& cell, std::size_t column) const;
    std::string border(const std::vector<std::size_t>& widths) const;

    std::vector<std::string> headers_;
    std::vector<Align> alignment_;
    std::vector<std::size_t> maxWidth_;
    std::vector<Row> rows_;
};
