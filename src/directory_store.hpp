/**
 * @file directory_store.hpp
 * @brief Čtení a změny adresářových slotů v datových clusterech.
 */

#pragma once

#include "fat_table.hpp"

namespace fat {

/**
 * @brief Práce s pevnými sloty adresářů uložených v řetězcích FAT.
 * @details Spravuje adresářové položky a růst adresáře, nikoliv obsah souborů.
 */
class DirectoryStore {
public:
    /**
     * @brief Propojí práci s adresářovými sloty s obrazem a FAT.
     * @param disk Sdílený obraz s delší životností než tato služba.
     * @param table FAT stejného obrazu, rovněž s delší životností.
     */
    DirectoryStore(DiskImage& disk, FatTable& table);

    /**
     * @brief Vytvoří paměťový popis kořenového adresáře.
     * @return Adresář / v clusteru nula; offset nula značí chybějící vlastní slot.
     */
    static Located root();

    /**
     * @brief Načte neprázdné položky všech clusterů adresáře a ověří unikátnost jmen.
     * @param directory Popis adresáře s přiděleným řetězcem.
     * @return Položky společně s jejich absolutními pozicemi v obrazu.
     * @throws Error Při chybném typu, poškozeném řetězci, položce nebo duplicitním názvu.
     */
    std::vector<Located> children(const Entry& directory);

    /**
     * @brief Vyhledá přímého potomka adresáře přesnou shodou názvu.
     * @param directory Prohledávaný adresář.
     * @param name Název potomka; rozlišuje se velikost písmen.
     * @return Nalezená položka i s pozicí jejího slotu.
     * @throws Error Pokud položka neexistuje nebo je adresář poškozen.
     */
    Located lookup(const Entry& directory, const std::string& name);

    /**
     * @brief Přepíše jeden adresářový slot serializovanou položkou.
     * @param offset Absolutní bajtová pozice platného slotu, získaná volajícím.
     * @param entry Zapisovaná položka s platným názvem.
     * @throws Error Při neplatném názvu nebo chybě zápisu.
     * @note Nekontroluje duplicity; ty musí předem vyloučit vyšší vrstva.
     */
    void write(uint64_t offset, const Entry& entry);

    /**
     * @brief Vynuluje adresářový slot pro jeho pozdější opakované použití.
     * @param offset Absolutní bajtová pozice slotu.
     * @throws Error Při neplatném rozsahu nebo chybě zápisu.
     * @note Clustery obsahu položky musí zvlášť uvolnit volající.
     */
    void clear(uint64_t offset);

    /**
     * @brief Zapíše novou položku do volného nebo nově přidaného slotu rodiče.
     * @param target Ověřený rodič a dosud neexistující cílový název.
     * @param entry Popis obsahu; jeho název se nahradí názvem z target.
     * @throws Error Při nedostatku místa, neplatném názvu nebo chybě zápisu.
     * @pre Volající ověřil kolize a kapacitu ještě před alokací dat položky.
     */
    void insert(const Destination& target, Entry entry);

    /**
     * @brief Ověří místo pro data i případný další cluster cílového adresáře.
     * @param directory Adresář, do kterého má přibýt položka.
     * @param dataClusters Počet nových datových clusterů pro vytvářenou položku.
     * @throws Error Pokud součet požadavků překračuje volnou kapacitu.
     * @note Jde pouze o kontrolu; žádné clustery zatím nerezervuje.
     */
    void ensureCapacity(const Entry& directory, size_t dataClusters);

private:
    DiskImage& disk_;  ///< Společný obraz pro čtení a zápis slotů.
    FatTable& table_;  ///< Společná FAT řetězců adresářů.

    /**
     * @brief Projde clustery adresáře a najde první volný 32bajtový slot.
     * @param directory Prohledávaný adresář.
     * @return Absolutní pozice slotu, nebo nula, je-li adresář zaplněný.
     * @throws Error Při poškozeném řetězci, slotu nebo chybě čtení.
     */
    uint64_t findSlot(const Entry& directory);

    /**
     * @brief Najde volný slot, případně připojí k adresáři nový cluster.
     * @param directory Adresář, do kterého se bude zapisovat.
     * @return Absolutní bajtová pozice připraveného slotu.
     * @throws Error Při nedostatku místa nebo chybě diskové operace; nepřipojený
     *         nový cluster se před předáním chyby vrátí mezi volné.
     */
    uint64_t reserveSlot(const Entry& directory);
};

} // namespace fat
