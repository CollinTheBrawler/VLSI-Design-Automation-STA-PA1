"""Exercise the command-line interface without touching the user's reports."""
import re
import subprocess
import tempfile
import unittest
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CIRCUITS = ROOT / "Benchmarks" / "Benchmarks"
LIBRARY = ROOT / "Benchmarks" / "NLDM_lib_max2Inp.lib"


class Phase1(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.work = Path(directory.name)

    def invoke(self, *args, success=True):
        result = subprocess.run([ROOT / "parser", *args], cwd=self.work,
                                capture_output=True, text=True, timeout=30)
        if success:
            self.assertEqual(result.returncode, 0, result.stderr)
        else:
            self.assertGreater(result.returncode, 0)
            self.assertTrue(result.stderr)

    def test_c17(self):
        self.invoke("read_ckt", CIRCUITS / "c17.isc")
        self.assertEqual((self.work / "ckt_details.txt").read_text(), """\
5 primary inputs: 1, 2, 3, 4, 5
2 primary outputs: 6, 7
6 NAND gates

Fanout...
INPUT-1: NAND-8
INPUT-2: NAND-10
INPUT-3: NAND-8, NAND-9
INPUT-4: NAND-9
INPUT-5: NAND-11
NAND-6: OUTPUT
NAND-7: OUTPUT
NAND-8: NAND-6
NAND-9: NAND-10, NAND-11
NAND-10: NAND-6, NAND-7
NAND-11: NAND-7

Fanin...
NAND-6: NAND-8, NAND-10
NAND-7: NAND-10, NAND-11
NAND-8: INPUT-1, INPUT-3
NAND-9: INPUT-3, INPUT-4
NAND-10: INPUT-2, NAND-9
NAND-11: NAND-9, INPUT-5
""")

    def test_benchmark_counts(self):
        files = sorted(CIRCUITS.glob("*.isc"))
        self.assertGreaterEqual(len(files), 10)
        for path in files:
            with self.subTest(circuit=path.name):
                source = re.sub(r"#.*", "", path.read_text().upper())
                counts = Counter(re.findall(r"=\s*(\w+)", source))
                self.invoke("read_ckt", path)
                with (self.work / "ckt_details.txt").open() as report:
                    for port in ("INPUT", "OUTPUT"):
                        ids = sorted(map(int, re.findall(port + r"\s*\(\s*(\d+)", source)))
                        self.assertEqual(report.readline().strip(),
                                         f"{len(ids)} primary {port.lower()}s: " +
                                         ", ".join(map(str, ids)))
                    for name, count in sorted(counts.items()):
                        self.assertEqual(report.readline().strip(), f"{count} {name} gates")
                    self.assertEqual(report.readline(), "\n")

    def test_feedback_and_repeated_pins(self):
        path = self.work / "feedback.isc"
        path.write_text("output(50)\n50 = dff(9) # feedback\n9=nand(50,50)\n")
        self.invoke("read_ckt", path)
        report = (self.work / "ckt_details.txt").read_text()
        self.assertIn("DFF-50: NAND-9, NAND-9, OUTPUT\n", report)
        self.assertIn("NAND-9: DFF-50, DFF-50\n", report)

    def test_library(self):
        cells = re.split(r"\bcell\s*\((\w+)\)", LIBRARY.read_text())
        self.assertEqual(len(cells[1::2]), 9)
        for mode, attribute, filename in (("delays", "cell_delay", "delay_LUT.txt"),
                                          ("slews", "output_slew", "slew_LUT.txt")):
            self.invoke("read_nldm", mode, LIBRARY)
            blocks = (self.work / filename).read_text().strip().split("\n\n")
            self.assertEqual(len(blocks), 9)
            for name, cell, block in zip(cells[1::2], cells[2::2], blocks):
                with self.subTest(mode=mode, cell=name):
                    lines = block.splitlines()
                    self.assertEqual(lines[0], "Cell: " + name)
                    cap = re.search(r"capacitance\s*:\s*([^;]+)", cell).group(1)
                    self.assertEqual(float(lines[1].split(":")[1]), float(cap))
                    self.assertEqual(lines[4], attribute + " (ns):")
                    table = cell.split(attribute)[1].split("}")[0]
                    rows = re.findall(r'"([^"]+)"', table)
                    actual = [line.split(":")[-1] for line in lines[2:4] + lines[5:]]
                    self.assertEqual(len(actual), 9)
                    self.assertEqual(len(rows), 9)
                    for result, expected in zip(actual, rows):
                        self.assertEqual(len(result.split(",")), 7)
                        self.assertEqual(list(map(float, result.split(","))),
                                         list(map(float, expected.split(","))))

    def test_errors(self):
        self.invoke("read_ckt", "missing.isc", success=False)
        self.invoke("read_nldm", "invalid", LIBRARY, success=False)
        bad = self.work / "bad"
        for text in ("INPUT(1)\n2=AND(1,3)", "INPUT(1)\n1=NOT(1)",
                     "OUTPUT(7)\nINPUT(1)", "2=NAND(1,)", ""):
            bad.write_text(text)
            self.invoke("read_ckt", bad, success=False)
        self.assertFalse((self.work / "ckt_details.txt").exists())
        bad.write_text(LIBRARY.read_text().replace("0.00743070,", "", 1))
        self.invoke("read_nldm", "delays", bad, success=False)
        self.assertFalse((self.work / "delay_LUT.txt").exists())


if __name__ == "__main__":
    unittest.main(verbosity=2)
