/**
 * @file types.hpp
 * @brief Společné paměťové popisy položek a doménová výjimka.
 */

#pragma once

#include "layout.hpp"

#include <stdexcept>
#include <string>

namespace fat {

/**
 * @brief Druh chyby, podle kterého může vyšší vrstva změnit výsledné hlášení.
 * @details Rozhoduje se podle kódu, text zprávy slouží pouze pro výpis uživateli.
 */
enum class ErrorCode {
    General,       ///< Chyba, kterou volající jen předá k výpisu.
    PathNotFound,  ///< Část virtuální nebo hostitelské cesty neexistuje či není adresářem.
};

/**
 * @brief Sémantická nebo disková chyba přenášená k obsluze jednoho příkazu.
 * @details Zprávu přebírá konstruktor std::runtime_error a Shell ji vypisuje uživateli.
 */
class Error : public std::runtime_error {
public:
    /**
     * @brief Vytvoří chybu se zprávou pro uživatele a kódem pro rozhodování programu.
     * @param message Text, který Shell vypíše jako výsledek příkazu.
     * @param code Druh chyby; výchozí General nevyžaduje zvláštní obsluhu.
     */
    explicit Error(const std::string& message, ErrorCode code = ErrorCode::General);

    /**
     * @brief Vrátí druh chyby určený při jejím vzniku.
     * @return Kód, podle kterého lze chybu přeložit bez porovnávání textu.
     */
    ErrorCode code() const;

private:
    ErrorCode code_;  ///< Druh chyby nezávislý na textu zprávy.
};

/**
 * @brief Paměťový popis souboru nebo adresáře, nikoliv jeho disková reprezentace.
 * @details Na disk jej převádí EntryCodec; std::string ani výplně struktury se nezapisují.
 */
struct Entry {
    std::string name;             ///< Název včetně případné tečky a přípony.
    bool directory = false;       ///< Rozlišení souboru a adresáře.
    uint32_t first = endOfChain;  ///< První cluster; endOfChain pro prázdný soubor.
    uint64_t size = 0;            ///< Délka souboru v bajtech, u adresáře vždy nula.
};

/**
 * @brief Nalezená položka společně s místem, kde lze změnit její metadata.
 */
struct Located {
    Entry entry;          ///< Načtený popis položky.
    uint64_t offset = 0;  ///< Bajtová pozice slotu; nula označuje kořen bez slotu.
};

/**
 * @brief Ověřený rodič a dosud neobsazený název plánované nové položky.
 */
struct Destination {
    Located parent;    ///< Existující cílový adresář.
    std::string name;  ///< Nový název uvnitř rodiče, nikoliv celá cesta.
};

} // namespace fat
