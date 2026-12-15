/**
 * @file host_files.hpp
 * @brief Práce s hostitelskými soubory na hranici virtuálního systému.
 */

#pragma once

#include "types.hpp"

#include <vector>

namespace fat {

/**
 * @brief Běžné soubory hostitelského systému pro import, export a skripty.
 * @details Hostitelské relativní cesty se vztahují k pracovnímu adresáři procesu, nikoliv k cd.
 */
class HostFiles {
public:
    /**
     * @brief Odmítne neexistující hostitelské zdroje, adresáře a speciální soubory.
     * @param path Hostitelská cesta; symbolický odkaz na běžný soubor je přípustný.
     * @throws Error S hlášením FILE NOT FOUND, pokud cesta neoznačuje běžný soubor.
     */
    static void requireRegular(const std::string& path);

    /**
     * @brief Zjistí délku běžného hostitelského souboru před alokací bufferu.
     * @param path Hostitelská cesta ke zdroji.
     * @return Velikost souboru v bajtech.
     * @throws Error Při neplatném zdroji nebo selhání zjištění velikosti.
     */
    static uint64_t size(const std::string& path);

    /**
     * @brief Načte předem zjištěný počet bajtů hostitelského zdroje do paměti.
     * @param path Hostitelská cesta ověřeného běžného souboru.
     * @param expectedSize Počet bajtů předem ověřený proti kapacitě virtuálního disku.
     * @return Buffer přesně této délky.
     * @throws Error Pokud nelze soubor otevřít nebo načíst celý požadovaný obsah.
     */
    static std::vector<char> read(const std::string& path, uint64_t expectedSize);

    /**
     * @brief Vytvoří nový hostitelský soubor v existujícím adresáři.
     * @param path Hostitelská cílová cesta; existující položka se nepřepisuje.
     * @param data Přesný obsah nového souboru včetně případných nulových bajtů.
     * @throws Error Při chybě rodiče, existujícím cíli nebo chybě zápisu.
     * @pre Odlišnost cíle od obrazu disku již ověřil FileSystem.
     */
    static void writeNew(const std::string& path, const std::vector<char>& data);
};

} // namespace fat
