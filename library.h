#pragma once

#include <array>
#include <iosfwd>
#include <string>
#include <vector>

using Row = std::array<double, 7>;

struct LookupTable {
    Row inputSlew;
    Row load;
    std::array<Row, 7> values;
};

struct Cell {
    std::string name;
    double capacitance;
    LookupTable delay;
    LookupTable slew;
};

std::vector<Cell> readLibrary(std::istream& input);
void writeTables(std::ostream& out, const std::vector<Cell>& cells, bool delays);
