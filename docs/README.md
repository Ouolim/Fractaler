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
mkdir build
cmake ..
cmake --build .
./Fractaler
```
## Závislosti
- knihovna SDL3, která je přibalena jako submodul a při kompilaci by se měla zalinkovat
- cmake

## Ovládání
Při spuštění programu se objeví Mandelbrotova množina ve výchozí poloze.
![Takto bude aplikace vypadat po spuštění](example_run.bmp)

Pohyb:
- W, S - posun fraktálu nahoru/dolů
- A, D - posun fraktálu doleva/doprava
- J - přiblížení do fraktálu
- K - oddálení fraktálu

Ostatní:
- P - uložení aktuálně zobrazeného fraktálu do souboru output.bmp do místa, odkud byl program spuštěn.Uložený soubor bude přepsán při každém dalším uložení. 
- R – náhodně změní barevné schéma (lze opakovaně).