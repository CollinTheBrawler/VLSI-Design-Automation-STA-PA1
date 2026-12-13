#include "library.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
// Tokenize the assignment's Liberty subset. Quoted rows stay together.
class Tokens {
    std::istream& in;
public:
    explicit Tokens(std::istream& input) : in(input) {}

    std::string next() {
        while (in >> std::ws && in.peek() != EOF) {
            char ch = in.get();
            if (ch == '\\') continue;  // continued values list
            if (ch == '/' && in.peek() == '/') {
                std::string rest;
                std::getline(in, rest);
                continue;
            }
            if (ch == '/' && in.peek() == '*') {
                in.get();
                while (in.get(ch)) {
                    if (ch == '*' && in.peek() == '/') break;
                }
                if (!in) throw std::runtime_error("unterminated comment");
                in.get();
                continue;
            }
            std::string word(1, ch);
            if (ch == '"') {
                while (in.get(ch)) {
                    word += ch;
                    if (ch == '"') return word;
                }
                throw std::runtime_error("unterminated string");
            }
            auto part = [](int c) {
                return std::isalnum(c) || c == '_' || c == '.' || c == '-' || c == '+';
            };
            if (part(static_cast<unsigned char>(ch)))
                while (part(in.peek())) word += in.get();
            return word;
        }
        if (in.bad()) throw std::runtime_error("error reading library");
        return {};
    }

    void expect(const std::string& expected) {
        auto token = next();
        if (token != expected)
            throw std::runtime_error("expected '" + expected + "', got '" + token + "'");
    }

    std::string beginGroup() {
        expect("(");
        auto name = next();
        expect(")");
        expect("{");
        return name;
    }
};

Row readRow(Tokens& tokens, bool axis) {
    auto quoted = tokens.next();
    if (quoted.empty() || quoted.front() != '"')
        throw std::runtime_error("expected a quoted row");
    std::istringstream numbers(quoted.substr(1, quoted.size() - 2));
    Row row;
    for (size_t i = 0; i < row.size(); ++i) {
        if (i && (numbers >> std::ws).get() != ',')
            throw std::runtime_error("expected seven comma-separated values");
        if (!(numbers >> row[i]) || !std::isfinite(row[i]))
            throw std::runtime_error("invalid table value");
        if (axis && i && row[i] <= row[i - 1])
            throw std::runtime_error("table indices must increase");
    }
    if (!(numbers >> std::ws).eof()) throw std::runtime_error("extra data in row");
    return row;
}

LookupTable readTable(Tokens& tokens) {
    tokens.beginGroup();
    LookupTable table;
    std::set<std::string> seen;
    for (auto key = tokens.next(); key != "}"; key = tokens.next()) {
        if (!seen.insert(key).second) throw std::runtime_error("duplicate " + key);
        tokens.expect("(");
        if (key == "index_1") table.inputSlew = readRow(tokens, true);
        else if (key == "index_2") table.load = readRow(tokens, true);
        else if (key == "values") {
            for (size_t i = 0; i < table.values.size(); ++i) {
                if (i) tokens.expect(",");
                table.values[i] = readRow(tokens, false);
            }
        } else throw std::runtime_error("unexpected table attribute " + key);
        tokens.expect(")");
        tokens.expect(";");
    }
    if (seen.size() != 3) throw std::runtime_error("incomplete timing table");
    return table;
}

Cell readCell(Tokens& tokens) {
    Cell cell;
    cell.name = tokens.beginGroup();
    std::set<std::string> seen;
    for (auto key = tokens.next(); key != "}"; key = tokens.next()) {
        if (!seen.insert(key).second) throw std::runtime_error("duplicate " + key);
        if (key == "capacitance") {
            tokens.expect(":");
            std::istringstream value(tokens.next());
            if (!(value >> cell.capacitance) || !value.eof() ||
                !std::isfinite(cell.capacitance) || cell.capacitance < 0)
                throw std::runtime_error("invalid capacitance for " + cell.name);
            tokens.expect(";");
        } else if (key == "cell_delay") cell.delay = readTable(tokens);
        else if (key == "output_slew") cell.slew = readTable(tokens);
        else throw std::runtime_error("unexpected attribute in cell " + cell.name + ": " + key);
    }
    if (seen.size() != 3) throw std::runtime_error("incomplete cell " + cell.name);
    return cell;
}
}

std::vector<Cell> readLibrary(std::istream& input) {
    Tokens tokens(input);
    std::vector<Cell> cells;
    std::set<std::string> names;
    // Ignore library metadata and template defaults. Each cell has its own axes.
    int depth = 0;
    for (auto key = tokens.next(); !key.empty(); key = tokens.next()) {
        if (key == "{") {
            ++depth;
        } else if (key == "}") {
            if (--depth < 0) throw std::runtime_error("unexpected '}'");
        } else if (key == "cell") {
            cells.push_back(readCell(tokens));
            if (!names.insert(cells.back().name).second)
                throw std::runtime_error("duplicate cell " + cells.back().name);
        }
    }
    if (depth) throw std::runtime_error("unclosed library group");
    if (cells.empty()) throw std::runtime_error("no cells in library");
    return cells;
}

void writeTables(std::ostream& out, const std::vector<Cell>& cells, bool delays) {
    out << std::setprecision(15);
    auto writeRow = [&](const Row& row) {
        for (size_t i = 0; i < row.size(); ++i) out << (i ? ", " : "") << row[i];
        out << '\n';
    };
    for (const auto& cell : cells) {
        const auto& table = delays ? cell.delay : cell.slew;
        out << "Cell: " << cell.name << "\nCapacitance (fF): " << cell.capacitance
            << "\nindex_1 (input slew, ns): ";
        writeRow(table.inputSlew);
        out << "index_2 (load, fF): ";
        writeRow(table.load);
        out << (delays ? "cell_delay" : "output_slew") << " (ns):\n";
        for (const auto& row : table.values) writeRow(row);
        out << '\n';
    }
}
