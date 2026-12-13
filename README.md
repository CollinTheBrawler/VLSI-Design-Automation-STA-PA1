# VLSI-Design-Automation-STA-PA1
EE 5301 - VLSI Design Automation I
Programming Assignment 1: Static Timing Analysis (STA)

1. PROJECT OVERVIEW
-------------------
This project implements a simplified static timing analysis flow for
ISC-format gate-level circuits using the Nonlinear Delay Model (NLDM).
Phase 1 covers netlist and Liberty library parsing; Phase 2 covers
circuit delay, gate slack, and critical path identification.

For Phase 1 in short, our program generates three files:
Command	                              Output
./parser read_ckt c17.isc	         ckt_details.txt
./parser read_nldm delays NLDM.lib	 delay_LUT.txt
./parser read_nldm slews NLDM.lib	 slew_LUT.txt

2. FILE DESCRIPTIONS
--------------------
README             - Describes the project files and execution procedure.
Makefile           - Compiles the source files into the parser executable.
[Source filename]  - Implements the command-line interface and parsing/STA routines.
[Header filename]  - Defines shared data structures and function declarations, if applicable.
[Library filename] - Provides cell capacitances, delay tables, and slew tables.
[Benchmark].isc    - Contains the circuit netlist used as input.
[Test filename]    - Contains verification scripts or test cases, if included.
[Transcript file]  - Documents external assistance, if applicable.

Replace bracketed entries with the actual archive filenames, add one line
for every additional file, and remove entries for files not submitted.

3. COMPILATION AND EXECUTION
----------------------------
On Linux, navigate to the project directory and run:

    make

The required executable is named parser. The following commands follow
the PA1 specification (replace sample_NLDM.lib with the actual library
filename for the read_nldm commands):

    ./parser read_ckt c17.isc
    ./parser read_nldm delays sample_NLDM.lib
    ./parser read_nldm slews sample_NLDM.lib
    ./parser c17.isc

For the final command, ensure that the library is available at the
location expected by the implementation.

4. GENERATED OUTPUT FILES
-------------------------
ckt_details.txt   - Reports primary inputs/outputs, gate counts, fanins, and fanouts.
delay_LUT.txt     - Reports cell delay lookup tables and their index values.
slew_LUT.txt      - Reports output slew lookup tables and their index values.
ckt_traversal.txt - Reports circuit delay, individual node slacks, and the critical path.

5. TIMING ANALYSIS METHOD
-------------------------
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

6. VERIFICATION
---------------
Recommended checks include the c17 circuit (5 primary inputs, 2 primary
outputs, and 6 NAND gates), lookup-table entries, interpolation, forward
and backward timing propagation, DFF splitting, and larger benchmarks
such as c7552 and b19_1. The assignment targets up to 100,000 gates.
Actual tests performed and results: [Complete from verified test logs.]

