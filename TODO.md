# TODO — whisperloader

## Kvar att göra

- [ ] **Skicka lärarpaketet** — mejla `whisperloader_testkey.zip` + `calc-thread64_test_encrypted.bin` + `calc-thread64.bin` + `secret_key.example.h` + instruktionstexten; bekräfta att lärarens `fc`-jämförelse och Kalkylator-test går igenom
- [ ] **Nyckelrotation vid misstanke** — rutin: generera ny 32-byte-nyckel, uppdatera `secret_key.h`, omkryptera alla payloads (`format_payload.py`), ombygg exe; dokumentera i README när den sätter spår
- [ ] **msgbox64-payload som andra testfall** — `msgbox64.bin` ligger lokalt men saknar testkrypterad variant; lägg till om ett andra demo behövs
- [ ] **CI på GitHub** — kör `test_xor.c` + encrypt-runturt på varje push (GitHub Actions, ubuntu + mingw); skyddar mot att kärntest bryts tyst
- [ ] **Payloadtest på riktig Windows** — exe-kedjan är verifierad under wine men calc/msgbox64 kräver genuint Windows: kör `whisperloader.exe calc-thread64.bin_encrypted.bin out.bin -run` på riktig Windows-maskin och förvänta Kalkylator + msgbox popup

## Klart (referens)

- [x] XOR-kärna: enkelbyte 0x42, flerbyte `%`-wrap, självinvertering — `ALL PASS`
- [x] `encrypt.py` (rb → xor → wb) och `format_payload.py` (--in/--out/--key/--key-hex/--format/--no-xor/--decrypt)
- [x] Hemlig nyckel i gitignore'd `secret_key.h`, C + Python delar samma fil
- [x] `whisperloader.cpp`: decrypt-only default, `-run` på Windows, felhantering i toolbox-stil
- [x] Publikt repo, nyckelfri; `calc-thread64`-lärarpaket med publik testnyckel 32×`0x42`
- [x] `whisperloader_testkey.zip` för mejlutskick (exe b2sum-prefix `eb1219a48a3f4c1e`)
- [x] **Payloadtest under wine (2026-12-28)** — kört `whisperloader.exe` mot känd XOR-kryptad fil under wine (Kron4ek 12.0-rc2); verifierat att decrypt-kedjan (`fopen` → läs → XOR → skriv) ger byte-exakt utdata, och att exe-kedjan (`VirtualAlloc` → `memcpy` → `VirtualProtect` PAGE_EXECUTE_READ → `CreateThread` → `WaitForSingleObject`) startar tråd och kör bar payload (ret = `0xC3`) felfritt via `Whisperloader.exe` (privat nyckel). Detaljer i `README.md` (sektionen "Wine-test")
