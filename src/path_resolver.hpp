/**
 * @file path_resolver.hpp
 * @brief Průchod virtuálními cestami a evidence pracovního adresáře.
 */

#pragma once

#include "directory_store.hpp"

namespace fat {

/**
 * @brief Vyhodnocování virtuálních cest a správa aktuálního adresáře.
 * @details Průchod kontroluje každou součást cesty a udržuje předky pro význam dvou teček.
 */
class PathResolver {
public:
    /**
     * @brief Naváže vyhodnocování cest na společné adresářové úložiště.
     * @param directories Služba s delší životností než tento resolver.
     */
    explicit PathResolver(DirectoryStore& directories);

    /**
     * @brief Vyhodnotí existující absolutní nebo relativní virtuální cestu.
     * @param path Cesta uvnitř obrazu, může obsahovat `.` a `..`.
     * @return Nalezená položka bez omezení na soubor či adresář.
     * @throws Error Při neplatné cestě, chybějící části nebo poškozeném adresáři.
     */
    Located resolve(const std::string& path);

    /**
     * @brief Vyhodnotí existující zdroj příkazu, kterým může být soubor i adresář.
     * @param path Absolutní nebo relativní virtuální cesta.
     * @return Nalezená položka bez omezení na soubor či adresář.
     * @throws Error S hlášením FILE NOT FOUND, pokud chybí kterákoliv část cesty;
     *         ostatní chyby, například neplatný název, předá beze změny.
     */
    Located source(const std::string& path);

    /**
     * @brief Vyhodnotí cestu a vyžaduje, aby poslední položka byla soubor.
     * @param path Absolutní nebo relativní virtuální cesta.
     * @return Nalezený soubor s pozicí adresářové položky.
     * @throws Error S hlášením FILE NOT FOUND pro chybějící zdroj nebo adresář místo souboru.
     */
    Located file(const std::string& path);

    /**
     * @brief Vyhodnotí cestu a vyžaduje adresář jako její výsledek.
     * @param path Absolutní nebo relativní virtuální cesta.
     * @return Nalezený adresář včetně kořene.
     * @throws Error Při chybějící cestě nebo souboru místo adresáře.
     */
    Located directory(const std::string& path);

    /**
     * @brief Najde rodičovský adresář posledního jména v cestě.
     * @param path Cesta s již ověřenou syntaxí, jejíž poslední část je jméno položky.
     * @return Aktuální adresář pro samotné jméno, jinak adresář před posledním lomítkem.
     * @throws Error Pokud rodič neexistuje nebo není adresářem.
     */
    Located parent(const std::string& path);

    /**
     * @brief Ověří úplnou cílovou cestu před vytvářením nebo přesunem položky.
     * @param path Virtuální cesta včetně nového názvu.
     * @return Existující rodič a platné, dosud nepoužité jméno.
     * @throws Error Při neplatné cestě, chybějícím rodiči nebo existujícím cíli.
     */
    Destination destination(const std::string& path);

    /**
     * @brief Odstraní koncová lomítka, aby `a/` označovalo stejný nový adresář jako `a`.
     * @param path Cesta zadaná uživatelem.
     * @return Cesta bez koncových lomítek; samotný kořen zůstane jako `/`.
     * @note Používá jen mkdir; u souborů koncové lomítko dál znamená chybu cesty.
     */
    static std::string withoutTrailingSlashes(const std::string& path);

    /**
     * @brief Ověří nový adresář a až poté nahradí pracovní cestu v paměti.
     * @param path Absolutní nebo relativní cesta do existujícího adresáře.
     * @throws Error Pokud cesta neexistuje nebo končí souborem.
     */
    void changeDirectory(const std::string& path);

    /**
     * @brief Nastaví pracovní adresář na kořen vyprázdněním seznamu jeho částí.
     */
    void reset();

    /**
     * @brief Složí absolutní pracovní cestu z jmen uložených v paměti.
     * @return Lomítko pro kořen, jinak cesta začínající lomítkem.
     */
    std::string currentPath() const;

    /**
     * @brief Zjistí, zda adresář patří do aktuálně používané cesty.
     * @param entry Kontrolovaný adresář s vlastním prvním clusterem.
     * @return true pro aktuální adresář nebo kteréhokoliv jeho předka.
     * @throws Error Pokud uloženou pracovní cestu nelze znovu projít.
     */
    bool isCurrentAncestor(const Entry& entry);

private:
    DirectoryStore& directories_;       ///< Nevlastněné adresářové úložiště pro hledání potomků.
    std::vector<std::string> current_;  ///< Jména předků od kořene, bez samotného lomítka kořene.

    /**
     * @brief Rozdělí cestu a ověří všechny názvy před prvním diskovým hledáním.
     * @param path Neprázdná virtuální cesta bez umělého omezení délky.
     * @return Neprázdné části mezi lomítky, včetně zvláštních částí `.` a `..`.
     * @throws Error Při prázdné cestě, nulovém bajtu nebo neplatném názvu.
     */
    static std::vector<std::string> components(const std::string& path);

    /**
     * @brief Projde cestu a průběžně udržuje zásobník nalezených předků.
     * @param path Cesta; počáteční lomítko určuje start v kořeni.
     * @return Zásobník od kořene až po nalezenou položku.
     * @throws Error Při chybě cesty; přes soubor nelze pokračovat ani pomocí `..`.
     */
    std::vector<Located> resolveStack(const std::string& path);

    /**
     * @brief Znovu dohledá položky aktuální cesty od kořene podle uložených jmen.
     * @return Zásobník aktuálního adresáře a všech jeho předků.
     * @throws Error Pokud některý uložený adresář již nelze načíst.
     */
    std::vector<Located> currentStack();

    /**
     * @brief Vyhodnotí jednu část cesty nad zásobníkem předků.
     * @param[in,out] stack Dosud vyhodnocená cesta, vždy alespoň s kořenem.
     * @param component Ověřený název, tečka nebo dvě tečky.
     * @throws Error Pokud poslední položka není adresář nebo potomek neexistuje.
     * @note Dvě tečky v kořeni ponechají zásobník beze změny.
     */
    void step(std::vector<Located>& stack, const std::string& component);
};

} // namespace fat
