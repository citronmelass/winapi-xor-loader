# TODO — whisperloader

## Kvar att göra

- [ ] **Riktig payloadtest på Windows** — kör `whisperloader.exe` (privat nyckel) mot `shellcode.bin_encrypted.bin` med `-run`; verifiera exec-kedjan (`VirtualAlloc` → RX → `CreateThread`) som hittills bara är verifierad via calc-testexe på Linux-sidan
- [ ] **Skicka lärarpaketet** — mejla `whisperloader_testkey.zip` + `calc-thread64_test_encrypted.bin` + `calc-thread64.bin` + `secret_key.example.h` + instruktionstexten; bekräfta att lärarens `fc`-jämförelse och Kalkylator-test går igenom
- [ ] **Nyckelrotation vid misstanke** — rutin: generera ny 32-byte-nyckel, uppdatera `secret_key.h`, omkryptera alla payloads (`format_payload.py`), ombygg exe; dokumentera i README när den sätter spår
- [ ] **msgbox64-payload som andra testfall** — `msgbox64.bin` ligger lokalt men saknar testkrypterad variant; lägg till om ett andra demo behövs
- [ ] **Byggscript** — samla mingw/POSIX/testkommandon i `Makefile` eller `build.sh` i stället för README-codelines (smidigare för återskapande)
- [ ] **CI på GitHub** — kör `test_xor.c` + encrypt-runturt på varje push (GitHub Actions, ubuntu + mingw); skyddar mot att kärntest bryts tyst
- [ ] **`.gitattributes`** — markera `*.bin` som binära så diffs inte försöker visa dem som text
- [ ] **Licensfil** — repot har ingen LICENSE; lägg MIT/BSD om det ska spridas
- [ ] **Restapi/xorcrypt** — ligger orörda utanför repot (`/home/anna/projects`); `restapi.py` har fällor (`import request`, `typcode.com`, `endpoint = input`, `create-user()`) — fix eller radera vid tillfälle

## Klart (referens)

- [x] XOR-kärna: enkelbyte 0x42, flerbyte modulo-wrap, självinvertering — `ALL PASS`
- [x] `encrypt.py` (rb → xor → wb) och `format_payload.py` (--in/--out/--key/--key-hex/--format/--no-xor/--decrypt)
- [x] Hemlig nyckel i gitignore'd `secret_key.h`, C + Python delar samma fil
- [x] `whisperloader.cpp`: decrypt-only default, `-run` på Windows, felhantering i toolbox-stil
- [x] Publikt repo, nyckelfri; `calc-thread64`-lärarpaket med publik testnyckel 32×`0x42`
- [x] `whisperloader_testkey.zip` för mejlutskick (exe b2sum-prefix `eb1219a48a3f4c1e`)
