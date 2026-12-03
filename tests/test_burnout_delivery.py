"""Native PTY timing probe; measure receipt, not just printed timestamps.

The first received event anchors the simulation clock. Initial output latency
is unknown, so this checks subsequent delivery delay, not an absolute realtime
guarantee. --calibrated uses a test driver exposing the real simulation start
time. Run outside sanitizers; allow 5 ms OS tolerance beyond the 10 ms budget.
"""
import errno
import os
import pty
import re
import select
import subprocess
import sys
import time


LINE = re.compile(
    rb"(\d+) (\d+) (has taken a dongle|is compiling|is debugging|"
    rb"is refactoring|burned out)"
)


def monotonic_now():
    # Use precisely the same OS clock as Codexion's reported start timestamp.
    return time.clock_gettime(time.CLOCK_MONOTONIC)


def observe(executable, policy, calibrated=False):
    master, slave = pty.openpty()
    process = None
    events = []
    pending = b""
    simulation_start = None
    limit = monotonic_now() + 5
    try:
        args = [executable, policy] if calibrated else [
            executable, "2", "200", "500", "1", "1", "2", "0", policy,
        ]
        process = subprocess.Popen(
            args,
            stdout=slave, stderr=slave, close_fds=True,
        )
        os.close(slave)
        slave = None
        while True:
            remaining = limit - monotonic_now()
            assert remaining > 0, "Timed out waiting for burnout/exit"
            ready, _, _ = select.select([master], [], [], remaining)
            assert ready, "No output before timeout"
            try:
                chunk = os.read(master, 65536)
            except OSError as error:
                if error.errno != errno.EIO:
                    raise
                chunk = b""  # Linux PTYs report EIO when the slave closes.
            received = monotonic_now()
            if not chunk:
                break
            pending += chunk
            while b"\n" in pending:
                line, pending = pending.split(b"\n", 1)
                if calibrated and line.startswith(b"START "):
                    assert simulation_start is None, "Duplicate start marker"
                    simulation_start = int(line.split()[1])
                    continue
                match = LINE.fullmatch(line.rstrip(b"\r"))
                assert match, f"Malformed/interleaved output: {line!r}"
                stamp, coder, state = match.groups()
                events.append((int(stamp), int(coder), state, received))
        assert not pending, "Unterminated output line"
        assert process.wait(timeout=1) == 0
    finally:
        if process is not None:
            if process.poll() is None:
                process.kill()
            process.wait()
        os.close(master)
        if slave is not None:
            os.close(slave)
    if calibrated:
        assert simulation_start is not None, "Missing simulation start marker"
    return events, simulation_start


def check(events, simulation_start=None):
    deaths = [event for event in events if event[2] == b"burned out"]
    assert len(deaths) == 1 and deaths[0] == events[-1], events
    first = events[0]
    death = deaths[0]
    assert first[2] != b"burned out", "No early output to anchor timing"
    assert death[3] - first[3] >= 0.1, "Output was buffered until shutdown"
    starts = [t for t, c, state, _ in events
              if c == death[1] and state == b"is compiling"]
    due = (starts[-1] if starts else 0) + 200
    assert due <= death[0] <= due + 15, (due, death)
    elapsed_at_receipt = first[0] + (death[3] - first[3]) * 1000
    if simulation_start is not None:
        elapsed_at_receipt = death[3] * 1000 - simulation_start
    lag = elapsed_at_receipt - due
    assert lag <= 15, f"Burnout output delivery was {lag:.1f} ms late"
    return lag


if __name__ == "__main__":
    executable = sys.argv[1] if len(sys.argv) > 1 else "./codexion"
    calibrated = "--calibrated" in sys.argv[2:]
    lags = [check(*observe(executable, policy, calibrated))
            for policy in ("fifo", "edf") for _ in range(5)]
    kind = "calibrated" if calibrated else "anchored"
    print(f"PASS: burnout delivery; maximum {kind} delay {max(lags):.1f} ms")
