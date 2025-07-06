- [specifikace](specification.md).
- [programátorská dokumentace](programmer_docs.md)

# Uživatelská dokumentace
## Instalace
Repozitář je nutné naklonovat se submoduly

```
git clone --recurse-submodules
```

Kompilace a spuštění přes CMake-aware IDE nebo v terminálu
```
cd project/
cmake .. .
cmake --build .
./Fractaler
```

## SW požadavky
**Operační systém:**
- Linux , Windows 10+.
- Musí podporovat SDL3 a vícevláknové programy.

**Kompilátor:**
- Kompilátor s podporou C++17 (nebo novější)

**Knihovny:**
- SDL3 - přibalena jako submodul

## HW požadavky
- **RAM** alespoň 2 GB


## Ovládání
Při spuštění programu se objeví Mandelbrotova množina ve výchozí poloze.
![Takto bude aplikace vypadat po spuštění](example_run.bmp)

Pohyb:
- W, S - posun fraktálu nahoru/dolů
- A, D - posun fraktálu doleva/doprava
- J - přiblížení do fraktálu
- K - oddálení fraktálu

Ostatní:
- P - uložení aktuálně zobrazeného fraktálu do souboru output.bmp do místa, odkud byl program spuštěn.Uložený 
soubor bude přepsán při každém dalším uložení. 
- R – náhodně změní barevné schéma (lze opakovaně).