# Pravidla projektu

Semestrální práce ZOS 2026, C++17, login `sedivyj`.
Z individuálních příkazů implementujeme `defrag`.

- Třídy rozděluj podle odpovědnosti, rozhraní do `.hpp`, implementaci do `.cpp`.
- Datové struktury drž odděleně od implementací operací.
- Metody piš krátké, zpravidla do 30–35 řádků. Delší logiku rozděl pojmenovanými kroky.
- Ternární operátory jsou zakázané.
- Každá podmínka i cyklus má složené závorky a tělo na samostatných řádcích.
- Nepoužívej zhuštěné jednořádkové metody ani více příkazů na jednom řádku.
- Vol jednoduché konkrétní třídy; nepřidávej abstraktní vrstvy bez využití.
- České hlavičkové komentáře piš ve formátu Doxygen (`@brief`, `@param`, `@return`, `@throws`).
- Dokumentační hlavičkové komentáře patří pouze do `.hpp`; v `.cpp` je neduplikuj.
- Dokumentuj i soukromé metody, typy, jednotky polí a původ implementačních limitů.
- Komentáře uvnitř metod vysvětlují důvod nebo diskový formát, neopakují zřejmý kód.
- Vstup čti přes `std::getline`; nepřidávej umělé limity délky řádku či celé cesty.
- Zachovej kontroly sémantických chyb, kapacity, poškozené FAT a cyklického `load`.
- Neplatné vstupy a sémantické chyby odmítni před změnou dat.
- Zachovej existující binární formát a perzistenci.
- Změny ověř příkazem `make test`; podle potřeby také ASan a UBSan.

Cílem je krátký a čitelný projekt přibližně kolem 2000 řádků, ne přesný počet
řádků ani zkracování na úkor srozumitelnosti.
