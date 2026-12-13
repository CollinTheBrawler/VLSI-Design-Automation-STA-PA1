# EE 5301 · Programming Assignment 1 — Static Timing Analysis

Phase 1 reads ISC gate-level circuits and the supplied Nonlinear Delay Model
(NLDM) library. It generates circuit connectivity and timing table reports.
Phase 2 timing analysis is planned.

## Build and run

Use GNU Make and a C++17 compiler. Run these commands from the repository root.

```sh
make
./parser read_ckt Benchmarks/Benchmarks/c17.isc
./parser read_nldm delays Benchmarks/NLDM_lib_max2Inp.lib
./parser read_nldm slews Benchmarks/NLDM_lib_max2Inp.lib
```

Each command writes one report in the current directory and replaces any
previous report of that name. A nonzero exit status indicates failure.
`make clean` removes the executable and build files, leaving reports in place.

| Command | Report | Contents |
| --- | --- | --- |
| `read_ckt` | `ckt_details.txt` | Input and output IDs, counts by gate type, fanouts and fanins |
| `read_nldm delays` | `delay_LUT.txt` | Cell capacitance, both indexes and the 7 × 7 cell delay table |
| `read_nldm slews` | `slew_LUT.txt` | Cell capacitance, both indexes and the 7 × 7 output slew table |

## Reading the reports

The circuit reader accepts one declaration or assignment per line, numeric
node IDs, mixed-case gate names and `#` comments. It resolves connections
after reading the entire file. DFFs remain gates in Phase 1.

The circuit report lists nodes in numeric order and preserves pin order and
repeated pins in fanins. For example, c17 has 5 primary inputs, 2 primary
outputs and 6 NAND gates. In the fanin section, `NAND-9: INPUT-3, INPUT-4`
means gate 9 takes inputs 3 and 4. Its fanout entry is
`NAND-9: NAND-10, NAND-11`. The `OUTPUT` marker identifies a primary output.

The library reader supports the simplified Liberty format in
`Benchmarks/NLDM_lib_max2Inp.lib`. Each cell supplies a capacitance and
both timing tables with explicit indexes. Reports follow library order.
Rows correspond to `index_1` (input slew in ns) and columns to `index_2`
(load capacitance in fF). Table entries are in ns.

## Source and tests

- `Makefile` builds `parser` and tracks header dependencies.
- `main.cpp` handles arguments and report files.
- `circuit.h` and `circuit.cpp` define the circuit graph, ISC reader and report.
- `library.h` and `library.cpp` define the cell data, NLDM reader and reports.
- `tests/test_phase1.py` runs the CLI in temporary directories.

Run `make test` with Python 3. The tests check the full c17 report, port and
gate counts across the ten supplied circuits, feedback and repeated pins,
all nine cells' capacitances, indexes and 882 timing values, and error handling.

## Overall architecture
               USER
                 │
                 ▼
         Command-line input
                 │
                 ▼
             main.cpp
                 │
        ┌────────┴────────┐
        ▼                 ▼
   circuit.cpp       library.cpp
        │                 │
        ▼                 ▼
     .isc file         .lib file
        │                 │
        ▼                 ▼
   Circuit graph      Timing tables
        │                 │
        ▼                 ├──────────────┐
 ckt_details.txt          ▼              ▼
                    delay_LUT.txt   slew_LUT.txt

## Phase 2 plan

The future `./parser <circuit.isc>` command will write `ckt_traversal.txt`
with circuit delay, node slacks and the critical path.

The prescribed STA flow is as follows:
  1. Parse the circuit and NLDM library and construct the timing graph.
  2. Split D flip-flops (DFFs) into dummy primary inputs and outputs.
  3. Calculate gate load capacitance from fanout input capacitances.
  4. Perform forward topological traversal to propagate arrival times
     and slews using bilinear interpolation of the 7 x 7 NLDM tables.
  5. Determine circuit delay from the maximum primary-output arrival time.
  6. Perform backward traversal to propagate required arrival times.
  7. Calculate slack as required arrival time minus actual arrival time.
  8. Trace the critical path backward using minimum-slack nodes.

Assignment assumptions:
  - Primary input arrival time: 0 ps; input slew: 2 ps.
  - Wire capacitance is ignored.
  - Final-stage gates drive four times the inverter input capacitance.
  - Required arrival time at all primary outputs is 1.1 x circuit delay.
  - Delay and slew use n/2 scaling for n-input gates modeled by two-input cells.
  - Input capacitance is unchanged by this scaling.
  - Rise/fall transitions and individual input-output arcs share tables.
  - Library time units are ns; capacitance units are fF; timing reports use ps.
