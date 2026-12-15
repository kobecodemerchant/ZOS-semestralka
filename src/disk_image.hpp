/**
 * @file disk_image.hpp
 * @brief Hostitelský soubor obrazu, jeho hlavička a diskové I/O.
 */

#pragma once

#include "types.hpp"

#include <array>
#include <fstream>

namespace fat {

/**
 * @brief Vlastnictví hostitelského streamu a bezpečný přístup k obrazu disku.
 * @details Spravuje hlavičku a geometrii; FAT a adresářové položky interpretují vyšší vrstvy.
 * @note Signaturu tvoří sedm ASCII znaků ZOSFAT2 a jeden koncový nulový bajt.
 *       Její hodnotu jsme zvolili pro rozpoznání obrazu; není předepsaná zadáním.
 */
class DiskImage {
public:
    /**
     * @brief Zapamatuje si hostitelskou cestu k obrazu, zatím jej neotevírá.
     * @param path Cesta k jedinému souboru představujícímu virtuální disk.
     */
    explicit DiskImage(std::string path);

    /**
     * @brief Otevře existující obraz a ověří hlavičku před použitím jejích údajů.
     * @return true při rozpoznání formátu, false pro chybějící či nerozpoznaný obraz.
     * @throws Error Pokud selže čtení otevřeného obrazu.
     * @note Nenačítá FAT ani nekontroluje adresářový strom; to řídí FileSystem.
     */
    bool open();

    /**
     * @brief Přepíše obraz, nastaví jeho délku a uloží novou hlavičku.
     * @param bytes Velikost obrazu v bajtech, předem ověřená ve FileSystem::parseSize.
     * @throws Error Pokud nelze vytvořit běžný soubor nebo zapsat hlavičku.
     * @note FAT a kořenový adresář následně inicializuje FatTable::format.
     */
    void create(uint64_t bytes);

    /**
     * @brief Načte přesný počet bajtů z ověřeného rozsahu obrazu.
     * @param offset Pozice prvního bajtu od začátku obrazu.
     * @param[out] data Cílový buffer s kapacitou alespoň count bajtů.
     * @param count Počet čtených bajtů.
     * @throws Error Pokud rozsah opouští obraz nebo se nepodaří celé čtení.
     */
    void read(uint64_t offset, void* data, size_t count);

    /**
     * @brief Zapíše bajty do ověřeného rozsahu obrazu.
     * @param offset Pozice prvního bajtu od začátku obrazu.
     * @param data Zdrojový buffer obsahující alespoň count bajtů.
     * @param count Počet zapisovaných bajtů.
     * @throws Error Pokud rozsah opouští obraz nebo selže zápis.
     * @note Zápis do streamu ještě nezaručuje fyzické uložení na zařízení.
     */
    void write(uint64_t offset, const void* data, size_t count);

    /**
     * @brief Předá čekající zápisy ze souborového streamu operačnímu systému.
     * @throws Error Pokud vyprázdnění streamu selže.
     * @note Nejde o fsync ani o záruku odolnosti proti výpadku napájení.
     */
    void flush();

    /**
     * @brief Vynuluje celý datový cluster před jeho novým použitím.
     * @param cluster Číslo clusteru, nikoliv bajtový offset.
     * @throws Error Při neplatném clusteru nebo chybě zápisu.
     */
    void clearCluster(uint32_t cluster);

    /**
     * @brief Převede číslo clusteru na absolutní pozici v obrazu.
     * @param cluster Index v datové oblasti od nuly.
     * @return dataOffset + cluster * clusterSize, v bajtech.
     * @throws Error Pokud cluster neleží v datové oblasti.
     */
    uint64_t clusterOffset(uint32_t cluster) const;

    /**
     * @brief Vrátí délku aktuálně otevřeného nebo vytvořeného obrazu.
     * @return Velikost v bajtech; před otevřením je nulová.
     */
    uint64_t size() const;

    /**
     * @brief Vrátí počet datových clusterů podle přijaté geometrie obrazu.
     * @return Počet clusterů včetně clusteru nula vyhrazeného kořeni.
     */
    uint32_t clusterCount() const;

    /**
     * @brief Ověří, zda hostitelská cesta označuje samotný obraz disku.
     * @param path Cesta kontrolovaného zdroje nebo cíle.
     * @return true pro shodný soubor či kanonickou cestu, jinak false.
     * @note Zahrnuje pevné a symbolické odkazy; chyba porovnání sama nevyhazuje výjimku.
     */
    bool isSameFile(const std::string& path) const;

private:
    /// Pevný buffer hlavičky, nikoliv nativní paměťová struktura disku.
    using Header = std::array<unsigned char, headerSize>;
    std::string path_;           ///< Hostitelská cesta k obrazu.
    std::fstream stream_;        ///< Vlastněný binární stream pro čtení i zápis.
    uint64_t size_ = 0;          ///< Skutečná nebo právě vytvořená délka v bajtech.
    uint64_t dataOffset_ = 0;    ///< Bajtový začátek dat za hlavičkou a FAT.
    uint32_t clusterCount_ = 0;  ///< Počet clusterů přijaté geometrie.

    /**
     * @brief Prověří signaturu, verzi a bezpečnost geometrie načtené hlavičky.
     * @param header Přesně headerSize bajtů z počátku obrazu.
     * @return true, pokud popsané oblasti nepřesahují skutečnou délku souboru.
     */
    bool validHeader(const Header& header) const;

    /**
     * @brief Sestaví hlavičku z aktuální velikosti a vypočtené geometrie.
     * @return Hlavička s explicitním little endian zápisem a nulovou rezervou.
     */
    Header makeHeader() const;

    /**
     * @brief Odmítne přístup mimo obraz ještě před posunem souborového streamu.
     * @param offset Počáteční pozice v bajtech.
     * @param count Délka požadovaného rozsahu v bajtech.
     * @throws Error Pokud se rozsah nevejde; kontrola nepoužívá přetékající součet.
     */
    void validateRange(uint64_t offset, size_t count) const;
};

} // namespace fat
