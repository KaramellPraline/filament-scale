# Tag-Format "CFS1" (provisorisch)

**Achtung:** Das echte Creality-CFS-Format ist nicht verifiziert (Recherche-Stand:
[TAG_FORMAT_RESEARCH.md](TAG_FORMAT_RESEARCH.md)). Die Waage schreibt und liest deshalb ein
eigenes, einfaches Layout auf MIFARE-Classic-1K-Tags. Original-Creality-Tags werden gelesen
und als Hex-Dump angezeigt (Filament-Typ `unknown`), aber nicht interpretiert.

Sobald das Original-Format bekannt ist: `isCrealityCfsFormat()`/`parseCrealityCfs()` in
`src/CrealityCfsParser.cpp` erweitern, Layout dort an einer Stelle ändern.

## Layout (Sektor 1, Block 4–6, je 16 Byte)

| Block | Offset | Inhalt |
|---|---|---|
| 4 | 0–3 | Magic `CFS1` |
| 4 | 4–15 | Filament-Typ, ASCII, mit 0 aufgefüllt |
| 5 | 0–2 | Farbe RGB |
| 5 | 3–4 | Leergewicht der Spule in g (uint16, big endian) |
| 5 | 5–15 | reserviert (0) |
| 6 | 0–15 | Hersteller, ASCII, mit 0 aufgefüllt |

## Schutz

- Block 0 (Hersteller) und alle Sector-Trailer (Keys/Access Bits) werden nie beschrieben.
- Authentifizierung mit Key A, probiert werden `FFFFFFFFFFFF`, `D3F7D3F7D3F7`, `000000000000`, `A0A1A2A3A4A5`.
- Tags mit anderem Key werden nicht beschrieben.
