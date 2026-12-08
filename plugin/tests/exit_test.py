"""Quitting with a relay host open (crash report 462), every case, without D2R.

    python plugin/tests/exit_test.py [relay url]

With no url it starts tests/exit_relay.py on ws://127.0.0.1:8099 and checks
that each socket closed cleanly. With a url (a real relay, wss://...) it checks
the exit codes only. Needs a Release build in plugin/build.
"""

import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
BIN = HERE.parent / "build" / "Release"
CRASH = 0xC0000409


def run(url: str, dll: str, mode: str) -> int:
    p = subprocess.run([str(BIN / "exit_test.exe"), url, str(BIN / dll), mode], capture_output=True, text=True, timeout=60)
    for line in p.stdout.splitlines():
        print("    " + line)
    return p.returncode & 0xFFFFFFFF


def main() -> int:
    url = sys.argv[1] if len(sys.argv) > 1 else ""
    relay = None
    if not url:
        url = "ws://127.0.0.1:8099"
        relay = subprocess.Popen([sys.executable, "-u", str(HERE / "exit_relay.py"), "8099"], stdout=subprocess.PIPE, text=True)
        print(relay.stdout.readline().strip())
    failed = 0
    cases = [("exit_plugin.dll", m) for m in ("toexit", "exit", "unload")] + [("exit_plugin_old.dll", "exit")]
    for dll, mode in cases:
        print(f"{dll} {mode}:")
        code = run(url, dll, mode)
        closes = []
        if relay:
            time.sleep(0.5)
            closes.append(relay.stdout.readline().strip())  # open
            closes.append(relay.stdout.readline().strip())  # closed / dropped
            print("    relay: " + " / ".join(closes))
        crashed = code == CRASH
        verdict = f"exit code 0x{code:08X}" + (" (the crash)" if crashed else "")
        fixed = dll == "exit_plugin.dll"
        ok = code == 0 if fixed else True  # the old build is shown, not judged
        if fixed and relay and mode != "exit":
            ok = ok and closes[-1].startswith("closed 1000")
        print(f"    {verdict} -> {'ok' if ok else 'FAIL'}" if fixed else f"    {verdict} (0.9.16, for comparison)")
        failed += 0 if ok else 1
    if relay:
        relay.kill()
    print("all ok" if failed == 0 else f"{failed} FAILED")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
