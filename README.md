# Zjednodušený FAT – ZOS 2026

Semestrální práce v C++17. Celý virtuální disk je uložený v jednom souboru.
Implementované jsou všechny základní příkazy a rozšíření `defrag` pro login `sedivyj`.
Program nemá externí knihovní závislosti.

## Sestavení a spuštění

Potřeba je překladač s podporou C++17 a `make`, například Clang nebo GCC.

```sh
make
./build/fatfs disk.img
```

Na Windows s překladačem MSVC spusťte v **Developer Command Prompt**:

```bat
build.bat
build\fatfs.exe disk.img
```

Binárku je nutné sestavit pro daný operační systém. Formát obrazu je stejný
na všech platformách. Na Windows nastavujeme standardní výstup na binární režim,
aby `cat` při přesměrování nepřeváděl LF na CRLF. Windows sestavení a větev
pro nastavení výstupu zatím nejsou ověřené spuštěním na Windows.

Program vyžaduje právě jeden argument: cestu k obrazu disku. Neexistující soubor
vytvoří až příkaz `format`. Pokud soubor není rozpoznaným obrazem tohoto systému,
program odmítá ostatní příkazy hlášením `NOT FORMATTED`; `exit` zůstává dostupný.
Existující obsah přepíše pouze explicitní `format`.

```text
format 10MB
mkdir dokument
incp README.md /dokument/readme.txt
ls /dokument
info /dokument/readme.txt
cd dokument
pwd
cp readme.txt kopie.txt
mv kopie.txt nova.txt
cat nova.txt
defrag nova.txt
info nova.txt
exit
```

Při dalším spuštění nad stejným obrazem zůstávají data zachována. Aktuální
adresář začíná vždy v `/`. Příkazy se zadávají po řádcích, bez interaktivního
promptu. Konec standardního vstupu má stejný účinek jako `exit`.

## Příkazy

Cíl operací je vždy úplná výsledná cesta včetně názvu nové položky. Existující
cíle se nepřepisují; příkaz skončí `EXIST`. `cp` a `mv` pracují se soubory.

| Příkaz | Význam |
| --- | --- |
| `cp s1 s2` | Kopie souboru uvnitř virtuálního disku. |
| `mv s1 s2` | Přesun nebo přejmenování souboru bez kopírování jeho dat. |
| `rm s1` | Smazání souboru a uvolnění celého FAT řetězce. |
| `mkdir a1` | Vytvoření adresáře. |
| `rmdir a1` | Odstranění prázdného adresáře a uvolnění jeho clusterů. |
| `ls [a1]` | Výpis `FILE: název` a `DIR: název`; implicitně aktuální adresář. |
| `cat s1` | Přesný obsah souboru, včetně binárních dat, bez přidaného konce řádku. |
| `cd a1` | Změna aktuálního adresáře. |
| `pwd` | Absolutní cesta aktuálního adresáře. |
| `info cesta` | Typ, velikost souboru a skutečná čísla clusterů z FAT. |
| `incp hostitel cíl` | Import běžného hostitelského souboru do virtuálního disku. |
| `outcp zdroj hostitel` | Export do nového hostitelského souboru. |
| `load hostitel` | Postupné vykonání příkazů z hostitelského souboru. |
| `format NMB` | Nový disk velikosti 1–600 MB; 1 MB = 1 000 000 bajtů. |
| `exit` | Ukončení programu, platí také uvnitř `load`. |
| `defrag s1` | Přesun dat souboru do souvislé řady clusterů. |

Úspěšné změnové příkazy vypisují `OK`. Výpisové příkazy vypisují přímo výsledek.
`load` vypíše výsledky jednotlivých příkazů a nakonec `OK`; chyba jednoho příkazu
nezastaví zbytek souboru. Vnořené `load` má limit 16 úrovní.

Cesty uvnitř virtuálního disku mohou být absolutní nebo relativní a podporují
`.` i `..`; nad kořenem se zůstává v kořeni. Vícenásobné `/` jsou povolené.
Průchod ověřuje každou součást cesty: `/neexist/../a` není platná zkratka k `/a`.
Soubor nemůže sloužit jako průchozí adresář, ani v cestě `soubor/..`.
`mkdir` ignoruje koncová lomítka, `mkdir a/` tedy vytvoří adresář `a`. U cílů
souborů koncové lomítko dál znamená adresář a končí chybou.
Kořen nelze odstranit. Nelze odstranit ani aktuální adresář.

Hostitelské cesty jsou relativní k pracovnímu adresáři procesu, nezávisle na
virtuálním `cd`. Parametry obsahující mezery lze uzavřít do jednoduchých nebo
dvojitých uvozovek. Uvozovky se používají na začátku parametru a nemají escape
sekvence. Nejde o systémový shell: příkazy se nikdy nespouštějí přes shell.

## Validace a chybové stavy

Kontroluje se název příkazu, počet i neprázdnost parametrů, dokončení uvozovek
a nepovolené řídicí znaky. Řádky se čtou přes `std::getline`, bez umělého limitu
délky řádku nebo celé virtuální cesty. Chybný příkaz se odmítne a zpracování
pokračuje dalším. Názvy i celá vstupní cesta se ověří před jejím průchodem.

Název používá nejvýše 8 ASCII znaků jména a nepovinnou příponu o 1–3 znacích.
Zachovává velikost písmen a rozlišuje ji při hledání. Povolené jsou písmena,
číslice a znaky `` ! # $ % & ' ( ) - @ ^ _ ` { } ~ ``. Tečka odděluje příponu.
Mezery, diakritika, více teček, prázdné jméno a prázdná přípona jsou odmítnuté.
`.` a `..` slouží jen jako součásti cest, neukládají se do adresářů.

Základní chyby odpovídají zadání: `FILE NOT FOUND`, `PATH NOT FOUND`, `EXIST`,
`NOT EMPTY`, `CANNOT CREATE FILE`. Další rozlišení: `INVALID NAME`,
`INVALID PATH`, `INVALID INPUT`, `INVALID COMMAND`, `INVALID ARGUMENTS`,
`INVALID SIZE`, `NOT ENOUGH SPACE`, `NOT ENOUGH CONTIGUOUS SPACE`, `IO ERROR`,
`CANNOT REMOVE ROOT`, `DIRECTORY IN USE`.

Chyby se šíří výjimkou `fat::Error`. Kromě textu nese kód `ErrorCode`; podle
něj `PathResolver::source` převádí chybějící část cesty zdroje na `FILE NOT FOUND`,
aniž by porovnával texty zpráv.

Před alokací se kontroluje místo pro celý soubor i případné rozšíření cílového
adresáře. Při běžné sémantické chybě nebo nedostatku místa se disk nemění.
Přejmenování souboru uvnitř stejného adresáře funguje i na plném disku.
Adresáře mohou zabírat více clusterů. Prázdné sloty se znovu používají; adresář se
během mazání jednotlivých položek nezkracuje. `rmdir` uvolní celý jeho řetězec.

Import a `load` přijímají jen běžné hostitelské soubory. Export odmítá existující
cíle. Obraz disku nelze použít jako zdroj importu či `load` ani jako cíl exportu;
kontrola zahrnuje symbolické i pevné odkazy. `format` odmítá adresáře, symbolické
odkazy a speciální soubory.

## Formát obrazu disku

Všechna celá čísla jsou explicitně serializovaná v little endian pořadí.
Do souboru se neukládají paměťové struktury překladače ani ukazatele.

Obraz se skládá z 64bajtové hlavičky, jedné FAT a datové oblasti. Velikost
clusteru je 4096 bajtů. Počet clusterů je
`floor((velikost_obrazu − 64) / (4096 + 4))`. Zbytek obrazu za posledním
clusterem se nepoužívá. Při formátování vzniká na hostitelském systému řídký
soubor, pokud to hostitelský systém podporuje; jeho logická velikost odpovídá
požadovanému počtu MB.

### Hlavička

| Offset | Délka | Obsah |
| --- | --- | --- |
| 0 | 8 | Signatura `ZOSFAT2\0`. |
| 8 | 4 | Verze formátu, hodnota 1. |
| 12 | 4 | Velikost clusteru, 4096. |
| 16 | 8 | Celková velikost obrazu v bajtech. |
| 24 | 4 | Počet clusterů. |
| 28 | 4 | První cluster kořenového adresáře, vždy 0. |
| 32 | 8 | Offset datové oblasti: `64 + 4 × počet_clusterů`. |
| 40 | 24 | Rezerva vyplněná nulami. |

### FAT a datová oblast

Každý cluster má v tabulce čtyřbajtovou položku. Hodnota `0xFFFFFFFF` znamená
volný cluster, `0xFFFFFFFE` konec řetězce a ostatní hodnoty odkazují na další
cluster. Clustery se číslují od 0. Cluster 0 vždy patří kořeni a nealokuje se
souborům. Prázdný soubor má velikost 0 a první cluster `0xFFFFFFFE`, nezabírá
tedy žádné datové clustery. Každý adresář má alespoň jeden cluster.

Adresář je řetězec clusterů s 32bajtovými položkami, 128 položek na cluster.
Prázdná položka je celá nulová. Jméno má přesně 12 bajtů: 8 pro základ, 3 pro
příponu a jeden závěrečný nulový bajt. Tečka se neukládá. Obě části se samostatně
doplňují nulami, kratší přípona tedy nezačíná ihned za kratším základem.
Například `a.txt` je `a\0\0\0\0\0\0\0txt\0` a `ABCDEFGH.XYZ` je
`ABCDEFGHXYZ\0`. Tečku při čtení doplní program.

| Offset v položce | Délka | Obsah |
| --- | --- | --- |
| 0 | 8 | Jméno doplněné nulami. |
| 8 | 3 | Přípona doplněná nulami. |
| 11 | 1 | Nulový ukončovací bajt. |
| 12 | 1 | Typ: 1 soubor, 2 adresář. |
| 13 | 3 | Nulová rezerva. |
| 16 | 4 | První cluster řetězce. |
| 20 | 8 | Velikost souboru v bajtech; u adresáře 0. |
| 28 | 4 | Nulová rezerva. |

Kořen nemá vlastní adresářovou položku. Rodičovské vztahy při vyhodnocení cest
udržuje program pomocí zásobníku adresářů.

## Defragmentace a kontrola při otevření

Login `sedivyj` spadá do skupiny s–z, proto je jediným individuálním příkazem
`defrag`. Příkazy `xcp`, `short`, `check` a `bug` nejsou součástí rozhraní.

`defrag` vyhledá dostatečně dlouhý úsek tvořený volnými clustery nebo clustery
samotného souboru. Nejprve načte obsah do paměti, takže přesun může bezpečně
překrývat původní rozsah. Data jiných souborů se nepřesouvají. U již souvislého
či prázdného souboru se nic nemění. Pokud souvislé místo není k dispozici,
operace skončí bez změny dat hlášením `NOT ENOUGH CONTIGUOUS SPACE`.

Při otevření se ověří hlavička a geometrie před alokací paměti podle údajů
z disku. Nerozpoznaný nebo zkrácený obraz se nepřipojí. Interní
`IntegrityChecker` ověří řetězce FAT, velikosti souborů, adresářové položky,
cykly, sdílené a nedosažitelné clustery. Strom prochází iterativně.
Při poškození odmítne práci s diskem a vypíše příčinu; dostupné zůstávají
`format` a `exit`. Automatická oprava poškozeného obrazu není implementovaná.

## Rozdělení odpovědností

Každá služba má vlastní hlavičku a implementaci. `types.hpp` obsahuje společné
datové typy a výjimku `Error` s kódem chyby, `command.hpp` typy příkazů a `layout.hpp` konstanty diskového formátu. Závislosti vedou od příkazů ke konkrétním operacím a úložišti:

```text
main → Shell → CommandParser
             → FileSystem → PathResolver → DirectoryStore
                          → FileStorage  → FatTable → DiskImage
                          → HostFiles
                          → IntegrityChecker (při otevření)
```

| Třída | Odpovědnost |
| --- | --- |
| `Shell` | Smyčka aplikace, vyřízení příkazů a načítání skriptů. |
| `CommandParser` | Uvozovky, validace názvů příkazů a počtu parametrů. |
| `FileSystem` | Sestavení jednotlivých operací z níže uvedených služeb. |
| `PathResolver` | Absolutní a relativní cesty, `.` a `..`, aktuální adresář. |
| `DirectoryStore` | Čtení, zápis a opakované využití adresářových slotů. |
| `EntryCodec` | Názvy 8.3, validace a serializace adresářové položky. |
| `FileStorage` | Čtení a zápis dat souboru, defragmentace. |
| `FatTable` | Alokace, procházení, propojení a uvolnění clusterů. |
| `DiskImage` | Hlavička obrazu, diskové I/O a kontrola rozsahu přístupů. |
| `BinaryCodec` | Převody celých čísel do little endian formátu. |
| `HostFiles` | Čtení a vytváření souborů na hostitelském systému. |
| `IntegrityChecker` | Vnitřní kontrola konzistence při připojení obrazu. |

Pravidla čitelnosti jsou v `AGENTS.md`: krátké metody, žádné ternární operátory,
žádná jednořádková těla podmínek či cyklů. Třídy spolupracují pomocí přímých referencí předaných v konstruktorech.

## Komentáře v kódu

Dokumentační komentáře jsou česky ve formátu Doxygen a patří pouze do `.hpp`.
Hlavičky mají blok `@file` a `@brief`. U tříd je popsaná odpovědnost,
u metod účel, význam parametrů, návratová hodnota a podstatné chyby nebo
předpoklady. Pole struktur mají komentáře `///<` s významem a jednotkami.
V `.cpp` zůstávají pouze krátké poznámky k důvodům konkrétních kroků;
dokumentace deklarací se u implementací neopakuje.

Například parametr `offset` u diskového I/O vždy znamená pozici v bajtech,
zatímco `cluster` je číslo datového bloku. U interních metod je uvedeno i to,
co už musí ověřit jejich volající.

Řádky ze standardního vstupu i skriptů čte `Shell` pomocí `std::getline`.
Podporuje LF i CRLF, prázdné řádky a poslední příkaz bez konce řádku.
Vstup nemá umělé limity délky řádku ani celé virtuální cesty. Omezený zůstává
název položky 8.3 a vnoření `load` na 16 úrovní, aby cyklický skript nevyčerpal
zásobník volání. Toto omezení vnoření je naše implementační ochrana.

## Ověření

```sh
make test
make test-sanitize  # AddressSanitizer a UndefinedBehaviorSanitizer
```

Testy potřebují Python 3.9 nebo novější. Používají dočasné adresáře. Ověřují
perzistenci, přesnou shodu binárních dat, hranice clusterů, všechny příkazy,
defragmentaci včetně překryvu rozsahů a nedostatku místa, růst adresářů,
nedostatek místa bez částečných změn, opakované využití clusterů, neplatné vstupy, práci s hostitelskými cestami a detekci poškození.
Součástí je vytvoření a opětovné otevření obrazu velikosti 600 MB.

Program průběžně ukládá změny a po úspěšných změnových příkazech vyprazdňuje
souborový stream. Garantuje zachování dat po korektním ukončení. Nemá žurnál,
transakce ani ochranu před souběžným otevřením jiným procesem; pád procesu,
výpadek napájení či fyzická chyba zápisu během změny mohou obraz poškodit.
Pokud při vytváření souboru nebo adresáře selže zápis, program se pokusí vrátit
právě přidělené clustery mezi volné, aby po chybě nezůstaly osiřelé a obraz šel
dál připojit. Ostatní změny (`rm`, `mv`, `defrag`) takový úklid nemají.
Jeden obraz proto používejte vždy pouze v jedné instanci programu.

FAT se udržuje v paměti a soubory se při kopírování, exportu a
defragmentaci načítají do paměti. Alokace hledá první volné clustery lineárně.
Jde o zjednodušený FAT určený pro zadání, nikoliv binárně kompatibilní FAT12/16/32.
