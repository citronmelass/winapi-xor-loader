#!/usr/bin/env python3
# Dummy shellcode file + XOR encryption reference, same core as test_xor.c / whisperloader.cpp.
import os
import sys

# Secret key — read from gitignored secret_key.h (same bytes as the C build)
def _read_key() -> bytes:
    """Parse the SECRET_KEY array out of secret_key.h; raise unless present."""
    import re
    try:
        text = open("secret_key.h").read()
        hexs = re.findall(r"0x([0-9a-fA-F]{2})", re.search(r"SECRET_KEY\[\] = \{([^}]*)\}", text).group(1))
        if len(hexs) != 32:
            raise ValueError("expected 32 bytes")
        return bytes.fromhex("".join(hexs))
    except FileNotFoundError:
        raise SystemExit("error: secret_key.h missing — the secret key is not committed; create it from your private copy")

KEY = _read_key()

# XOR core: data[i] ^= key[i % len(key)] — key wraps (modulo) when it runs out
def xor(data: bytes, key: bytes) -> bytes:
    return bytes(b ^ key[i % len(key)] for i, b in enumerate(data))

def verify(path_a: str, path_b: str) -> None:
    with open(path_a, "rb") as f:
        a = f.read()
    with open(path_b, "rb") as f:
        b = f.read()
    print(("PASS" if a == b else "FAIL") + f" {path_a} vs {path_b} ({len(a)} vs {len(b)} bytes)")

def main() -> int:
    if len(sys.argv) >= 4 and sys.argv[1] == "verify":
        verify(sys.argv[2], sys.argv[3])
        return 0

    # Dummy payload to test on: small binary file with random bytes
    raw = os.urandom(256)
    with open("raw.bin", "wb") as f:
        f.write(raw)

    # Read raw shellcode bytes ("rb"), encrypt with the multi-byte key, save ("wb")
    with open("raw.bin", "rb") as f:
        data = f.read()
    with open("raw.bin_encrypted.bin", "wb") as f:
        f.write(xor(data, KEY))
    print(f"raw.bin ({len(data)} bytes) -> raw.bin_encrypted.bin")
    return 0

if __name__ == "__main__":
    sys.exit(main())
