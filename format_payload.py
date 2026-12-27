#!/usr/bin/env python3
"""Format bytes into raw binary, a Python literal, or a C array.

Reads an input file as raw bytes ("rb"), applies the XOR core
(data[i] ^ key[i % len(key)], same as encrypt.py / whisperloader.cpp) with the
resolved key, then writes the result to --out in the requested format:

  raw     bytes as-is, written with "wb"
  python  Python bytes literal: buf = b"\x12\xa1\x4f"
  c       C byte array:         unsigned char buf[] = { 0x12, 0xa1, 0x4f };

Key resolution: --key takes a text string (encoded UTF-8 to bytes),
--key-hex takes hex digits ("deadbeef"); giving both is an error.
Giving neither uses the secret default key from encrypt.py.

--decrypt labels the run as decryption. XOR is symmetric, so the bytes
are identical either way — the flag sets the message wording only.
It cannot be combined with --no-xor.
"""
import argparse
import sys

from encrypt import KEY as DEFAULT_KEY, xor


def format_raw(data: bytes) -> bytes:
    """Return the bytes unchanged — written to --out with "wb"."""
    return data


def format_python(data: bytes, var: str = "buf") -> str:
    """Format bytes as a Python bytes literal, e.g. buf = b"\x12\xa1\x4f".

    Every byte is escaped as \\xNN so the literal stays valid for any content.
    """
    escaped = "".join(f"\\x{b:02x}" for b in data)
    return f'{var} = b"{escaped}"\n'


def format_c(data: bytes, var: str = "buf") -> str:
    """Format bytes as a C array definition, e.g. unsigned char buf[] = { 0x12, 0xa1, 0x4f };"""
    body = ", ".join(f"0x{b:02x}" for b in data)
    return f"unsigned char {var}[] = {{ {body} }};\n"


def resolve_key(args: argparse.Namespace) -> bytes:
    """Resolve the key: --key (text) or --key-hex (hex) or the encrypt.py default.

    Exits with an error when both key flags are given (ambiguous input).
    """
    if args.key and args.key_hex:
        raise SystemExit("error: --key and --key-hex are mutually exclusive")
    if args.key_hex:
        return bytes.fromhex(args.key_hex)
    if args.key:
        return args.key.encode("utf-8")
    return DEFAULT_KEY


def main() -> int:
    """CLI entry point: parse flags, read input ("rb"), XOR, format, write output."""
    parser = argparse.ArgumentParser(description="Format (optionally XOR-processed) bytes as raw/python/c.")
    parser.add_argument("--in", dest="infile", required=True, help='input file, read as binary ("rb")')
    parser.add_argument("--out", required=True, help='output file ("wb" for raw, text for python/c)')
    parser.add_argument("--format", choices=("raw", "python", "c"), default="raw", help="output format")
    parser.add_argument("--key", help="key as a text string (UTF-8 encoded to bytes)")
    parser.add_argument("--key-hex", dest="key_hex", help="key as a hex string, e.g. deadbeef")
    parser.add_argument("--no-xor", action="store_true", help="skip XOR entirely (format the input bytes unchanged)")
    parser.add_argument("--decrypt", action="store_true", help="label the run as decryption (XOR is symmetric — same operation); not with --no-xor")
    args = parser.parse_args()

    if args.decrypt and args.no_xor:
        raise SystemExit("error: --decrypt and --no-xor are mutually exclusive")

    key = resolve_key(args)

    # Read the raw input bytes ("rb")
    with open(args.infile, "rb") as f:
        data = f.read()

    # XOR core before formatting (encrypt or decrypt — the operation is symmetric).
    # --no-xor skips this step: input bytes go straight to formatting.
    if not args.no_xor:
        data = xor(data, key)

    if args.format == "raw":
        with open(args.out, "wb") as f:
            f.write(format_raw(data))
    else:
        text = format_python(data) if args.format == "python" else format_c(data)
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(text)

    op = "decrypting" if args.decrypt else ("formatting" if args.no_xor else "encrypting")
    keyinfo = f", key {len(key)} B" if not args.no_xor else ""
    print(f"{op}: {args.infile} ({len(data)} bytes{keyinfo}) -> {args.out} [{args.format}]")
    return 0


if __name__ == "__main__":
    sys.exit(main())
