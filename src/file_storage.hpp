/**
 * @file file_storage.hpp
 * @brief Obsah souborů v řetězcích clusterů a jeho defragmentace.
 */

#pragma once

#include "fat_table.hpp"

namespace fat {

/**
 * @brief Čtení, vytváření a defragmentace obsahu souborů.
 * @details Nezná cesty ani adresářové sloty; dostává ověřené popisy souborů.
 */
class FileStorage {
public:
    /**
     * @brief Propojí datové operace s obrazem a jeho FAT.
     * @param disk Sdílený obraz s delší životností než tato služba.
     * @param table Sdílená FAT téhož obrazu.
     */
    FileStorage(DiskImage& disk, FatTable& table);

    /**
     * @brief Načte přesný obsah souboru v pořadí jeho FAT řetězce.
     * @param entry Soubor s uloženou velikostí a prvním clusterem.
     * @return Všechny bajty obsahu bez nevyužitého konce posledního clusteru.
     * @throws Error Při nesouladu velikosti a řetězce, poškození nebo chybě čtení.
     */
    std::vector<char> read(const Entry& entry);

    /**
     * @brief Přidělí clustery pro obsah a zapíše do nich data nového souboru.
     * @param data Celý obsah, u prázdného souboru prázdný buffer.
     * @return Popis souboru bez názvu; zápis do adresáře zajistí volající.
     * @throws Error Při nedostatku místa nebo chybě zápisu; přidělené clustery
     *         se před předáním chyby vrátí mezi volné.
     */
    Entry create(const std::vector<char>& data);

    /**
     * @brief Přesune obsah souboru do souvislého rozsahu bez přesunu cizích dat.
     * @param[in,out] entry Popis souboru; po přesunu obsahuje nový první cluster.
     * @throws Error Pokud neexistuje vhodný rozsah nebo selže disková operace.
     * @note Data se načtou před uvolněním původních clusterů kvůli možnému překryvu.
     * @note Nový první cluster musí volající uložit zpět do adresářové položky.
     */
    void defragment(Entry& entry);

private:
    DiskImage& disk_;  ///< Společný obraz obsahující bajty souborů.
    FatTable& table_;  ///< Společná FAT pro přidělení a návaznost dat.

    /**
     * @brief Rozdělí buffer mezi předem přidělené clustery v pořadí seznamu.
     * @param clusters Ověřený řetězec délky clustersFor(data.size()).
     * @param data Celý zapisovaný obsah souboru.
     * @throws Error Při chybě zápisu do obrazu.
     * @pre Poslední nevyužité bajty clusterů již vynuloval alokátor nebo defragmentace.
     */
    void write(const std::vector<uint32_t>& clusters, const std::vector<char>& data);

    /**
     * @brief Ověří, zda čísla sousedních clusterů rostou vždy přesně o jedna.
     * @param clusters Řetězec v pořadí dat souboru.
     * @return true také pro prázdný nebo jednoclusterový soubor.
     */
    static bool isContiguous(const std::vector<uint32_t>& clusters);
};

} // namespace fat
