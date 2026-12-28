# whisperloader

Undervisnings- och CTF-projekt: en liten Windows-payload-loader i C (WinAPI) som
dekrypterar en XOR-krypterad fil och — på direkta kommandot — exekverar byten i
minnet, plus Python-verktyg som krypterar och formatterar payload-bytes.

> **Varning:** `-run`-läget kör godtyckliga bytes som maskinkod i en tråd. Använd
> verktyget endast mot payloads du själv skapat eller medvetet analyserar
> (CTF-uppgifter, egen forskning). Kör aldrig okända binärer.

## Filöversikt

| Fil                 | Beskrivning                                                                 |
|---------------------|-----------------------------------------------------------------------------|
| `whisperloader.cpp` | Loadern: läs fil → XOR-dekryptera → skriv fil; `-run` exekverar i minnet   |
| `toolbox.cpp`       | Självständigt krypteringsverktyg (fil + nyckel → `_encrypted.bin`), referens |
| `loader.cpp`        | Ursprunglig loader (referens, hårdkodad nyckel)                             |
| `encrypt.py`        | Skapar dummy-payload `raw.bin` (slumpade bytes), XOR-referens + `verify`    |
| `format_payload.py` | Formatterar bytes till raw / Python-literal / C-array                       |
| `test_xor.c`        | Portabla enhetstester för XOR-kärnan (inget WinAPI)                         |
| `.gitignore`        | Nyckelfilen, binärer, payload-artefakter                                     |

Payload-filer (`*.bin`, `*.inc`) ligger i `.gitignore` — de delas aldrig via repot.

## Nyckelhantering (privat)

XOR-nyckeln (32 slumpade bytes, CSPRNG) lever **utanför repot** i en gitignore'ad fil:

```c
// secret_key.h — kompromissa aldrig, lagra en privat kopia säkert
#ifndef SECRET_KEY_H
#define SECRET_KEY_H
static const unsigned char SECRET_KEY[] = {0xXX, 0xXX, ...}; // 32 bytes
#endif
```

- `whisperloader.cpp` inkluderar filen i Windows-bygget.
- `encrypt.py` läser in nyckeln från filen: saknas den avbryter skriptet med ett tydligt fel.
- `test_xor.c` använder enbart **offentliga** testnycklar — den hemliga nyckeln ska
  aldrig behövas i testkoden.
- På en ny maskin: återskapa `secret_key.h` från din privata kopia. Kodescope till
  POSIX-bygget har en nollfylld platshållarnyckel (enbart för strukturen, ej riktig
  dekryptering).

Säkerhetsläget bygger på att repot är publikt utan nyckeln i koden — se till att
generera en egen nyckel och skriv in den i `secret_key.h` innan verktyget används.

## Bygga

Alla kommandon finns i `Makefile`: `make windows` (mingw, privat nyckel),
`make test` (XOR-kärnan), `make posix`, `make payload`, `make clean`.

Cross-kompilering (mingw-w64):

```sh
x86_64-w64-mingw32-gcc -Wall -Wextra -o whisperloader.exe whisperloader.cpp
```

POSIX-bygge (dekryptering + fil-I/O; `-run` stöds ej på plattformen):

```sh
gcc -Wall -Wextra -o wl_posix whisperloader.cpp
```

XOR-kärnans test på valfri plattform:

```sh
gcc -Wall -Wextra -o test_xor test_xor.c && ./test_xor
```

## Användning

Loader:

```sh
# Dekryptera till fil (säkert för verifiering):
whisperloader.exe payload_encrypted.bin output.bin
# Dekryptera + exekvera i minnet (Windows):
whisperloader.exe payload_encrypted.bin out.bin -run
```

`encrypt.py`:

```sh
python3 encrypt.py                      # raw.bin -> raw.bin_encrypted.bin (slumpade bytes)
python3 encrypt.py verify a.bin b.bin   # byte-jämförelse
```

`format_payload.py`:

```sh
python3 format_payload.py --in raw.bin --out buf.h --format c               # C-array
python3 format_payload.py --in raw.bin --out buf.py --format python         # b"..."
python3 format_payload.py --in raw.bin --out buf.bin --format raw           # råa bytes
```

Flaggor: `--in`, `--out`, `--format raw|python|c`, `--key <text>`, `--key-hex <hex>`,
`--no-xor` (hoppa över XOR), `--decrypt` (meddelanderiktning; XOR är symmetrisk,
bytena identiska). `--key` och `--key-hex` kan inte kombineras; utelämnas båda
används nyckeln i `secret_key.h`.

## Tester

Färdiga verifieringar:

- `test_xor.c`: enkelbyte 0x42, flerbyte `%`-wrap, dubbel-XOR-självinvertering,
  ASCII-strängnyckel — `ALL PASS`.
- `encrypt.py` + `format_payload.py`: rundtursbevis
  `raw → raw_encrypted → decrypt → raw`, byte för byte.

```sh
gcc -Wall -Wextra -o test_xor test_xor.c && ./test_xor
python3 encrypt.py && python3 format_payload.py --in raw.bin_encrypted.bin --out raw_dec.bin --format raw --decrypt && python3 encrypt.py verify raw.bin raw_dec.bin
```

## Wine-test

Kron4ek wine 12.0-rc2 (portabel build) kan användas för att testa exe-kedjan utan
riktig Windows:

```sh
export WINEPREFIX=~/winprefix WINEDEBUG=-all PATH=~/wine-12.0-rc2-amd64/bin:$PATH
wine whisperloader.exe payload_encrypted.bin out.bin          # decrypt-kedjan byte-exakt
wine whisperloader.exe payload_encrypted.bin out.bin -run     # exekverar tråd (VirtualAlloc→RX→CreateThread)
```

Verifierat 2026-12-28: decrypt-kedjan återger byte-exakt payload, och `-run`
startar tråd som kör bar payload (`0xC3`-ret) felfritt. Shellcodes som
anropar `WinExec`/`MessageBoxA` kraschar däremot under wine (API-begränsning,
inte loader-fel) — kör dem på riktig Windows.

## Om XOR-kärnan

Kärnan är en loop med modulo-nyckelwrap och därmed längdoblivant:

```c
data[i] ^= key[i % key_len];  // nyckeln börjar om från början när den tar slut
```

XOR är självinverterande: samma operation krypterar och dekrypterar; två pass
med samma nyckel ger originaldatan.
