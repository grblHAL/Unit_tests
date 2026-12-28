import subprocess
import unittest
from unittest.mock import patch

from check_rtcp_compile import main, matches_signature_defect


class RtcpCompileTests(unittest.TestCase):
    def test_exact_source_lines_and_signature_errors_only(self):
        clang = "/repo/core/kinematics/rtcp_ac.c:517:12: error: returning 'axes_signals_t' from a function with incompatible result type 'bool'\n"
        gcc = "/repo/core/kinematics/rtcp_ac.c:517:12: error: incompatible types when returning type 'axes_signals_t' but '_Bool' was expected\n"
        assignment = "/repo/core/kinematics/rtcp_ac.c:549:42: error: incompatible function pointer types assigning to 'homing_cycle_validate_ptr'\n"
        for output in (clang, gcc, clang + assignment):
            self.assertTrue(matches_signature_defect(output))
        for output in (assignment, clang.replace("517", "518"), clang.replace("rtcp_ac.c", "other.c"),
                       clang + "other.c:1:1: error: missing header\n", clang + "clang: error: compiler crashed\n", "compiler crashed"):
            self.assertFalse(matches_signature_defect(output))
        for code, output, expected in ((1, clang, 1), (0, clang, 0), (-11, clang, 0), (139, clang, 0), (1, assignment, 0)):
            with patch("check_rtcp_compile.subprocess.run", return_value=subprocess.CompletedProcess([], code, "", output)), patch("builtins.print"):
                self.assertEqual(main(), expected)
