"""The two installers (Install-Testlab.ps1, setup-testlab.sh) print the same banners and step names as the original
Instalation_pipeline.ps1 look; this pins the shared strings so one cannot drift from the other."""
import os
import re
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))


def read(name):
    with open(os.path.join(HERE, name), encoding="utf-8", newline="") as fh:
        return fh.read()


STEP_NAMES = [
    "00: Starting variable definitions",
    "00b: Preflight",
    "01: Client Data Verification",
    "02: Dependency Check",
    "03: Git Source Management",
    "04: Compilation and Build",
    "04a: Client Data Extraction",
    "05: Database Generation & Imports",
    "13b: Self-Check Gates",
    "09: Installation and directory restructuring",
    "05b: Importing module SQL data",
    "13: Configuring local realmlist DB options...",
    "13c: First Account",
    "16: Starting realmd and mangosd",
]
SHARED_LINES = [
    "Single-instance lock acquired:",
    "Pipeline execution fully completed! Server environment is ready.",
    "Total pipeline run time",
    "ran for",
    "before this failure.",
    "PIPELINE STEP",
    "install_console.log",
    "install_running.lock",
]


class InstallerLook(unittest.TestCase):
    def test_step_names_in_both_installers(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        for name in STEP_NAMES:
            self.assertIn(name, ps1, "Install-Testlab.ps1 lacks step " + name)
            self.assertIn(name, sh, "setup-testlab.sh lacks step " + name)

    def test_shared_lines_in_both_installers(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        for line in SHARED_LINES:
            self.assertIn(line, ps1, "Install-Testlab.ps1 lacks: " + line)
            self.assertIn(line, sh, "setup-testlab.sh lacks: " + line)

    def test_banner_rule_is_80_equals(self):
        ps1 = read("Install-Testlab.ps1")
        self.assertRegex(ps1, r"'=' \* 80|\"=\" \* 80")

    def test_cmd_lines_never_print_arguments(self):
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            text = read(name)
            self.assertIn("[cmd]", text)
            self.assertIn("finished in", text)

    def test_long_module_lists_are_wrapped(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertIn("Write-WrappedList", ps1)
        self.assertIn("wrap_list", sh)
        for text in (ps1, sh):
            self.assertNotRegex(text, r'Modules (on|off|selected) \(\{?%?[0-9d]*\}?\): \{1\}')
            self.assertNotRegex(text, r"Modules (off|selected) \(%d\): %s")
        self.assertIn("-gt $Width", ps1)
        self.assertIn("> 100", sh)

    def test_cmd_helpers_have_callers(self):
        sh = read("setup-testlab.sh")
        self.assertGreaterEqual(len(re.findall(r"\bcmd_logged (cmake|pwsh)", sh)), 3)
        self.assertGreaterEqual(len(re.findall(r"^\s*cmd_begin ", sh, re.M)), 2)
        self.assertGreaterEqual(len(re.findall(r"^\s*cmd_end$", sh, re.M)), 2)

    def test_generated_password_not_in_transcript(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertIn("not written to install_console.log", ps1)
        self.assertRegex(ps1, r"Stop-InstallTranscript\s+Write-Host \"Generated account password")
        self.assertIn("> /dev/tty", sh)
        self.assertNotRegex(sh, r"printf 'Generated password: %s\\n' \"\$GENERATED_PASSWORD\"\n")

    def test_run_bat_is_crlf_and_attributes_pin_it(self):
        with open(os.path.join(HERE, "Run-Testlab.bat"), "rb") as fh:
            data = fh.read()
        self.assertEqual(data.count(b"\n"), data.count(b"\r\n"))
        root = os.path.abspath(os.path.join(HERE, "..", ".."))
        with open(os.path.join(root, ".gitattributes"), encoding="utf-8") as fh:
            self.assertRegex(fh.read(), r"\*\.bat\s+text eol=crlf")

    def test_lock_conflict_exit_code_2(self):
        self.assertIn("exit 2", read("Install-Testlab.ps1"))
        self.assertIn("exit 2", read("setup-testlab.sh"))
        self.assertNotIn("Complete-PipelineRun", read("Install-Testlab.ps1"))

    def test_cmake_flags_are_collapsed(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertEqual(ps1.count("Get-CmakeFlagSummary -CmakeArgs"), 3)
        self.assertNotIn('(@($Context.CmakeArgs) -join " ")', ps1)
        self.assertIn("cmake_flag_summary", sh)
        self.assertNotIn('for flag in "${CMAKE_FLAGS[@]}"; do\n        printf', sh)

    @staticmethod
    def _key(name):
        m = re.match(r"(\d+)([a-z]?):", name)
        return (int(m.group(1)), m.group(2))

    def test_ps1_banner_numbers_ascend_in_run_order(self):
        text = read("Install-Testlab.ps1")
        bodies = {}
        for m in re.finditer(r"^function (\S+) \{\n(.*?)^\}", text, re.S | re.M):
            first = re.search(r'(?:Write-PipelineHeader|Write-StepSkipped) -StepName "([^"]+)"', m.group(2))
            bodies[m.group(1)] = first.group(1) if first else None
        install = re.search(r"^function Invoke-Install \{\n(.*?)^\}", text, re.S | re.M).group(1)
        order = ["00: Starting variable definitions", "00b: Preflight", "01: Client Data Verification", "02: Dependency Check"]
        for call in re.findall(r"^\s+(Invoke-\w+) ", install, re.M):
            if bodies.get(call):
                order.append(bodies[call])
        self.assertGreaterEqual(len(order), 12)
        keys = [self._key(n) for n in order]
        self.assertEqual(keys, sorted(keys), order)

    def test_sh_banner_numbers_ascend_in_run_order(self):
        text = read("setup-testlab.sh")
        main = text[text.index("# --- Main"):]
        bodies = {}
        for m in re.finditer(r"^(\w+)\(\) \{\n(.*?)^\}", text[:text.index("# --- Main")], re.S | re.M):
            first = re.search(r'(?:step_header|step_skipped) "([^"]+)"', m.group(2))
            if first:
                bodies[m.group(1)] = first.group(1)
        order = []
        for line in main.split("\n"):
            m = re.match(r'^\s*step_header "([^"]+)"', line)
            if m:
                order.append(m.group(1))
                continue
            m = re.match(r"^(\w+)$|^(\w+) ", line)
            call = (m.group(1) or m.group(2)) if m else None
            if call in bodies:
                order.append(bodies[call])
        self.assertGreaterEqual(len(order), 12)
        keys = [self._key(n) for n in order]
        self.assertEqual(keys, sorted(keys), order)

    def test_wrapper_matches_original_contract(self):
        bat = read("Run-Testlab.bat")
        self.assertIn("Install-Testlab.ps1", bat)
        self.assertNotIn("-ExecutionPolicy Bypass", bat)
        self.assertRegex(bat, r"%\*")


if __name__ == "__main__":
    unittest.main()
