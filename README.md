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
| `secret_key.example.h` | Publik testnyckel (32 × `0x42`) för lärar-/demonbygget                    |
| `calc-thread64*.bin`| Calculator-payload, rå + testkrypterad variant (se lärarsektionen)          |
| `.gitignore`        | Nyckelfilen, binärer, payload-artefakter                                     |

Payload-filer (`*.bin`, `*.inc`) ligger i `.gitignore` — den privata nyckelkrypterade
datan delas aldrig via repot. Undantag: calculator-filerna i lärarsektionen är
medvetet publika (rå payload + testkrypterad variant + publik testnyckel).

## Teacher demo: calculator payload (public test key)

För att testa att loadern fungerar **utan att den hemliga nyckeln delas** finns
ett separat testpaket baserat på en klassisk calculator-payload (Windows x64):

| Fil                                | Vad den är                                                        |
|------------------------------------|-------------------------------------------------------------------|
| `secret_key.example.h`             | **Publik** nyckel: 32 × `0x42`, inte hemlig                       |
| `calc-thread64.bin`                | Calculator-payload rå (startar Kalkylatorn, Windows x64)          |
| `calc-thread64_test_encrypted.bin` | Calculator-payload XOR-krypterad med testnyckeln                  |
| `whisperloader_testkey.exe`        | Loadern byggd med testnyckeln (förbyggd för snabbtest) — lokalt   |

`whisperloader_testkey.exe` exekverar **endast** payloads krypterade med
testnyckeln (32 × `0x42`) — det går inte att använda den mot payloads byggda
med den privata nyckeln, och vice versa.

Så testar du (Windows x64):

```bat
whisperloader_testkey.exe calc-thread64_test_encrypted.bin calc_decrypted.bin
fc /b calc-thread64.bin calc_decrypted.bin

:: Kör payloaden (öppnar Kalkylatorn):
whisperloader_testkey.exe calc-thread64_test_encrypted.bin out.bin -run
```

Förväntat: `fc` visar identiska filer (dekrypteringen var korrekt), och `-run`
startar Kalkylatorn via shellcode-tråden. Testa gärna även en **felaktig**
payload (byggd med en annan nyckel): dekrypteringen ger då slumpdata och
processen förväntas krascha eller göra inget — det bevisar att nyckeln är
den enda vägen till payloaden.

Vill du bygga själv i stället för att använda den förbyggda exe:n (bygger med
**testnyckeln**, inte din privata):

```sh
cp secret_key.example.h secret_key.h     # ger dig byggbar testnyckel
x86_64-w64-mingw32-gcc -Wall -Wextra -o whisperloader_testkey.exe whisperloader.cpp
```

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

## Om XOR-kärnan

Kärnan är en loop med modulo-nyckelwrap och därmed längdoblivant:

```c
data[i] ^= key[i % key_len];  // nyckeln börjar om från början när den tar slut
```

XOR är självinverterande: samma operation krypterar och dekrypterar; två pass
med samma nyckel ger originaldatan.
