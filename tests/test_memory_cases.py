"""Bounded cleanup scenarios. --native checks scenarios without checking leaks."""
import subprocess
import sys
from collections import Counter


runner, executable = sys.argv[1:]
prefix = [] if runner == "--native" else [
    runner, "--error-exitcode=99", "--leak-check=full",
    "--show-leak-kinds=all", "--errors-for-leak-kinds=all", "--track-fds=yes",
]
for policy in ("fifo", "edf"):
    cases = {
        "completion": [3, 60000, 2, 2, 2, 2, 1, policy],
        "burnout": [3, 100, 1000, 2, 2, 2, 1, policy],
        "single coder": [1, 100, 2, 2, 2, 1, 1, policy],
        "zero target": [3, 60000, 2, 2, 2, 0, 1, policy],
    }
    for name, args in cases.items():
        result = subprocess.run(
            [*prefix, executable, *map(str, args)],
            capture_output=True, text=True, timeout=60,
        )
        assert result.returncode == 0, (name, policy, result.stderr)
        lines = result.stdout.splitlines()
        deaths = [line for line in lines if line.endswith("burned out")]
        if name in ("burnout", "single coder"):
            assert len(deaths) == 1 and deaths[0] == lines[-1], lines
        else:
            assert not deaths, lines
        if name == "completion":
            starts = Counter(line.split()[1] for line in lines
                             if line.endswith("is compiling"))
            assert all(starts[str(coder)] >= 2 for coder in range(1, 4)), lines
        if name == "zero target":
            assert not lines, lines
        print(f"PASS: {policy} {name}")
print("Native scenarios only; leaks NOT checked" if not prefix
      else "PASS: Valgrind cleanup scenarios")
