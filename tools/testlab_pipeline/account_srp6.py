#!/usr/bin/env python3
"""MCM testlab SRP6 account-row helper (pure Python 3 stdlib).

Computes the core's `account.v` / `account.s` fields exactly like:

  * src/game/AccountMgr.cpp: CreateAccount(), normalizeString(),
    CalculateShaPassHash()
  * src/shared/Crypto/Authentication/SRP6.cpp: CalculateVerifier()
  * src/shared/Crypto/BigNumber.cpp: SetHexStr(), SetBinary(),
    AsByteArray() (default reverse=True), AsHexStr()
  * src/shared/Crypto/Hash/SHA1.cpp

Core details mirrored here:

  * normalizeString() upper-cases basic ASCII a-z only; other characters stay
    unchanged.
  * rI = upper-case hex of SHA1(UPPER(username) + ":" + UPPER(password)).
  * CalculateVerifier places the 20-byte rI digest in mDigest (big-endian
    order, leading zeros restored by the core's as-byte-array + reverse), hashes
    `s.AsByteArray()` (little-endian minimal bytes) followed by `mDigest`
    (A is the default zero BigNumber and contributes no bytes), then reads the
    SHA1 digest as a little-endian integer x and computes v = 7^x mod N.
  * `s` is a 32-byte salt expressed as 64 upper-case hex characters; `v` is
    returned as 64 upper-case hex characters (the numeric value the core stores
    with AsHexStr()).

CLI:

  python account_srp6.py --self-test
  python account_srp6.py --username ADMIN --password secret [--salt HEX]
  TESTLAB_ACCOUNT_PASSWORD=secret python account_srp6.py --username ADMIN

The password may be supplied with --password or TESTLAB_ACCOUNT_PASSWORD (the
installers use the environment variable so the password does not appear in the
process argument list). The password is never echoed in the output; stdout is a
JSON object with `username`, `salt`, `verifier`, and `rI`.
"""

import argparse
import hashlib
import json
import os
import secrets
import sys

# SRP6 prime and generator from SRP6::SRP6().
N = int("894B645E89E1535BBDAD5B8B290650530801B18EBFBF5E8FAB3C82872A3E9BB7", 16)
G = 7

SALT_BYTES = 32
SHA1_BYTES = 20

# Deterministic vector from src/shared/Crypto/InitializeCrypto.cpp Check_SRP6().
SELFTEST_USER = "VMANGOS"
SELFTEST_PASSWORD = "4EVER"
SELFTEST_SALT = "D04E6342FE6CB5FAE54C6182F885778D0AEFE4BFCDDC6B5C7DF7DC25FF6E3C2D"
SELFTEST_VERIFIER = "46FD48476D925C4422DD1761C299C79FD6C92B5243E4F3C6C62576C0DABD8260"


def normalize_string(value):
    """Mirror AccountMgr::normalizeString(): upper-case basic ASCII only."""
    out = []
    for ch in value:
        code = ord(ch)
        if 0x61 <= code <= 0x7A:  # a-z
            out.append(chr(code - 0x20))
        else:
            out.append(ch)
    return "".join(out)


def sha_pass_hash(username, password):
    """AccountMgr::CalculateShaPassHash(): upper hex SHA1(UPPER(user):UPPER(pass))."""
    name = normalize_string(username)
    passwd = normalize_string(password)
    digest = hashlib.sha1((name + ":" + passwd).encode("utf-8")).digest()
    return digest.hex().upper()


def _validate_hex(value, label):
    text = value.strip()
    if not text:
        raise ValueError("%s is empty" % label)
    if len(text) % 2 != 0:
        # BN_hex2bn accepts odd-length hex, pad a leading zero to keep byte math clear.
        text = "0" + text
    try:
        number = int(text, 16)
    except ValueError:
        raise ValueError("%s is not valid hex" % label)
    return number


def _salt_little_endian_minimal(salt_int):
    """BigNumber::AsByteArray() default reverse=True for a salt value.

    BN_bn2bin emits minimal big-endian bytes; AsByteArray reverses that vector,
    which is the minimal little-endian byte sequence (high zero bytes omitted).
    """
    if salt_int == 0:
        return b""
    length = (salt_int.bit_length() + 7) // 8
    return salt_int.to_bytes(length, "little")


def _digest_big_endian_restored(rI_hex):
    """The core's mDigest construction, including reverse(mDigest, mDigest+20).

    I.AsByteArray() (reverse=True) gives minimal little-endian bytes; copying
    them at the start of a zeroed 20-byte buffer and reversing the whole buffer
    yields the original 20-byte big-endian digest with leading zeros restored.
    """
    I = _validate_hex(rI_hex, "rI")
    num_bytes = (I.bit_length() + 7) // 8
    if num_bytes <= SHA1_BYTES:
        # int.to_bytes(20, "big") is the same padded big-endian form.
        return I.to_bytes(SHA1_BYTES, "big")
    # The core only copies when I.GetNumBytes() <= 20; otherwise mDigest stays zero.
    return b"\x00" * SHA1_BYTES


def calculate_verifier(rI_hex, salt_hex):
    """Return the upper-case hex verifier `v` for a precomputed rI and salt."""
    salt_int = _validate_hex(salt_hex, "salt")
    if salt_int == 0:
        raise ValueError("salt must be non-zero (SRP6::CalculateVerifier fails on zero)")
    salt_bytes = _salt_little_endian_minimal(salt_int)
    m_digest = _digest_big_endian_restored(rI_hex)

    # A is zero and AsByteArray() is empty, so SHA1 input is salt || mDigest.
    sha = hashlib.sha1(salt_bytes + m_digest).digest()
    x = int.from_bytes(sha, "little")  # BigNumber::SetBinary reverses input bytes
    v = pow(G, x, N)
    return format(v, "064X")


def compute_account(username, password, salt_hex=None):
    """Return dict with normalized username, salt, verifier and rI."""
    normalized = normalize_string(username)
    rI = sha_pass_hash(username, password)
    if salt_hex is None:
        salt = secrets.token_bytes(SALT_BYTES).hex().upper()
    else:
        text = salt_hex.strip()
        if not text:
            raise ValueError("salt is empty")
        if len(text) % 2 != 0:
            text = "0" + text
        try:
            salt_int = int(text, 16)
        except ValueError:
            raise ValueError("salt is not valid hex")
        if salt_int == 0:
            raise ValueError("salt must be non-zero")
        if len(text) > SALT_BYTES * 2:
            raise ValueError("salt must be at most %d hex characters (%d bytes)" % (SALT_BYTES * 2, SALT_BYTES))
        salt = text.upper()
    verifier = calculate_verifier(rI, salt)
    return {
        "username": normalized,
        "salt": salt,
        "verifier": verifier,
        "rI": rI,
    }


def run_self_test():
    failures = []
    rI = sha_pass_hash(SELFTEST_USER, SELFTEST_PASSWORD)
    got = calculate_verifier(rI, SELFTEST_SALT)
    if got != SELFTEST_VERIFIER:
        failures.append("verifier mismatch: got %s expected %s" % (got, SELFTEST_VERIFIER))
    lowered = sha_pass_hash("vmangos", "4ever")
    if lowered != rI:
        failures.append("ASCII normalization mismatch: %s != %s" % (lowered, rI))
    normalized = normalize_string("aZ09-\u00e9")
    if normalized != "AZ09-\u00e9":
        failures.append("normalize_string left non-ASCII or failed ASCII: %r" % normalized)
    random_row = compute_account("ADMIN", "test-password")
    if len(random_row["salt"]) != 64:
        failures.append("generated salt is not 64 hex chars")
    if len(random_row["verifier"]) != 64:
        failures.append("generated verifier is not 64 hex chars")
    if any(ch not in "0123456789ABCDEF" for ch in random_row["salt"] + random_row["verifier"]):
        failures.append("generated salt/verifier is not upper-case hex")
    if failures:
        for line in failures:
            print("SELF-TEST FAIL: " + line)
        return 1
    print("SELF-TEST PASS: VMANGOS/4EVER verifier matches Check_SRP6 vector")
    print("  salt:     " + SELFTEST_SALT)
    print("  verifier: " + SELFTEST_VERIFIER)
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description="MCM testlab SRP6 account row helper")
    parser.add_argument("--username", help="account username to normalize/hash")
    parser.add_argument(
        "--password",
        default=None,
        help="account password (default: TESTLAB_ACCOUNT_PASSWORD environment variable)",
    )
    parser.add_argument("--salt", default=None, help="optional deterministic salt hex (<= 32 bytes)")
    parser.add_argument("--self-test", action="store_true", help="run deterministic core SRP6 self-test")
    args = parser.parse_args(argv)

    if args.self_test:
        return run_self_test()

    if args.username is None or args.username == "":
        parser.error("--username is required (or use --self-test)")
    password = args.password
    if password is None:
        password = os.environ.get("TESTLAB_ACCOUNT_PASSWORD", "")
    try:
        result = compute_account(args.username, password, args.salt)
    except ValueError as exc:
        print("ERROR: %s" % exc, file=sys.stderr)
        return 2
    print(json.dumps(result, sort_keys=True))
    return 0


if __name__ == "__main__":
    sys.exit(main())
