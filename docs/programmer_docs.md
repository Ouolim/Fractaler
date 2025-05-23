# Programátorská dokumentace

Tento software zobrazuje Mandelbrotovu množinu, umožňuje uživateli se po ní pohybovat a přibližovat/oddalovat. 
Zároveň si udržuje přepočítané okolí zobrazované části fraktálu + několik kopií různého přiblížení a v mezičase si
tyto části předpočítává, aby uživatel nemusel při pohybu čekat

## Mandelbrotova množina
Mandelbrotova množina je množina komplexních čísel, jejichž rekurentní posloupnost ```z_n = z_n-1**2 + c```, kde c je
dané komplexní číslo nediveguje. Program toto zjišťuje postupným počítáním této posloupnosti. Je dokázané, že kdykoli
je člen |z_n| >= 2, tak posloupnost diverguje. Poznat, zda číslo nediverguje nelze, proto program zkusí posloupnost
iterovat do nějakého předem definovaného počtu a poté prohlásí, že bod do množiny patří. 

Body patřící do množiny jsou obarveny černě, ostatní na základě toho, jak dlouho jim trvalo než jejich posloupnost
překročila 2.

## Úrovně datového zapouzdření
Na nejnižší úrovni jsou pixely. Každý pixel odpovídá nějakému komplexnímu číslo, které je iterováno funkcí *escape_iteration*
v *src/worker.cpp*. Tato funkce počítá počet iterací, než se daná posloupnost překročí. 

Skupina pixelů jsou reprezentovány horním rohem čtverců velikosti *jobsize*. Toto je struktura Job, ke které je
přibalena škála - to je velikost jednoho pixelu v komplexní rovině. Každé instanci této struktury je workerem spočítán
payload. To je čtverec výsledků iterační funkce pro dané pixely. Kvůli nepřesnosti floatů (y - x + x \= f) jsou body
reprezentovány jako násobky škály, tedy je převod na komplexní číslo prováděn až při výpočtu. Díky tomu jsou souřadnice
bodů zároveň souřadnicemi bodů na zobrazované obrazovce. 

Joby jsou to, co počítají workeři. Nespočítané jsou uložené v *job_queue* a spočítané společně s payloadem
jsou umístěny do *result_queue* k pozdějšímu zpracování.

Nad skupinou jobů se stejnou škálou je umístěna třída FrameContainer. 

### FrameContainer
FrameContainer v sobě obsahuje rozšířenou obrazovku. Ve vectoru frame_buffer jsou umístěny payloady. Frame container 
má na starost zpracovávání, uchovávání a vracení výsledků k vykreslení. Při posunutí obrazovky uživatelem je potřeba
posunout i uložené výsledky. To je ale zbytečné. Výsledky se reálně nepohybují, FrameContainer si pamatuje dané posunutí
a chová se jako pole které má spojený začátek a konec a to v obou směrech - jak ve vertikálním tak horizontálním.

Také si pamatuje, které části jsou spočítané a když přijde dotaz na nespočítanou oblast - vrátí samé 0. 
Při posunutí vznikne jeden sloupec/řádek, který je už moc daleko a tedy jeho data přestanou být validní. Nahradí
se daty nového sloupce/řádku ve směru posunutí. Příkad: O reprezentují zobrazovanou obrazovku, X neaktivní sloupec, který
je efektivně nový nejpravější. Jeho fyzická pozice v paměti ale zůstává stejná.
```
|________|           |X_______|
|___OO___|   -->     |X___OO__|
|___OO___|   -->     |X___OO__|
|________|           |X_______|
```

FrameContainerů je několik, odpovídají přibližovacím vrstvám. Jsou uloženy v poli *layers*, které je také cyklické.
Při přiblížení dojde na posunutí aktivní vrstvy. Jeden Container vypadne z rozsahu - je nahrazen novým ve směru posunutí.
 
## Worker vlákna
Vlákna počítající joby jednodušše vezmou práci z fronty, spočítají ji a zapíšou výsledek do fronty výsledků. Pokud 
není žádná práce k dispozici, uloží se ke spánku a čekají na vzbuzení přes *job_cv*. Při interakci s frontou ji zamknou,
aby nedocházelo k race-conditions.

## 