"""Recognize the outstanding RTCP homing-signature compile defect only."""
import re
import subprocess
import sys


def matches_signature_defect(output):
    errors = re.findall(r"^(.+?):(\d+):\d+: (?:fatal )?error: (.+)$", output, re.MULTILINE)
    diagnostics = [line for line in output.splitlines() if re.search(r"\berror:", line)]
    if not errors or len(diagnostics) != len(errors):
        return False
    returning = False
    for source, line, message in errors:
        if not source.replace("\\", "/").endswith("/core/kinematics/rtcp_ac.c"):
            return False
        if line == "517" and "returning" in message and "axes_signals_t" in message and re.search(r"\b(?:bool|_Bool)\b", message):
            returning = True
        elif not (line == "549" and "homing_cycle_validate_ptr" in message and "incompatible" in message):
            return False
    return returning


def main():
    try:
        result = subprocess.run(sys.argv[1:], capture_output=True, text=True,
                                errors="replace", timeout=15)
        output = result.stdout + result.stderr
        print(output)
        if result.returncode == 1 and matches_signature_defect(output):
            print("Known RTCP compile defect reproduced; RTCP runtime assertions are unvalidated.")
            return 1
        print("Expected RTCP compile defect absent or changed; review its exception.")
    except (OSError, subprocess.TimeoutExpired) as error:
        print(error)
    # WILL_FAIL must reject fixed code, unrelated errors and runner failures.
    return 0


if __name__ == "__main__":
    sys.exit(main())
