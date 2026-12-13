#include "circuit.h"

#include <algorithm>
#include <cctype>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <utility>

Circuit readCircuit(std::istream& input) {
    static const std::regex port(R"(^\s*(INPUT|OUTPUT)\s*\(\s*(\d+)\s*\)\s*$)");
    static const std::regex gate(R"(^\s*(\d+)\s*=\s*([A-Z][A-Z0-9_]*)\s*\(([^)]*)\)\s*$)");
    Circuit circuit;
    std::string line;
    int number = 0;
    while (std::getline(input, line)) {
        ++number;
        line = line.substr(0, line.find('#'));
        if (line.find_first_not_of(" \t\r\n") == std::string::npos) continue;
        std::transform(line.begin(), line.end(), line.begin(),
                       [](unsigned char ch) { return std::toupper(ch); });
        const auto error = [&](const std::string& message) {
            return std::runtime_error("line " + std::to_string(number) + ": " + message);
        };

        std::smatch match;
        int id;
        Node node;
        if (std::regex_match(line, match, port)) {
            id = std::stoi(match[2]);
            if (match[1] == "OUTPUT") {
                if (!circuit.outputs.insert(id).second) throw error("duplicate output");
                continue;
            }
            circuit.inputs.insert(id);
            node.type = "INPUT";
        } else if (std::regex_match(line, match, gate)) {
            id = std::stoi(match[1]);
            node.type = match[2];
            if (node.type == "INPUT" || node.type == "OUTPUT")
                throw error("port name used as a gate type");
            std::istringstream pins(match[3].str());
            while (true) {
                int source;
                if (!(pins >> source) || source < 0) throw error("invalid fanin");
                node.fanin.push_back(source);
                pins >> std::ws;
                if (pins.eof()) break;
                if (pins.get() != ',') throw error("expected comma between fanins");
            }
        } else {
            throw error("expected INPUT, OUTPUT or a gate assignment");
        }
        if (!circuit.nodes.emplace(id, std::move(node)).second)
            throw error("multiple drivers for node " + std::to_string(id));
    }
    if (input.bad()) throw std::runtime_error("error reading circuit");
    if (circuit.nodes.empty()) throw std::runtime_error("empty circuit");

    // Resolve connections after all drivers are known, including DFF feedback.
    auto driver = [&](int id) -> Node& {
        auto it = circuit.nodes.find(id);
        if (it == circuit.nodes.end())
            throw std::runtime_error("undefined node " + std::to_string(id));
        return it->second;
    };
    for (int id : circuit.outputs) driver(id);
    for (const auto& [id, node] : circuit.nodes)
        for (int source : node.fanin) driver(source).fanout.push_back(id);
    return circuit;
}

void Circuit::writeDetails(std::ostream& out) const {
    auto ports = [&](const char* name, const std::set<int>& ids) {
        out << ids.size() << " primary " << name << ": ";
        for (int id : ids) out << (id == *ids.begin() ? "" : ", ") << id;
        out << '\n';
    };
    ports("inputs", inputs);
    ports("outputs", outputs);
    std::map<std::string, int> counts;
    for (const auto& [id, node] : nodes)
        if (!inputs.count(id)) ++counts[node.type];
    for (const auto& [type, count] : counts) out << count << ' ' << type << " gates\n";

    auto label = [&](int id) { out << nodes.at(id).type << '-' << id; };
    auto connections = [&](int id, const std::vector<int>& neighbors, bool output) {
        label(id);
        out << ": ";
        for (size_t i = 0; i < neighbors.size(); ++i) {
            if (i) out << ", ";
            label(neighbors[i]);
        }
        if (output) out << (neighbors.empty() ? "" : ", ") << "OUTPUT";
        out << '\n';
    };
    out << "\nFanout...\n";
    for (const auto& [id, node] : nodes) connections(id, node.fanout, outputs.count(id));
    out << "\nFanin...\n";
    for (const auto& [id, node] : nodes)
        if (!inputs.count(id)) connections(id, node.fanin, false);
}
