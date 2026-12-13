#pragma once

#include <iosfwd>
#include <map>
#include <set>
#include <string>
#include <vector>

struct Node {
    std::string type;
    std::vector<int> fanin;
    std::vector<int> fanout;
};

struct Circuit {
    std::map<int, Node> nodes;
    std::set<int> inputs;
    std::set<int> outputs;

    void writeDetails(std::ostream& out) const;
};

Circuit readCircuit(std::istream& input);
