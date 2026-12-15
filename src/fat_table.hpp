/**
 * @file fat_table.hpp
 * @brief Načítání, alokace a průchod tabulky návaznosti clusterů.
 */

#pragma once

#include "disk_image.hpp"

#include <vector>

namespace fat {

/**
 * @brief Paměťová kopie FAT, alokace clusterů a správa jejich návaznosti.
 * @details Změny jednotlivých položek zapisuje do stejného obrazu, ze kterého byla FAT načtena.
 */
class FatTable {
public:
    /**
     * @brief Naváže správu FAT na společný obraz disku.
     * @param disk Obraz, který musí žít déle než tato tabulka.
     */
    explicit FatTable(DiskImage& disk);

    /**
     * @brief Načte celou FAT z obrazu do paměti po ověření hlavičky.
     * @throws Error Při chybě čtení; konzistenci řetězců kontroluje až jejich průchod.
     */
    void load();

    /**
     * @brief Inicializuje FAT s volnými clustery a vyhradí cluster nula kořeni.
     * @throws Error Pokud selže zápis FAT nebo vynulování kořene.
     * @pre Obraz již vytvořila metoda DiskImage::create.
     */
    void format();

    /**
     * @brief Projde FAT řetězec a ověří každý navštívený cluster.
     * @param first První cluster; endOfChain představuje prázdný řetězec.
     * @return Čísla clusterů v pořadí, v jakém tvoří obsah položky.
     * @throws Error Při cyklu, neplatném odkazu nebo odkazu na volný cluster.
     */
    std::vector<uint32_t> chain(uint32_t first) const;

    /**
     * @brief Přidělí první dostupné volné clustery, vynuluje je a propojí.
     * @param count Počet potřebných clusterů; nula vrací prázdný seznam.
     * @return Přidělený řetězec, jehož poslední položka končí endOfChain.
     * @throws Error Při nedostatku místa nebo chybě zápisu.
     * @note Nedostatek kapacity je odhalen před první změnou tabulky.
     * @note Při chybě zápisu vrátí již označené clustery mezi volné a chybu předá dál.
     */
    std::vector<uint32_t> allocate(size_t count);

    /**
     * @brief Po selhané operaci se pokusí vrátit zadané clustery mezi volné.
     * @param clusters Clustery přidělené nedokončenou operací, propojené i nepropojené.
     * @note Vlastní chyby zápisu potlačí, aby volající ohlásil původní příčinu.
     *       Clustery, které se vrátit nepodaří, odhalí kontrola při příštím připojení.
     */
    void discard(const std::vector<uint32_t>& clusters);

    /**
     * @brief Označí všechny clustery ověřeného řetězce jako volné.
     * @param first První cluster uvolňované položky nebo endOfChain.
     * @throws Error Při poškození řetězce nebo chybě zápisu.
     * @note Obsah datových clusterů nemaže; vynuluje se při další alokaci.
     */
    void release(uint32_t first);

    /**
     * @brief Propojí zadané clustery v pořadí seznamu a ukončí řetězec.
     * @param clusters Clustery určené volajícím k vlastnictví jediné položky.
     * @throws Error Při neplatném indexu nebo chybě zápisu.
     * @note Sám neověřuje, zda byly clustery původně volné, a nenuluje jejich data.
     */
    void link(const std::vector<uint32_t>& clusters);

    /**
     * @brief Zapíše jednu položku FAT do obrazu i do její paměťové kopie.
     * @param cluster Index měněné položky FAT.
     * @param next Další cluster nebo zvláštní značka freeCluster či endOfChain.
     * @throws Error Při neplatném indexu cluster nebo chybě zápisu.
     * @note Hodnotu next volí volající; tato metoda ověřuje pouze index měněné položky.
     */
    void set(uint32_t cluster, uint32_t next);

    /**
     * @brief Spočítá položky FAT označené jako volné.
     * @return Počet momentálně nepřidělených clusterů.
     */
    size_t freeCount() const;

    /**
     * @brief Přečte jednu položku z paměťové kopie FAT s kontrolou indexu.
     * @param cluster Číslo clusteru, jehož návaznost se zjišťuje.
     * @return Následující cluster nebo zvláštní značka FAT.
     * @throws Error Pokud index leží mimo tabulku.
     */
    uint32_t at(uint32_t cluster) const;

    /**
     * @brief Vyhledá souvislý rozsah pro defragmentaci bez změny FAT.
     * @param owned Neprázdný seznam clusterů přesouvaného souboru.
     * @return První vhodný rozsah stejné délky, složený z volných nebo vlastních clusterů.
     * @throws Error Pokud takový rozsah neexistuje.
     * @pre owned není prázdný; prázdné soubory vyřazuje FileStorage::defragment.
     */
    std::vector<uint32_t> contiguousRange(const std::vector<uint32_t>& owned) const;

private:
    DiskImage& disk_;                ///< Nevlastněná reference na společný obraz.
    std::vector<uint32_t> entries_;  ///< Paměťová FAT; index je cluster, hodnota je jeho návaznost.
};

} // namespace fat
