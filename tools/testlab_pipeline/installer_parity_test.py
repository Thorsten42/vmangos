"""The world pipeline stage runs the same steps in the same order in both installers (Install-Testlab.ps1, setup-testlab.sh).

Method (offline, static): from the text of each script take the region between the `1/8` and the `8/8` stage banners of the world
pipeline, drop comment lines, and list in order of appearance
  * the stage banners (`N/8`),
  * the package pre names and overlay names (the two name lists, expanded where the loop over them stands),
  * the package follow-up loop,
  * every SQL file of the database repository overlay folder (`overlay/<name>.sql`),
  * every database tool call as `tool.py mode` (mode = the first of apply/check/origin/stage on the line, else empty), gates included.
The two ordered lists must be equal after the names are normalised (extension and quotes dropped). A step that exists in only one
script has to be in ONLY_PS1 / ONLY_SH below with the reason."""
import os
import re
import subprocess
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))

# step -> reason; both empty today: any entry here is a platform-specific step, not a drift
ONLY_PS1 = {}
ONLY_SH = {}

PS1_START, PS1_END = 'Write-Sub "1/8', 'Write-Ok "8/8'
SH_START, SH_END = 'sub "1/8', 'sub "8/8'


def read(name):
    with open(os.path.join(HERE, name), encoding="utf-8", newline="") as fh:
        return fh.read().replace("\r\n", "\n")


def norm(name):
    return re.sub(r"\.(sql|py)$", "", name.strip("\"' "))


def region(text, start, end):
    a = text.index(start)
    b = text.index(end, a)
    return text[a:b]


def tool_mode(rest):
    m = re.search(r"[\"' ,(](apply|check|origin|stage)[\"' ,)]", rest)
    return m.group(1) if m else ""


def steps(text, kind):
    """Ordered step list of the pipeline stage of one script; kind is 'ps1' or 'sh'."""
    if kind == "ps1":
        reg = region(text, PS1_START, PS1_END)
        pre = re.search(r"\$preNames\s*=\s*@\((.*?)\)", text, re.S).group(1)
        ovl = re.search(r"\$overlayNames\s*=\s*@\((.*?)\)", text, re.S).group(1)
        pre = [norm(x) for x in re.findall(r'"([^"]+)"', pre)]
        ovl = [norm(x) for x in re.findall(r'"([^"]+)"', ovl)]
        pre_loop, ovl_loop, follow_loop = r"in \$preNames\b", r"in \$overlayNames\b", r"in \$packageFiles\b"
        banner = r'Write-(?:Sub|Ok) "(\d)/8'
    else:
        reg = region(text, SH_START, SH_END)
        pre = norm_list(re.search(r"pre_names=\((.*?)\)", text, re.S).group(1))
        ovl = norm_list(re.search(r"overlay_names=\((.*?)\)", text, re.S).group(1))
        pre_loop, ovl_loop, follow_loop = r"in \"\$\{pre_names\[@\]\}\"", r"in \"\$\{overlay_names\[@\]\}\"", r"in \"\$\{package_files\[@\]\}\""
        banner = r'sub "(\d)/8'
    out = []
    for line in reg.split("\n"):
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        m = re.search(banner, s)
        if m:
            out.append("stage %s/8" % m.group(1))
        if re.search(r"\b(foreach|for)\b", s):
            if re.search(pre_loop, s):
                out.extend("pre " + n for n in pre)
            elif re.search(ovl_loop, s):
                out.extend("overlay " + n for n in ovl)
            elif re.search(follow_loop, s):
                out.append("package follow-ups")
        for m in re.finditer(r"overlay[\\/](\w+\.sql)", s):
            out.append("repo overlay " + norm(m.group(1)))
        for m in re.finditer(r"\b(\w+\.py)\b", s):
            out.append("tool %s %s" % (norm(m.group(1)), tool_mode(s[m.end():])))
    return [x.rstrip() for x in out]


def norm_list(body):
    return [norm(x) for x in body.split()]


def difference(ps1, sh):
    """Entries in one list and not the other, in order, minus the allow-lists; an empty result means parity."""
    problems = []
    a = [x for x in ps1 if x not in ONLY_PS1]
    b = [x for x in sh if x not in ONLY_SH]
    if a != b:
        for i in range(max(len(a), len(b))):
            x = a[i] if i < len(a) else "<end>"
            y = b[i] if i < len(b) else "<end>"
            if x != y:
                problems.append("position %d: ps1 %r, sh %r" % (i, x, y))
                break
        sa, sb = set(a), set(b)
        problems += ["only in ps1: %s" % x for x in a if x not in sb]
        problems += ["only in sh: %s" % x for x in b if x not in sa]
    return problems


class InstallerParity(unittest.TestCase):
    def test_world_pipeline_step_order(self):
        ps1 = steps(read("Install-Testlab.ps1"), "ps1")
        sh = steps(read("setup-testlab.sh"), "sh")
        self.assertIn("repo overlay 97_dangling_conditions", ps1)
        self.assertIn("repo overlay 98_gnomeregan_upstream", sh)
        self.assertEqual(difference(ps1, sh), [], "the two installers apply different steps or in a different order")

    def test_97_sits_between_follow_ups_and_98(self):
        for kind, name in (("ps1", "Install-Testlab.ps1"), ("sh", "setup-testlab.sh")):
            s = steps(read(name), kind)
            i = s.index("package follow-ups")
            self.assertEqual(s[i + 1:i + 4], ["repo overlay 97_dangling_conditions", "repo overlay 98_gnomeregan_upstream", "tool health_multiplier apply"], name)

    def test_detects_a_missing_97(self):
        """The extraction run on the sh without its 97 step (the text before the step was added) reports the difference."""
        sh = read("setup-testlab.sh")
        without = re.sub(r"[^\n]*97_dangling_conditions[^\n]*\n", "", sh)
        self.assertNotEqual(sh, without)
        problems = difference(steps(read("Install-Testlab.ps1"), "ps1"), steps(without, "sh"))
        self.assertTrue(any("97_dangling_conditions" in p for p in problems), problems)


REFUSAL = ("The rows package needs mod-tortoise-db-scripts (it registers the condition types, target types and script commands "
           "the package uses). Use selection all, rows or both without modules.off for it, or world source stock (a database repository "
           "without the converted world).")


class BootGateAndRowsWorld(unittest.TestCase):
    """The boot gate honesty and the rows-module world rule exist, with the same words, in both installers."""

    def test_refusal_text_and_condition_in_both(self):
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            text = read(name)
            self.assertIn(REFUSAL, text, name)
            self.assertIn("mod-tortoise-db-scripts", text[text.index(REFUSAL) - 900:text.index(REFUSAL)], name)
        self.assertRegex(read("Install-Testlab.ps1"), r'@\("repo", "pipeline", "dump"\) -ccontains \$Context\.WorldSource')
        self.assertRegex(read("setup-testlab.sh"), r'"\$CFG_WORLD_SOURCE" == "pipeline" \|\| "\$CFG_WORLD_SOURCE" == "dump"')

    def test_negative_boot_max_warnings_refused_in_both(self):
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            self.assertIn("gates.boot_max_warnings must be 0 or more", read(name), name)

    def test_negative_boot_max_errors_refused_in_both(self):
        for name in ("Install-Testlab.ps1", "setup-testlab.sh"):
            self.assertIn("gates.boot_max_errors must be 0 or more", read(name), name)

    def test_unexplained_compared_and_printed_in_both(self):
        ps1, sh = read("Install-Testlab.ps1"), read("setup-testlab.sh")
        self.assertIn("[int]$report.unexplained_error_count -gt [int]$Context.GateBootMaxErrors", ps1)
        self.assertIn('unexplained <= int(os.environ["BOOT_MAX"])', sh)
        for text in (ps1, sh):
            self.assertIn("ERROR lines", text)
            self.assertIn("(unexplained ", text)
            self.assertIn("allow-listed ", text)
            self.assertIn("), unexplained warnings ", text)
            self.assertIn("unexplained_warning_count", text)

    def test_docs_state_the_rule(self):
        for name in ("selection.contract.md", "README.md"):
            self.assertIn("unexplained warnings N", read(name), name)
        self.assertIn(REFUSAL.split(" (")[0], read("selection.contract.md"))


if __name__ == "__main__":
    unittest.main()
