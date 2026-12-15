/**
 * @file command.hpp
 * @brief Datové typy příkazů a pravidla počtu jejich parametrů.
 */

#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace fat {

/**
 * @brief Rozpoznané příkazy rozhraní včetně rozšíření defrag pro login sedivyj.
 */
enum class CommandType {
    Copy,             ///< cp: kopie virtuálního souboru.
    Move,             ///< mv: přesun nebo přejmenování virtuálního souboru.
    Remove,           ///< rm: odstranění virtuálního souboru.
    MakeDirectory,    ///< mkdir: vytvoření adresáře.
    RemoveDirectory,  ///< rmdir: odstranění prázdného adresáře.
    List,             ///< ls: výpis přímých potomků adresáře.
    Cat,              ///< cat: výpis přesného obsahu souboru.
    ChangeDirectory,  ///< cd: změna virtuálního pracovního adresáře.
    PrintDirectory,   ///< pwd: výpis virtuální pracovní cesty.
    Info,             ///< info: metadata a skutečný FAT řetězec položky.
    Import,           ///< incp: hostitelský soubor do virtuálního systému.
    Export,           ///< outcp: virtuální soubor do hostitelského systému.
    Load,             ///< load: postupné zpracování hostitelského skriptu.
    Format,           ///< format: přepsání obrazu novým prázdným systémem.
    Exit,             ///< exit: ukončení standardního vstupu i vnořených skriptů.
    Defrag            ///< defrag: souvislé uložení clusterů vybraného souboru.
};

/**
 * @brief Syntakticky ověřený příkaz předaný parserem k vykonání.
 */
struct Command {
    CommandType type;                    ///< Operace vybraná podle názvu příkazu.
    std::vector<std::string> arguments;  ///< Parametry bez názvu příkazu a oddělovacích uvozovek.
};

/**
 * @brief Pravidlo parseru pro přípustný počet parametrů jednoho příkazu.
 */
struct CommandSpec {
    CommandType type;  ///< Operace vybraná podle názvu příkazu.
    size_t minimum;    ///< Nejmenší počet parametrů bez názvu příkazu.
    size_t maximum;    ///< Největší počet parametrů bez názvu příkazu.
};

} // namespace fat
