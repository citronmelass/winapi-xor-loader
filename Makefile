# whisperloader build/test commands (see README for details)
# Windows build requires the gitignored secret_key.h and mingw-w64:
#   make windows               whisperloader.exe (private key)
#   make whisperloader_testkey.exe  test build with public 32x0x42 key (copy secret_key.example.h first)
#   make posix         wl_posix (decrypt-only, placeholder key)
#   make test          portable XOR core tests (gcc)
#   make payload       raw.bin + raw.bin_encrypted.bin + roundtrip verify
#   make clean         remove build artifacts

CC       ?= gcc
MINGW    ?= x86_64-w64-mingw32-gcc
CFLAGS   ?= -Wall -Wextra

CHECK = $(shell which $(MINGW) >/dev/null 2>&1 && echo yes)

.PHONY: all windows posix test payload clean

all: test posix

windows:
ifndef CHECK
	@echo "mingw not found: install mingw-w64 or set MINGW=…"
	@exit 1
endif
	@test -f secret_key.h || (echo "secret_key.h missing - create it from your private copy" && exit 1)
	$(MINGW) $(CFLAGS) -o whisperloader.exe whisperloader.cpp

posix:
	$(CC) $(CFLAGS) -o wl_posix whisperloader.cpp

test:
	$(CC) $(CFLAGS) -o test_xor test_xor.c && ./test_xor

payload:
	python3 encrypt.py
	python3 format_payload.py --in raw.bin_encrypted.bin --out raw_dec.bin --format raw --decrypt
	python3 encrypt.py verify raw.bin raw_dec.bin

clean:
	rm -f test_xor wl_posix *.o
