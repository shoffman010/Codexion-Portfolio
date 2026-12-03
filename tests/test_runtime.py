"""Exercise the real executable, including its monitor and serialized logs."""
import re
import subprocess
import sys
import time
from collections import Counter


EXECUTABLE = sys.argv[1] if len(sys.argv) > 1 else "./codexion"
LINE = re.compile(
    r"(\d+) (\d+) (has taken a dongle|is compiling|is debugging|"
    r"is refactoring|burned out)"
)


def run(args):
    started = time.monotonic()
    result = subprocess.run(
        [EXECUTABLE, *map(str, args)], capture_output=True, text=True, timeout=10
    )
    assert result.returncode == 0, result.stderr
    events = []
    for line in result.stdout.splitlines():
        match = LINE.fullmatch(line)
        assert match, f"Invalid or interleaved log: {line!r}"
        timestamp, coder, state = match.groups()
        events.append((int(timestamp), int(coder), state))
    assert all(1 <= coder <= args[0] for _, coder, _ in events)
    return events, time.monotonic() - started


def completion(policy, count, target=4):
    args = [count, 5000, 5, 3, 2, target, 4, policy]
    events, _ = run(args)
    compiles = Counter()
    taken = Counter()
    last_start = {}
    last_state = {}
    available = {}
    for timestamp, coder, state in events:
        assert state != "burned out", events
        if state == "has taken a dongle":
            taken[coder] += 1
        elif state == "is compiling":
            assert taken[coder] == 2
            taken[coder] = 0
            if coder in last_start:
                assert last_state[coder] == "is refactoring"
                assert timestamp - last_start[coder] >= 10
            for dongle in (coder - 1, coder % count):
                assert timestamp >= available.get(dongle, 0)
                available[dongle] = timestamp + args[2] + args[6]
            last_start[coder] = timestamp
            compiles[coder] += 1
        elif state == "is debugging":
            assert last_state[coder] == "is compiling"
            assert timestamp - last_start[coder] >= args[2]
        elif state == "is refactoring":
            assert last_state[coder] == "is debugging"
        if state != "has taken a dongle":
            last_state[coder] = state
    assert all(compiles[coder] >= target for coder in range(1, count + 1))


def burnout(policy, count, deadline, compile_time):
    events, elapsed = run([count, deadline, compile_time, 5, 5, 2, 2, policy])
    deaths = [event for event in events if event[2] == "burned out"]
    assert len(deaths) == 1 and deaths[0] == events[-1], events
    timestamp, coder, _ = deaths[0]
    starts = [t for t, c, s in events if c == coder and s == "is compiling"]
    due = (starts[-1] if starts else 0) + deadline
    # Native timing check; allow the subject's small OS scheduling tolerance.
    assert due <= timestamp <= due + 15, (due, timestamp)
    assert elapsed < 1, elapsed
    if count == 1:
        assert not starts


for policy in ("fifo", "edf"):
    for count in (2, 3, 5, 8, 31):
        completion(policy, count)
    for _ in range(5):
        burnout(policy, 1, 30, 5)
        burnout(policy, 3, 30, 100)
        burnout(policy, 2, 0, 0)
    events, _ = run([1, 0, 0, 0, 0, 0, 0, policy])
    assert not events, events

for count in (3, 7, 16):
    completion("edf", count, target=40)

valid = ["2", "100", "5", "5", "5", "1", "1", "fifo"]
invalid = [[], valid[:-1], valid + ["extra"]]
for index in range(7):
    for value in ("-1", "1.5", "", "2147483648", "abc"):
        args = valid.copy()
        args[index] = value
        invalid.append(args)
invalid.extend([["0", *valid[1:]], [*valid[:-1], "FIFO"]])
for args in invalid:
    result = subprocess.run(
        [EXECUTABLE, *args], capture_output=True, text=True, timeout=2
    )
    assert result.returncode != 0, args
print("PASS: runtime completion, cooldown, burnout, zero target, and invalid input")
