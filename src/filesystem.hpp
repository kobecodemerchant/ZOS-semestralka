/**
 * @file filesystem.hpp
 * @brief Sestavení služeb a koordinace operací virtuálního souborového systému.
 */

#pragma once

#include "file_storage.hpp"
#include "path_resolver.hpp"

#include <ostream>

namespace fat {

/**
 * @brief Koordinace příkazových operací nad jedním virtuálním diskem.
 * @details Vlastní konkrétní služby a řídí pořadí validace, alokace, zápisu dat a metadat.
 */
class FileSystem {
public:
    /**
     * @brief Sestaví služby nad jedním obrazem a pokusí se jej připojit.
     * @param image Hostitelská cesta k obrazu; chybějící soubor se vytvoří až formátem.
     * @note Poškození zjištěné při připojení se uloží pro odmítnutí dalších operací.
     */
    explicit FileSystem(const std::string& image);

    /**
     * @brief Odmítne běžné operace nad nezformátovaným nebo poškozeným diskem.
     * @throws Error S hlášením NOT FORMATTED nebo uloženým důvodem poškození.
     */
    void requireReady() const;

    /**
     * @brief Založí nový prázdný systém, přepíše obraz a nastaví pracovní adresář na kořen.
     * @param size Velikost ve formátu NMB v podporovaném rozsahu 1 až 600 MB.
     * @throws Error Při neplatné velikosti nebo nemožnosti vytvořit a inicializovat obraz.
     * @note Jde o výslovně destruktivní operaci vůči původnímu obsahu obrazu.
     */
    void format(const std::string& size);

    /**
     * @brief Vytvoří nezávislou kopii virtuálního souboru s vlastními clustery.
     * @param source Existující virtuální soubor.
     * @param target Úplná virtuální cílová cesta včetně nového jména.
     * @throws Error Při chybě zdroje, cíle, kapacity nebo diskové operace.
     */
    void copy(const std::string& source, const std::string& target);

    /**
     * @brief Přemístí nebo přejmenuje soubor změnou adresářových položek.
     * @param source Existující virtuální soubor.
     * @param target Úplná virtuální cílová cesta, která zatím neexistuje.
     * @throws Error Při chybě cesty, kolizi nebo nemožnosti rozšířit cílový adresář.
     * @note Obsah ani FAT řetězec se nekopírují; prosté přejmenování nepotřebuje volný slot.
     */
    void move(const std::string& source, const std::string& target);

    /**
     * @brief Uvolní datový řetězec souboru a vymaže jeho adresářovou položku.
     * @param path Cesta k virtuálnímu souboru, nikoliv adresáři.
     * @throws Error Pokud zdroj neexistuje, má chybný typ nebo selže disková operace.
     */
    void removeFile(const std::string& path);

    /**
     * @brief Přidělí jeden cluster prázdnému adresáři a založí položku v rodiči.
     * @param path Úplná virtuální cesta nového adresáře; koncová lomítka se ignorují.
     * @throws Error Při chybě rodiče, kolizi názvu nebo nedostatku místa.
     */
    void makeDirectory(const std::string& path);

    /**
     * @brief Odstraní prázdný adresář a uvolní celý jeho FAT řetězec.
     * @param path Virtuální cesta odstraňovaného adresáře.
     * @throws Error Pro chybějící, neprázdný či používaný adresář nebo kořen.
     */
    void removeDirectory(const std::string& path);

    /**
     * @brief Vypíše přímé potomky adresáře s rozlišením FILE a DIR.
     * @param path Virtuální cesta k adresáři; pro aktuální adresář se předává tečka.
     * @param out Stream výsledného výpisu.
     * @throws Error Pokud cesta neoznačuje existující adresář.
     */
    void list(const std::string& path, std::ostream& out);

    /**
     * @brief Vypíše přesné bajty obsahu souboru bez přidaného konce řádku.
     * @param path Virtuální cesta k souboru.
     * @param out Výstupní stream, do kterého mohou jít i binární data.
     * @throws Error Při chybě zdroje, řetězce nebo čtení.
     */
    void cat(const std::string& path, std::ostream& out);

    /**
     * @brief Změní virtuální pracovní adresář po ověření celé cesty.
     * @param path Absolutní nebo relativní cesta k adresáři.
     * @throws Error Pokud systém není použitelný nebo cesta neoznačuje adresář.
     */
    void changeDirectory(const std::string& path);

    /**
     * @brief Vrátí virtuální pracovní cestu připojeného systému.
     * @return Absolutní cesta od kořene.
     * @throws Error Pokud systém není použitelný.
     */
    std::string currentPath() const;

    /**
     * @brief Vypíše metadata položky a skutečný seznam clusterů získaný z FAT.
     * @param path Virtuální cesta k souboru nebo adresáři.
     * @param out Výstupní stream pro jeden řádek informací.
     * @throws Error Při chybějící položce nebo poškozeném řetězci.
     */
    void info(const std::string& path, std::ostream& out);

    /**
     * @brief Načte hostitelský soubor a vytvoří jeho kopii ve virtuálním systému.
     * @param source Hostitelská cesta k běžnému souboru, odlišná od obrazu.
     * @param target Úplná virtuální cílová cesta včetně názvu.
     * @throws Error Při chybě zdroje, cíle, kapacity nebo diskové operace.
     * @note Místo pro data i adresář se ověří před načítáním celého zdroje.
     */
    void importFile(const std::string& source, const std::string& target);

    /**
     * @brief Vytvoří nový hostitelský soubor s přesným obsahem virtuálního zdroje.
     * @param source Virtuální cesta k souboru.
     * @param target Hostitelská cesta; existující cíl ani obraz se nepřepisují.
     * @throws Error Při chybě zdroje, existujícím cíli nebo nemožnosti zápisu.
     */
    void exportFile(const std::string& source, const std::string& target);

    /**
     * @brief Zajistí souvislé uložení souboru a zapíše aktualizovanou položku adresáře.
     * @param path Virtuální cesta k defragmentovanému souboru.
     * @throws Error Při chybném zdroji, nedostatku souvislého místa nebo chybě zápisu.
     */
    void defrag(const std::string& path);

    /**
     * @brief Ověří hostitelský zdroj importu nebo skriptu a vyloučí vlastní obraz.
     * @param path Hostitelská cesta kontrolovaného souboru.
     * @throws Error Pokud nejde o běžný soubor nebo cesta označuje obraz včetně jeho odkazů.
     */
    void requireHostSource(const std::string& path) const;

private:
    DiskImage disk_;              ///< Vlastněný obraz; vzniká před službami, které na něj odkazují.
    FatTable table_;              ///< FAT sdílená adresářovými a datovými operacemi.
    DirectoryStore directories_;  ///< Přístup k položkám a růstu adresářů.
    PathResolver paths_;          ///< Vyhodnocování cest a aktuální virtuální adresář.
    FileStorage files_;           ///< Čtení, zápis a přesun samotného obsahu souborů.
    bool formatted_ = false;      ///< Zda byla načtena FAT rozpoznaného obrazu nebo dokončen formát.
    std::string damage_;          ///< Důvod odmítnutí poškozeného obrazu; prázdný znamená bez zjištěné chyby.

    /**
     * @brief Pokusí se otevřít obraz, načíst FAT a ověřit konzistenci systému.
     * @note Chyby typu Error ukládá do damage_; nepřepisuje ani neopravuje obraz.
     */
    void mount();

    /**
     * @brief Ověří kapacitu, zapíše obsah i adresářovou položku a vyprázdní stream.
     * @param target Předem ověřený rodič a nekolidující virtuální název.
     * @param data Celý obsah nového souboru.
     * @throws Error Při nedostatku místa nebo chybě diskové operace.
     */
    void createFile(const Destination& target, const std::vector<char>& data);

    /**
     * @brief Zapíše položku nově vytvořeného obsahu, nebo po selhání uvolní jeho clustery.
     * @param target Předem ověřený rodič a nekolidující virtuální název.
     * @param entry Právě vytvořený soubor či adresář, zatím bez adresářové položky.
     * @throws Error Při chybě zápisu; clustery položky se před předáním chyby vrátí mezi volné.
     * @pre Řetězec entry.first právě přidělila tato operace a nikdo jiný na něj neodkazuje.
     */
    void insertCreated(const Destination& target, const Entry& entry);

    /**
     * @brief Uvolní řetězec a vymaže slot již ověřené odstranitelné položky.
     * @param found Existující položka včetně pozice, nikdy kořen.
     * @throws Error Při poškozeném řetězci nebo chybě zápisu.
     * @pre Typ, prázdnost a případné používání adresáře již ověřil volající.
     */
    void erase(const Located& found);

    /**
     * @brief Vypíše čísla clusterů oddělená čárkami a ukončí řádek.
     * @param clusters Seznam v pořadí FAT řetězce.
     * @param out Cílový stream; pro prázdný seznam se vypíše none.
     */
    static void printClusters(const std::vector<uint32_t>& clusters, std::ostream& out);

    /**
     * @brief Převede text příkazu format na podporovaný počet bajtů.
     * @param size Celé číslo s přesnou příponou MB; 1 MB má 1 000 000 bajtů.
     * @return Velikost obrazu v bajtech v rozsahu 1 až 600 MB.
     * @throws Error Při neplatném formátu nebo hodnotě mimo podporovaný rozsah.
     */
    static uint64_t parseSize(const std::string& size);
};

} // namespace fat
