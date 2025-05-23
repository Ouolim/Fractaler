# Project specification
Můj zápočtový program bude grafická aplikace na vykreslování fraktálů

Zásadní featury:
- Aplikace bude generovat Mandelbrotovu množinu do okna velikosti zvolené uživatelem. 
Pixely které patří do množíny obarví černě, ostatní na základě toho, jak dlouho trvalo než absolutní hodnota 
posloupnosti v pixelu překročila 2.
- Vykreslování bude probíhat přes knihovnu SDL.
- Umožnit uživateli se posouvat po fraktálu pomocí klávesnice - +,-,<,>,^,v
- Ven z api bude vystrčená funkce která vygeneruje daný snímek fraktálu jako obrázek do souboru
- V mezičase si bude program paralelně předpočítávat, kam se může uživatel pohnout aby se následující snímek předgeneroval a uživatel nemusel čekat.

Nice to have:
- Umožnit jednoduchý výběr mezi různými způsoby obarvování fraktálu
- Umožnit jednoduchý výběr mezi Mandelbrotovou množinou a Juliovými množinami (s výběrem konstanty)
