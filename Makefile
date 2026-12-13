CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
OBJECTS = main.o circuit.o library.o

.PHONY: all clean test
all: parser

parser: $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)

test: parser
	python3 tests/test_phase1.py

clean:
	$(RM) parser $(OBJECTS) $(OBJECTS:.o=.d)
