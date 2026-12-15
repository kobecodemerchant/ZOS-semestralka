/**
 * @file integrity_checker.hpp
 * @brief Nedestruktivní kontrola konzistence obrazu při připojení.
 */

#pragma once

#include "directory_store.hpp"

namespace fat {

/**
 * @brief Kontrola konzistence připojovaného obrazu bez jeho změny.
 * @details Iterativně ověřuje dosažitelnost a vlastnictví clusterů; nejde o veřejný příkaz check.
 */
class IntegrityChecker {
public:
    /**
     * @brief Připraví interní kontrolu nad stejným obrazem, FAT a adresáři.
     * @param disk Obraz s ověřenou hlavičkou.
     * @param table Načtená FAT téhož obrazu.
     * @param directories Úložiště adresářů používající tentýž obraz i FAT.
     */
    IntegrityChecker(DiskImage& disk, FatTable& table, DirectoryStore& directories);

    /**
     * @brief Ověří dosažitelný strom a vyloučí sdílené nebo osiřelé clustery.
     * @throws Error Při prvním nalezeném poškození nebo chybě čtení.
     * @note Obraz nemění; iterativní průchod nepotřebuje rekurzi podle hloubky adresářů.
     */
    void validate();

private:
    DiskImage& disk_;              ///< Kontrolovaný obraz, do kterého tato třída nezapisuje.
    FatTable& table_;              ///< Načtená FAT kontrolovaného obrazu.
    DirectoryStore& directories_;  ///< Zdroj položek pro iterativní průchod stromem.

    /**
     * @brief Zkontroluje jednu položku a přidá její potomky k dalšímu průchodu.
     * @param entry Kontrolovaný soubor nebo adresář.
     * @param[in,out] used Mapa již navštívených clusterů společná celému průchodu.
     * @param[in,out] pending Zásobník dosud nezpracovaných položek.
     * @throws Error Při sdíleném clusteru, vadném řetězci, velikosti nebo adresáři.
     */
    void visit(const Entry& entry, std::vector<bool>& used, std::vector<Entry>& pending);
};

} // namespace fat
