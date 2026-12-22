"""The two installers (Install-Testlab.ps1, setup-testlab.sh) print the same banners and step names as the original
Instalation_pipeline.ps1 look; this pins the shared strings so one cannot drift from the other."""
import os
import re
import shutil
import subprocess
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))


def read(name):
    with open(os.path.join(HERE, name), encoding="utf-8", newline="") as fh:
        text = fh.read()
    # the scripts are CRLF in a Windows checkout; the regexes below match LF (the .bat keeps its CRLF)
    return text if name.endswith(".bat") else text.replace("\r\n", "\n")


STEP_NAMES = [
    "00: Starting variable definitions",
    "00b: Preflight",
    "01: Client Data Verification",
    "02: Dependency Check",
    "03: Git Source Management",
    "08: Compilation and Build",
    "08a: Client Data Extraction",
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

    def test_stdin_pipe_closed_by_the_child_is_not_an_exception(self):
        # a client that stops at the first failing statement closes its input early: the exit code decides, not the write
        ps1 = read("Install-Testlab.ps1")
        self.assertIn("catch [System.IO.IOException]", ps1)
        self.assertIn("$pipeClosed", ps1)

    def test_tolerated_list_is_returned_entry_by_entry(self):
        # "return ,$array" inside a function that the caller wraps in @() hands out one Object[] item: no entry would ever match
        ps1 = read("Install-Testlab.ps1")
        body = ps1.split("function Read-BotsSqlTolerated", 1)[1].split("\nfunction ", 1)[0]
        self.assertNotIn("return ,", body)
        self.assertIn("return $entries.ToArray()", body)

    def test_bots_adapter_flag_in_both_installers(self):
        # -DTB_CORE=mcm only when the bots checkout ships compat/mcm; both installers must agree
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertIn('-DTB_CORE=mcm', ps1)
        self.assertIn('-DTB_CORE=mcm', sh)
        self.assertIn('"compat") "mcm")', ps1)
        self.assertIn('compat/mcm', sh)

    def test_data_source_switches_extraction_off_in_both_installers(self):
        # a given data set replaces the extraction: Step 01 must not look for client archives in an empty client_dir
        text = "An extracted data set replaces the extraction"
        self.assertIn(text, read("Install-Testlab.ps1"))
        self.assertIn(text, read("setup-testlab.sh"))

    def test_selection_all_keeps_module_script_names_in_both_installers(self):
        # 53/54 clear raid script names for a rows-only world; selection all builds the raid modules, which own them
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            text = read(name)
            self.assertIn("53_raid_script_name_shadow.sql", text, name)
            self.assertIn("54_raid_script_name_shadow_module_scripts.sql", text, name)
            self.assertIn("selection all keeps the module script names", text, name)

    def test_unbuilt_script_names_step_in_both_installers(self):
        # names only an unbuilt module registers are cleared before the module SQL, in both installers
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            text = read(name)
            self.assertIn("unbuilt_script_names.py", text, name)
            self.assertIn("05a: Clearing script names of modules that are not built", text, name)
            self.assertLess(text.index("05a: Clearing script names"), text.index("05b: Importing module SQL data"), name)

    def test_dangling_battlemasters_after_module_sql_in_both_installers(self):
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            text = read(name)
            self.assertIn("dangling_battlemasters.sql", text, name)
            self.assertIn("05c: Removing battlemaster rows without a battleground type", text, name)
        self.assertIn("bg_template` >= 4", read("dangling_battlemasters.sql"))

    def test_areatrigger_gate_scans_only_built_modules_in_both_installers(self):
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            text = read(name)
            self.assertIn("Only the modules built into this install are scanned", text, name)
        self.assertNotIn('(Join-Path $Context.SourceDir "modules") | Where-Object', read("Install-Testlab.ps1"))
        self.assertNotIn('at_roots+=("$CFG_SOURCE_DIR/modules")', read("setup-testlab.sh"))

    def test_rows_selection_builds_the_worldsafelocs_adapter_in_both_installers(self):
        # the Tortoise dbc numbers WorldSafeLocs differently: without the adapter the core battlegrounds are not created
        self.assertIn('"rows" { [void]$selected.Add("mod-tortoise-db-scripts"); [void]$selected.Add("mod-world-safe-locs") }', read("Install-Testlab.ps1"))
        self.assertIn('SELECTED_MODULES+=("mod-tortoise-db-scripts" "mod-world-safe-locs")', read("setup-testlab.sh"))
        self.assertIn("-DMODULE_MOD_WORLD_SAFE_LOCS=dynamic", read("Install-Testlab.ps1"))
        self.assertIn("-DMODULE_MOD_WORLD_SAFE_LOCS=dynamic", read("setup-testlab.sh"))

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

    def test_db_password_env_fallback_and_never_printed(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertRegex(ps1, r'IsNullOrEmpty\(\$dbPassword\)\) \{ \$dbPassword = .*GetEnvironmentVariable\("MCM_DB_PASSWORD"\)')
        self.assertIn('text(database, "password", "") or os.environ.get("MCM_DB_PASSWORD", "")', sh)
        for line in ps1.splitlines():
            if re.search(r"Write-(Host|Ok|Sub|Warn\w*)|Write-Output", line):
                self.assertNotRegex(line, r"\$dbPassword|\.DbPassword", line)
        for line in sh.splitlines():
            if re.match(r"\s*(printf|echo|note|sub|ok|warn|die)\b", line):
                self.assertNotRegex(line, r"CFG_DB_PASSWORD", line)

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

    # The run order, one entry per banner (a step that can be skipped prints the same title either way).
    EXPECTED_ORDER = [
        "00: Starting variable definitions",
        "00b: Preflight",
        "01: Client Data Verification",
        "02: Dependency Check",
        "03: Git Source Management",
        "03b: Promoting sql/wip_updates",
        "04: Environment Cleanup",
        "05: Database Generation & Imports",
        "05a",
        "05b: Importing module SQL data",
        "05c: Removing battlemaster rows without a battleground type",
        "06: Database User Configuration",
        "07: Honor Maintenance Tables",
        "08: Compilation and Build",
        "08a: Client Data Extraction",
        "09: Installation and directory restructuring",
        "10: Configuration Injection & Tuning",
        "11: Importing bot module SQL data",
        "12: Playerbot Configuration",
        "13: Configuring local realmlist DB options...",
        "13b: Self-Check Gates",
        "13c: First Account",
        "14: Runtime Application Directory Factory",
        "15: SERVER LAUNCHER SCRIPTS",
        "16: Starting realmd and mangosd",
    ]

    @staticmethod
    def _collapse(seq):
        out = []
        for name in seq:
            name = "05a" if name.startswith("05a:") else name
            if not out or out[-1] != name:
                out.append(name)
        return out

    @classmethod
    def _sequence(cls, text, def_re, title_re, call_re, entry_body):
        """Titles and nested calls of every function in textual order, expanded from the entry body."""
        bodies = {m.group(1): m.group(2) for m in def_re.finditer(text)}

        def expand(body, seen):
            out = []
            for m in re.finditer(title_re + "|" + call_re, body, re.M):
                if m.group("title"):
                    out.append(m.group("title"))
                elif m.group("call") in bodies and m.group("call") not in seen:
                    out.extend(expand(bodies[m.group("call")], seen | {m.group("call")}))
            return out

        return cls._collapse(expand(entry_body, frozenset()))

    def _ps1_sequence(self):
        text = read("Install-Testlab.ps1")
        def_re = re.compile(r"^function (\S+) \{\n(.*?)^\}", re.S | re.M)
        title_re = r'(?:Write-PipelineHeader|Write-StepSkipped) -StepName "(?P<title>[^"]+)"'
        call_re = r"(?<![\w#\"-])(?P<call>(?:Invoke|Show)-[\w-]+)\b"
        bodies = {m.group(1): m.group(2) for m in def_re.finditer(text)}
        main_start = text.index('Write-PipelineHeader -StepName "00: Starting variable definitions"')
        entry = text[main_start:]
        entry = re.sub(r"\bInvoke-Install\b", "Invoke-Install", entry)
        return self._sequence(text, def_re, title_re, call_re, entry)

    def _sh_sequence(self):
        text = read("setup-testlab.sh")
        main_at = text.index("# --- Main")
        def_re = re.compile(r"^(\w+)\(\) \{\n(.*?)^\}", re.S | re.M)
        title_re = r'^[ \t]*(?:step_header|step_skipped) "(?P<title>[^"]+)"'
        call_re = r"^[ \t]*(?:\w+\) )?(?P<call>[a-z_]+)(?=\s*(?:;;)?$|\s)"
        entry = text[main_at:]
        return self._sequence(text[:main_at], def_re, title_re, call_re, entry)

    def _ascending(self, seq):
        keys = [self._key(n) for n in seq]
        self.assertEqual(keys, sorted(keys), seq)

    def test_ps1_banners_run_in_the_expected_order(self):
        seq = self._ps1_sequence()
        self._ascending([n for n in seq if n != "05a"])
        self.assertEqual(seq, self.EXPECTED_ORDER)

    def test_sh_banners_run_in_the_expected_order(self):
        seq = self._sh_sequence()
        self._ascending([n for n in seq if n != "05a"])
        self.assertEqual(seq, self.EXPECTED_ORDER)

    def test_both_installers_have_the_same_sequence(self):
        self.assertEqual(self._ps1_sequence(), self._sh_sequence())

    def test_skip_title_equals_run_title(self):
        for name, pattern in (("Install-Testlab.ps1", r'Write-(PipelineHeader|StepSkipped) -StepName "([^"]+)"'),
                              ("setup-testlab.sh", r'(step_header|step_skipped) "([^"]+)"')):
            text = read(name)
            run = {t for kind, t in re.findall(pattern, text) if kind in ("PipelineHeader", "step_header")}
            for kind, title in re.findall(pattern, text):
                if kind in ("StepSkipped", "step_skipped"):
                    if title.startswith(("03b", "06:", "07:", "15:")):
                        continue  # steps that are only ever printed as skipped
                    self.assertIn(title, run, name + ": skip title without a matching run title: " + title)

    def test_progress_and_stop_in_both_installers(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        for text, name in ((ps1, "ps1"), (sh, "sh")):
            self.assertIn("Press Ctrl+C to stop; progress lines show what runs", text, name)
            self.assertIn("Interrupted by user at step", text, name)
            self.assertIn("step_timings.tsv", text, name)
            self.assertIn("(an estimate; no earlier run is recorded here)", text, name)
            self.assertIn("(last run: ", text, name)
        # one first line before the first banner
        self.assertLess(ps1.index("Press Ctrl+C to stop"), ps1.index('Write-PipelineHeader -StepName "00: Starting'))
        self.assertLess(sh.index('echo "Press Ctrl+C to stop'), sh.index('step_header "00: Starting'))
        # exit code 130, the children end with the installer, the waits poll
        self.assertIn("exit 130", ps1)
        self.assertIn("exit 130", sh)
        self.assertIn("KILL_ON_JOB_CLOSE", ps1)
        self.assertIn("trap on_interrupt INT TERM HUP", sh)
        self.assertNotRegex(ps1, r"\$proc\.WaitForExit\(\)")
        # progress probes: extraction counts against the known totals, build counts, files of module SQL
        for token in ("158", "2805", "6940", "2029", "compiling", "file {0} of {1}"):
            self.assertIn(token, ps1)
        for token in ("158", "2805", "6940", "2029", "compiling", "file $file_index of"):
            self.assertIn(token, sh)

    def test_stop_scripts_exist_and_use_the_lock(self):
        bat = read("Stop-Testlab.bat")
        self.assertIn("Stop-Testlab.ps1", bat)
        self.assertIn("\r\n", bat)
        for name in ("Stop-Testlab.ps1", "stop-testlab.sh"):
            text = read(name)
            self.assertIn("install_running.lock", text)
            self.assertNotRegex(text, r"(?i)(taskkill[^\n]*/IM|pkill|killall)")

    def test_wrapper_matches_original_contract(self):
        bat = read("Run-Testlab.bat")
        self.assertIn("Install-Testlab.ps1", bat)
        self.assertNotIn("-ExecutionPolicy Bypass", bat)
        self.assertRegex(bat, r"%\*")


class DataFolderTest(unittest.TestCase):
    """data_dir lives inside the server folder by default; data_source is copied or linked and is never deleted through a link."""

    def test_default_data_dir_is_inside_the_server_dir(self):
        self.assertIn('Join-Path $serverDir "data"', read("Install-Testlab.ps1"))
        self.assertIn('os.path.join(server_dir, "data")', read("setup-testlab.sh"))
        example = read("testlab.config.example.json")
        self.assertIn('"data_source_mode": "copy"', example)
        self.assertRegex(read("README.md"), r"`data_dir`.*<server_dir>/data")

    def test_both_installers_know_data_source(self):
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            text = read(name)
            for needle in ("data_source", "data_source_mode", "Data source:"):
                self.assertIn(needle, text, name)

    def test_no_recursive_delete_reaches_the_data_folders(self):
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            for number, line in enumerate(read(name).splitlines(), 1):
                low = line.lower()
                removes = ("remove-item" in low and "-recurse" in low) or re.search(r"\brm\s+(-[a-z]*r|--recursive)", low) or "rmtree" in low
                if removes:
                    self.assertNotRegex(low, r"datadir|data_dir|data_source|datasource|cfg_data", "%s:%d deletes recursively near the data folders: %s" % (name, number, line.strip()))

    def _function_text(self, name, start):
        text = read(name)
        match = re.search(start + r".*?\n\}\n", text, re.S)
        self.assertIsNotNone(match, start)
        return match.group(0)

    def test_powershell_remove_link_only_keeps_the_target(self):
        import shutil
        import subprocess
        import tempfile
        if os.name != "nt" or not shutil.which("powershell"):
            self.skipTest("Windows PowerShell only")
        func = self._function_text("Install-Testlab.ps1", r"function Remove-LinkOnly")
        with tempfile.TemporaryDirectory() as tmp:
            target = os.path.join(tmp, "source", "dbc")
            os.makedirs(target)
            keep = os.path.join(target, "keep.dbc")
            with open(keep, "w") as fh:
                fh.write("x")
            link = os.path.join(tmp, "data")
            real = os.path.join(tmp, "realdir")
            os.makedirs(real)
            script = func + "\nNew-Item -ItemType Junction -Path '%s' -Target '%s' | Out-Null\nRemove-LinkOnly -Path '%s'\n" % (link, os.path.join(tmp, "source"), link)
            script += "try { Remove-LinkOnly -Path '%s'; 'REAL_REMOVED' } catch { 'REAL_REFUSED' }\n" % real
            out = subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-Command", script], capture_output=True, text=True)
            self.assertIn("REAL_REFUSED", out.stdout, out.stderr)
            self.assertFalse(os.path.exists(link), "the junction itself is removed")
            self.assertTrue(os.path.exists(keep), "the target file survived the removal of the link")
            self.assertTrue(os.path.isdir(real), "a real folder is refused, not removed")

    def test_shell_remove_link_only_keeps_the_target(self):
        import shutil
        import subprocess
        import tempfile
        bash = shutil.which("bash")
        if not bash:
            self.skipTest("bash needed")
        func = self._function_text("setup-testlab.sh", r"remove_link_only\(\)")
        with tempfile.TemporaryDirectory() as tmp:
            source = os.path.join(tmp, "source")
            os.makedirs(os.path.join(source, "dbc"))
            keep = os.path.join(source, "dbc", "keep.dbc")
            with open(keep, "w") as fh:
                fh.write("x")
            script = "set -u\ndie() { echo \"DIE:$*\"; exit 3; }\n" + func + "\n"
            script += "cd \"%s\"\nln -s \"%s\" data || exit 9\n[ -L data ] || exit 9\nremove_link_only data\n[ ! -e data ] && echo LINK_GONE\n" % (tmp.replace("\\", "/"), source.replace("\\", "/"))
            script += "mkdir realdir; (remove_link_only realdir) | grep -q DIE && echo REAL_REFUSED\n"
            out = subprocess.run([bash, "-c", script], capture_output=True, text=True)
            if out.returncode == 9:
                self.skipTest("symlinks are not available here")
            self.assertIn("LINK_GONE", out.stdout, out.stderr)
            self.assertIn("REAL_REFUSED", out.stdout, out.stderr)
            self.assertTrue(os.path.exists(keep), "the target file survived the removal of the link")


class DeadRowsStage(unittest.TestCase):
    """The Linux installer runs the dead-row stage the Windows one does, and the boot gate counts only unexplained lines."""

    def test_both_installers_apply_and_check_dead_rows_on_a_converted_world_and_on_a_dump(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertEqual(ps1.count('"dead_rows.py" -ToolArgs @("apply"'), 2)
        self.assertEqual(sh.count("invoke_db_tool dead_rows.py dead-rows-apply.log 0 apply"), 2)
        self.assertEqual(sh.count("invoke_gate_tool \"dead_rows\" dead_rows.py gate-dead-rows.log check"), 2)
        self.assertIn("dead_rows.py", sh.split("needed+=(live_overlay.py")[1].split(")")[0])

    def test_dead_rows_apply_comes_before_carry_src_apply_like_on_windows(self):
        sh = read("setup-testlab.sh")
        self.assertLess(sh.index("dead_rows.py dead-rows-apply.log 0 apply --db \"$WORK_TARGET\""),
                        sh.index("carry_src.py carry-apply.log 0 apply"))

    def test_boot_gate_default_counts_unexplained_lines_not_unlimited(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertIn('integer(gates, "boot_max_errors", 0)', sh)
        self.assertIn("$gateBootMaxErrors = 0", ps1)
        self.assertIn('"boot_max_errors": 0', read("testlab.config.example.json"))
        self.assertIn('integer(gates, "boot_max_warnings", 0)', sh)
        self.assertIn("$gateBootMaxWarnings = 0", ps1)
        self.assertIn('"boot_max_warnings": 0', read("testlab.config.example.json"))

    def test_safe_db_prefixes_are_configurable_in_both_installers(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertIn('"safe_db_prefixes"', ps1)
        self.assertIn('"safe_db_prefixes"', sh)
        self.assertIn("MCM_SAFE_DB_PREFIXES", ps1)
        self.assertIn("MCM_SAFE_DB_PREFIXES", sh)
        self.assertIn('"safe_db_prefixes": ["mcmwork_"]', read("testlab.config.example.json"))
        for text in (ps1, sh):
            self.assertNotIn("(mcmwork_|", text)

    def test_overlay_98_is_applied_after_97_before_health_multiplier_and_is_switchable(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertIn("97_dangling_conditions.sql", ps1)
        for text, apply_call in ((ps1, '-Tool "health_multiplier.py" -ToolArgs @("apply"'), (sh, "invoke_db_tool health_multiplier.py health-multiplier.log")):
            at98 = text.index("98_gnomeregan_upstream.sql")
            self.assertGreater(at98, text.index("90_repo_newer_values.sql"))
            self.assertLess(at98, text.index(apply_call))
            self.assertIn("overlay 98 skipped by config (apply_overlay_98 = false)", text)
            self.assertIn("apply_overlay_98", text)
        self.assertGreater(ps1.index("98_gnomeregan_upstream.sql"), ps1.index("97_dangling_conditions.sql"))
        self.assertIn('boolean(pipeline, "apply_overlay_98", True)', sh)
        self.assertIn('-Default $true -Name "database.world.pipeline.apply_overlay_98"', ps1)
        self.assertIn("overlay_98_applied", ps1)
        self.assertIn("overlay_98_applied", sh)
        self.assertIn('"apply_overlay_98": true', read("testlab.config.example.json"))

    def test_files_that_read_rows_of_49_to_52_are_not_in_the_overlay_lists(self):
        # 53 clears script_name where ai_name is EventAI (set by 49-52) and 56 repoints condition ids the rows of 49-52 name:
        # in the overlay list they run before 49-52 and match nothing, so they must be in the name-ordered follow-up loop
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        ps_list = re.search(r'\$overlayNames = @\(([^)]*)\)', ps1).group(1)
        sh_list = re.search(r'overlay_names=\(([^)]*)\)', sh).group(1)
        for label, text in (("ps1", ps_list), ("sh", sh_list)):
            names = re.findall(r'\d\d_[a-z0-9_]+\.sql', text)
            self.assertTrue(names, label)
            for late in ("53_raid_script_name_shadow.sql", "56_creature_ai_missing_conditions.sql"):
                self.assertNotIn(late, names, label + ": " + late + " would run before 49-52")
            # nothing in the overlay list may sit in the 49-60 range at all: those run after the content files (60 repoints the conditions that 57-59 rows name)
            self.assertEqual([n for n in names if 49 <= int(n[:2]) <= 54 or n[:2] in ("56", "57", "58", "59", "60")], [], label)


VCPKG_DEFAULT = os.path.join(os.environ.get("VCPKG_ROOT", "vcpkg"), "installed", "x64-windows", "bin")
VCPKG_BIN = next((d for d in (os.environ.get("VCPKG_BIN", ""), VCPKG_DEFAULT)
                  if d and os.path.isfile(os.path.join(d, "libmariadb.dll"))), VCPKG_DEFAULT)
PS_FUNCTIONS = ("Get-RuntimeLoadedCompanions", "Get-RuntimeSearchDirs", "Get-PeImportNames", "Test-SystemDllName",
                "Resolve-ImportClosure", "Find-RuntimeLoadedCompanions", "Test-RuntimeImportsResolve",
                "Get-GateModuleNeeds", "Get-GateModuleSkip")


def run_ps(body, **env):
    """Load the runtime-import functions of Install-Testlab.ps1 through the PowerShell parser (the script itself
    is not run) and evaluate body; returns stdout."""
    if shutil.which("powershell") is None:
        raise unittest.SkipTest("no powershell")
    prefix = (
        "$ErrorActionPreference='Stop';"
        "$ast=[System.Management.Automation.Language.Parser]::ParseFile($env:T_PS1,[ref]$null,[ref]$null);"
        "$names=@(" + ",".join("'%s'" % n for n in PS_FUNCTIONS) + ");"
        "foreach($f in $ast.FindAll({param($n) $n -is [System.Management.Automation.Language.FunctionDefinitionAst] -and $names -contains $n.Name},$true)){Invoke-Expression $f.Extent.Text};"
    )
    full_env = dict(os.environ, T_PS1=os.path.join(HERE, "Install-Testlab.ps1"), **env)
    res = subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-Command", prefix + body],
                         capture_output=True, text=True, env=full_env, timeout=120)
    if res.returncode != 0:
        raise AssertionError("powershell failed: " + res.stdout + res.stderr)
    return res.stdout


class RuntimeImports(unittest.TestCase):
    def test_static_look(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        for name in PS_FUNCTIONS:
            self.assertRegex(ps1, r"(?m)^function %s \{" % name)
        self.assertIn('Add-GateResult -Context $Context -Name "runtime_imports_resolve"', ps1)
        self.assertIn('gateNames.Add("runtime_imports_resolve")', ps1)
        self.assertIn('gate_names+=("runtime_imports_resolve")', sh)
        self.assertIn("check_runtime_imports_resolve", sh)
        self.assertIn("not found", sh)
        self.assertIn("legacy.dll", ps1)
        self.assertIn("legacy.dll", read("../../CMakeLists.txt"))
        self.assertNotIn('"z.dll"', ps1.split("function Get-PeImportNames")[1].split("function Get-CmakeGeneratorInfo")[0])
        for doc in ("README.md", "selection.contract.md", "../../docs/INSTALLER-V2.md"):
            self.assertIn("runtime_imports_resolve", read(doc))

    def test_parse_has_no_errors(self):
        if shutil.which("powershell") is None:
            self.skipTest("no powershell")
        out = run_ps("$e=$null;[void][System.Management.Automation.Language.Parser]::ParseFile($env:T_PS1,[ref]$null,[ref]$e);$e.Count")
        self.assertEqual(out.strip(), "0")

    def mariadb(self):
        path = os.path.join(VCPKG_BIN, "libmariadb.dll")
        if not os.path.isfile(path):
            self.skipTest("no vcpkg libmariadb.dll at " + path)
        return path

    def test_pe_reader_on_real_dll(self):
        out = run_ps("(Get-PeImportNames -Path $env:T_DLL) -join ';'", T_DLL=self.mariadb())
        names = [n.lower() for n in out.strip().split(";")]
        self.assertIn("z.dll", names)
        self.assertIn("kernel32.dll", names)
        self.assertTrue(any(n.startswith("api-ms-win-crt") for n in names), names)

    def test_closure_from_libmariadb(self):
        out = run_ps("$c=Resolve-ImportClosure -Roots @($env:T_DLL,(Join-Path $env:T_BIN 'libssl-3-x64.dll')) -SearchDirs @($env:T_BIN);"
                     "'staged=' + ((@($c.Staged)|ForEach-Object{Split-Path -Leaf $_}) -join ';');"
                     "'unresolved=' + (@($c.Unresolved) -join ';')", T_DLL=self.mariadb(), T_BIN=VCPKG_BIN)
        lines = dict(l.split("=", 1) for l in out.strip().splitlines())
        staged = [n.lower() for n in lines["staged"].split(";")]
        self.assertIn("z.dll", staged)
        self.assertTrue(any(n.startswith("libcrypto") for n in staged), staged)
        self.assertEqual(lines["unresolved"].strip(), "")

    def test_api_set_names_are_system_dlls(self):
        names = ("ext-ms-win32-subsystem-query-l1-1-0.dll", "ext-ms-onecore-appmodel-staterepository-cache-l1-1-0.dll",
                 "api-ms-win-core-synch-l1-2-0.dll", "api-ms-onecoreuap-print-render-l1-1-0.dll")
        out = run_ps("foreach ($n in ($env:T_NAMES -split ';')) { $n + '=' + (Test-SystemDllName -Name $n) }",
                     T_NAMES=";".join(names))
        for line in out.strip().splitlines():
            self.assertTrue(line.endswith("=True"), line)

    def test_closure_never_walks_into_system_dlls(self):
        # PATH lists System32: a system DLL found there is neither staged nor scanned (its API-set imports are not files)
        out = run_ps("$s=Join-Path $env:SystemRoot 'System32';"
                     "$c=Resolve-ImportClosure -Roots @($env:T_DLL) -SearchDirs @($env:T_BIN,$s);"
                     "'staged=' + ((@($c.Staged)|ForEach-Object{Split-Path -Leaf $_}) -join ';');"
                     "'unresolved=' + (@($c.Unresolved) -join ';')", T_DLL=self.mariadb(), T_BIN=VCPKG_BIN)
        lines = dict(l.split("=", 1) for l in out.strip().splitlines())
        staged = [n.lower() for n in lines["staged"].split(";") if n]
        self.assertIn("z.dll", staged)
        for n in staged:
            self.assertNotIn(n, ("user32.dll", "kernel32.dll", "kernelbase.dll", "advapi32.dll", "ws2_32.dll"))
        self.assertEqual(lines["unresolved"].strip(), "")

    def test_closure_from_a_system_executable_is_empty(self):
        exe = os.path.join(os.environ.get("SystemRoot", "C:/Windows"), "System32", "notepad.exe")
        if not os.path.isfile(exe):
            self.skipTest("no notepad.exe")
        out = run_ps("$s=Join-Path $env:SystemRoot 'System32';"
                     "$c=Resolve-ImportClosure -Roots @($env:T_EXE) -SearchDirs @($s);"
                     "'staged=' + (@($c.Staged).Count);'unresolved=' + (@($c.Unresolved) -join ';')", T_EXE=exe)
        lines = dict(l.split("=", 1) for l in out.strip().splitlines())
        self.assertEqual(lines["staged"], "0")
        self.assertEqual(lines["unresolved"].strip(), "")

    def test_gate_fails_without_z_dll_and_legacy(self):
        dll = self.mariadb()
        tmp = tempfile.mkdtemp()
        try:
            bin_dir = os.path.join(tmp, "bin")
            os.makedirs(bin_dir)
            # libmariadb.dll stands in for an executable: the gate looks for mangosd.exe/realmd.exe by name
            for exe in ("mangosd.exe", "realmd.exe"):
                shutil.copy(dll, os.path.join(bin_dir, exe))
            for name in os.listdir(VCPKG_BIN):
                if name.lower().startswith(("libcrypto", "libssl")) and name.lower().endswith(".dll"):
                    shutil.copy(os.path.join(VCPKG_BIN, name), bin_dir)
            body = ("$r=Test-RuntimeImportsResolve -BinDir $env:T_B;"
                    "$r.Problems -join ' | '")
            out = run_ps(body, T_B=bin_dir)
            self.assertIn("mangosd.exe imports z.dll", out)
            self.assertIn("runtime-loaded legacy.dll", out)
            # with z.dll and legacy.dll beside it the same folder passes
            for name in ("z.dll", "legacy.dll"):
                src = os.path.join(VCPKG_BIN, name)
                if not os.path.isfile(src):
                    self.skipTest("no " + src)
                shutil.copy(src, bin_dir)
            out = run_ps(body, T_B=bin_dir)
            self.assertEqual(out.strip(), "")
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    def test_companion_found_next_to_crypto(self):
        if not os.path.isfile(os.path.join(VCPKG_BIN, "legacy.dll")):
            self.skipTest("no vcpkg legacy.dll")
        out = run_ps("$c=Find-RuntimeLoadedCompanions -StagedPaths @('x\\libcrypto-3-x64.dll') -SearchDirs @($env:T_BIN);"
                     "(@($c.Found)|ForEach-Object{Split-Path -Leaf $_}) -join ';'", T_BIN=VCPKG_BIN)
        self.assertEqual(out.strip(), "legacy.dll")


GATE_MODULES = {"bg_safe_locs": "mod-world-safe-locs", "numbering_state": "mod-tortoise-db-scripts"}
SELECTIONS = {"rows": ["mod-tortoise-db-scripts"], "mcm": [], "all": ["mod-tortoise-db-scripts", "mod-world-safe-locs"]}


class SelectionAwareGates(unittest.TestCase):
    def test_static_look(self):
        ps1, sh, doc = read("Install-Testlab.ps1"), read("setup-testlab.sh"), read("selection.contract.md")
        for gate, module in GATE_MODULES.items():
            self.assertIn('"%s" = "%s"' % (gate, module), ps1)
            self.assertIn("%s) printf '%%s' \"%s\"" % (gate, module), sh)
            self.assertRegex(doc, r"\| `%s` \| `%s`" % (gate, module))
        self.assertIn('Get-GateModuleSkip -Context $Context -Gate "bg_safe_locs"', ps1)
        self.assertIn('Get-GateModuleSkip -Context $Context -Gate "numbering_state"', ps1)
        self.assertIn("gate_module_skip bg_safe_locs", sh)
        self.assertIn("module {0} not in the selection", ps1)
        self.assertIn("module %s not in the selection", sh)

    def test_ps_helper(self):
        for sel, modules in SELECTIONS.items():
            for gate, module in GATE_MODULES.items():
                mods = ",".join("'%s'" % m for m in modules)
                out = run_ps("$c=[pscustomobject]@{SelectedModules=@(%s)};$r=Get-GateModuleSkip -Context $c -Gate '%s';"
                             "if($null -eq $r){'RUN'}else{$r};$n=Get-GateModuleSkip -Context $c -Gate 'health_exact';"
                             "if($null -eq $n){'RUN'}else{$n}" % (mods, gate)).split()
                expect = "RUN" if module in modules else "module %s not in the selection" % module
                self.assertEqual(" ".join(out), expect + " RUN", (sel, gate))

    def test_sh_helper(self):
        bash = shutil.which("bash")
        if bash is None:
            self.skipTest("no bash")
        sh = read("setup-testlab.sh")
        funcs = []
        for name in ("in_list", "module_selected", "gate_module_needs", "gate_module_skip"):
            m = re.search(r"(?ms)^%s\(\) \{.*?^\}\n" % name, sh)
            self.assertIsNotNone(m, name)
            funcs.append(m.group(0))
        for sel, modules in SELECTIONS.items():
            for gate, module in GATE_MODULES.items():
                script = "\n".join(funcs) + "\nSELECTED_MODULES=(%s)\nif d=\"$(gate_module_skip %s)\"; then echo \"$d\"; else echo RUN; fi\n" % (
                    " ".join(modules), gate)
                res = subprocess.run([bash, "-c", script], capture_output=True, text=True)
                expect = "RUN" if module in modules else "module %s not in the selection" % module
                self.assertEqual(res.stdout.strip(), expect, (sel, gate, res.stderr))


if __name__ == "__main__":
    unittest.main()
