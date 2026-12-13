#include "circuit.h"
#include "library.h"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
template <typename Writer>
void writeReport(const std::string& path, Writer write) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot open " + path + " for writing");
    write(out);
    out.close();
    if (!out) throw std::runtime_error("failed to write " + path);
}
}

int main(int argc, char* argv[]) {
    const std::string command = argc > 1 ? argv[1] : "";
    const std::string mode = argc > 2 ? argv[2] : "";
    const bool circuit = argc == 3 && command == "read_ckt";
    const bool library = argc == 4 && command == "read_nldm" &&
                         (mode == "delays" || mode == "slews");
    if (!circuit && !library) {
        std::cerr << "Usage: parser read_ckt <circuit.isc>\n"
                     "       parser read_nldm <delays|slews> <library.lib>\n";
        return 2;
    }

    const std::string path = argv[argc - 1];
    try {
        std::ifstream input(path);
        if (!input) throw std::runtime_error("cannot open input file");
        if (circuit) {
            auto netlist = readCircuit(input);
            writeReport("ckt_details.txt", [&](auto& out) { netlist.writeDetails(out); });
        } else {
            auto cells = readLibrary(input);
            const bool delays = mode == "delays";
            writeReport(delays ? "delay_LUT.txt" : "slew_LUT.txt", [&](auto& out) {
                writeTables(out, cells, delays);
            });
        }
    } catch (const std::exception& error) {
        std::cerr << path << ": " << error.what() << '\n';
        return 1;
    }
}
