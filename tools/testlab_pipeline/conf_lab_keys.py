#!/usr/bin/env python3
"""conf_lab_keys: assert the gameplay keys of a lab mangosd.conf.

Usage: conf_lab_keys.py <mangosd.conf> [--json-only]
Reads only the conf file. Exit 0 = every key present with the expected value, 1 = a key is
missing or differs (each is printed with expected and actual), 2 = the file cannot be read.
A GATE_JSON line carries the result; the last line is the human summary.
"""
import json
import re
import sys

# Values the installer writes into the lab conf; every lab check runs under these world rules.
LAB_KEYS = [
    ("ShowHealthValues", "1"),
    ("ServerTrace.Enable", "1"),
    ("ThreatRadius", "100"),
    ("Visibility.Distance.Continents", "250"),
    ("Visibility.Distance.Instances", "250"),
    ("MaxCreaturesAttackRadius", "35"),
    ("MaxPlayersStealthDetectRange", "40"),
    ("MaxCreaturesStealthDetectRange", "10"),
    ("DebuffLimit", "40"),
    ("DynamicRespawn.Range", "120"),
    ("DynamicRespawn.PercentPerPlayer", "7"),
    ("DynamicRespawn.MaxReductionRate", "0.25"),
    ("DynamicRespawn.MinRespawnTime", "25"),
    ("DynamicRespawn.AffectRespawnTimeBelow", "900"),
    ("DynamicRespawn.AffectLevelBelow", "60"),
    ("DynamicRespawn.PlayersThreshold", "4"),
    ("DynamicRespawn.PlayersMaxLevelDiff", "5"),
    ("AllowTwoSide.Accounts", "1"),
    ("AllowTwoSide.WhoList", "1"),
    ("AllowTwoSide.AddFriend", "1"),
    ("AllowTwoSide.Interaction.Chat", "1"),
    ("AllowTwoSide.Interaction.Channel", "1"),
    ("AllowTwoSide.Interaction.Group", "1"),
    ("AllowTwoSide.Interaction.Guild", "1"),
    ("AllowTwoSide.Interaction.Trade", "1"),
    ("AllowTwoSide.Interaction.Auction", "1"),
    ("AllowTwoSide.Interaction.Mail", "1"),
    ("GM.LoginState", "1"),
    ("GM.Visible", "0"),
    ("GM.AcceptTickets", "1"),
    ("GM.Chat", "1"),
    ("GM.WhisperingTo", "1"),
    ("GM.StartLevel", "60"),
    ("GM.LowerSecurity", "1"),
    ("GM.AllowPublicChannels", "1"),
]

_LINE = re.compile(r"^\s*([A-Za-z0-9_.]+)\s*=\s*(.*?)\s*$")


def read_conf(path):
    values = {}
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        for line in fh:
            if line.lstrip().startswith("#"):
                continue
            m = _LINE.match(line)
            if m:
                values[m.group(1)] = m.group(2).strip('"')
    return values


def same(expected, actual):
    if expected == actual:
        return True
    try:
        return float(expected) == float(actual)
    except (TypeError, ValueError):
        return False


def check(values):
    bad = []
    for key, expected in LAB_KEYS:
        actual = values.get(key)
        if actual is None or not same(expected, actual):
            bad.append({"key": key, "expected": expected, "actual": actual})
    return bad


def main(argv):
    args = [a for a in argv[1:] if not a.startswith("--")]
    if len(args) != 1:
        print("usage: conf_lab_keys.py <mangosd.conf>", file=sys.stderr)
        return 2
    try:
        values = read_conf(args[0])
    except OSError as exc:
        print("conf_lab_keys: cannot read %s: %s" % (args[0], exc), file=sys.stderr)
        return 2
    bad = check(values)
    for b in bad:
        print("FAIL %s expected %s actual %s" % (b["key"], b["expected"], b["actual"] if b["actual"] is not None else "<absent>"))
    print("GATE_JSON " + json.dumps({"gate": "conf_lab_keys", "conf": args[0], "checked": len(LAB_KEYS),
                                     "status": "FAIL" if bad else "PASS", "failures": bad}, sort_keys=True))
    if bad:
        print("conf_lab_keys FAIL: %d of %d keys: %s" % (len(bad), len(LAB_KEYS), ", ".join(b["key"] for b in bad)))
        return 1
    print("conf_lab_keys PASS: %d keys as the lab expects" % len(LAB_KEYS))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
