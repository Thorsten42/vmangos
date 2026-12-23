"""Rules that hold with the same words in both installers (Install-Testlab.ps1, setup-testlab.sh)."""
import os
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))


def read(name):
    with open(os.path.join(HERE, name), encoding="utf-8", newline="") as fh:
        return fh.read().replace("\r\n", "\n")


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
        self.assertRegex(read("Install-Testlab.ps1"), r'@\("repo", "dump"\) -ccontains \$Context\.WorldSource')
        self.assertRegex(read("setup-testlab.sh"), r'"\$CFG_WORLD_SOURCE" == "repo" \|\| "\$CFG_WORLD_SOURCE" == "dump"')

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
