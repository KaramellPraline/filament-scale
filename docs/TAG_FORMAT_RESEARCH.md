# Creality CFS NFC Protocol Research

## Übersicht

Das Creality CFS (Color Filament System) verwendet NFC-Tags zur Identifikation von Filamentspulen. Dieses Dokument sammelt Informationen über das Protokoll und Datenformat.

## Bekannte Informationen

### Tag-Typen
- **MIFARE Classic 1K**: 1024 Bytes, 16 Sektoren à 4 Blöcke
- **NTAG213/215/216**: Verschiedene Größen, NDEF-fähig

### Creality CFS Struktur (zu verifizieren)

Basierend auf Community-Research:

```
Sector 0 (Block 0-3):
  Block 0: Manufacturer Block (typisch)
  Block 1: Tag Type / Format Version
  Block 2: Filament Type (ASCII)
  Block 3: Key A (Authentifizierung)

Sector 1-15:
  Verschiedene Blöcke mit Filament-Informationen
  - Farbe (RGB oder Hex)
  - Material-Typ
  - Hersteller
  - Chargen-Nummer
  - Gewicht
```

## Bekannte Formate aus der Community

### Format 1: Simple ASCII
```
Offset 0x00: "CFS" (3 Bytes)
Offset 0x03: Filament Type (null-terminated)
Offset 0x10: Color (3 Bytes RGB)
Offset 0x20: Vendor (null-terminated)
```

### Format 2: Binary Structure
```
Offset 0x00: Magic (2 Bytes) - z.B. 0xC5, 0xF5
Offset 0x02: Format Version (1 Byte)
Offset 0x03: Tag Type (1 Byte)
Offset 0x04: Filament Type ID (2 Bytes)
Offset 0x06: Color RGB (3 Bytes)
Offset 0x09: Spool Weight (2 Bytes, uint16)
Offset 0x0B: Vendor ID (2 Bytes)
Offset 0x0D: Batch/Serial (8 Bytes)
```

## Authentifizierung

Creality verwendet möglicherweise:
- **Standard Key**: 0xFFFFFFFFFFFF (alle FF)
- **Mad Key**: 0xD3F7D3F7D3F7
- **Custom Key**: Pro Sektor unterschiedlich

## Research-Quellen

### GitHub Repositories
- [creality-cfs-nfc](https://github.com/search?q=creality+cfs+nfc)
- [nfc-filament-tracker](https://github.com/search?q=nfc+filament)
- [openbmmf](https://github.com/user/repo) - Open Source Alternative

### Foren & Diskussionen
- Creality Official Forum
- 3D Printing StackExchange
- Reddit r/3Dprinting

## Zu testende Tags

1. **Original Creality Tags**: Von gekauften Spulen
2. **Generic NTAG215**: Zum Schreiben testen
3. **MIFARE Classic 1K**: Kompatibilität prüfen

## Reverse Engineering Ansatz

1. **Tag auslesen** mit PN532/RC522
2. **Raw-Dump** aller Sektoren/Blöcke
3. **Vergleich** mehrerer Tags
4. **Muster erkennen**:
   - Wo sind Strings? (Filament-Typ, Vendor)
   - Wo sind Binärwerte? (Gewicht, IDs)
   - Wo sind Farben? (RGB, Hex)
5. **Dokumentieren** und Parser schreiben

## Web-Tool Features (geplant)

### Tag Writer
- Tag lesen und dumpen
- Strukturiertes Editieren
- Auf Tag schreiben
- Validierung

### Tag Database
- Bekannte Tags speichern
- Import/Export
- Suche nach Typ/Farbe

### Parser Test
- Raw-Daten analysieren
- Format erkennen
- Felder extrahieren

## Nächste Schritte

1. Community nach offiziellen Specs fragen
2. Eigene Tags analysieren
3. Parser implementieren
4. Web-Dashboard erstellen
5. Dokumentation vervollständigen

## Referenzen

- [NFC Forum Specs](https://nfc-forum.org/)
- [MIFARE Classic Documentation](https://www.nxp.com/docs/en/data-sheet/MF1S50YYX_V1.pdf)
- [NTAG21x Datasheet](https://www.nxp.com/docs/en/data-sheet/NTAG213_215_216.pdf)
