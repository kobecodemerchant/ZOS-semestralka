/**
 * @file shell.hpp
 * @brief Příkazová smyčka, výstupy a postupné vykonávání skriptů.
 */

#pragma once

#include "command.hpp"
#include "filesystem.hpp"

#include <istream>

namespace fat {

/**
 * @brief Smyčka příkazového rozhraní se zachováním běhu po chybě příkazu.
 * @details Parseru předává syntaxi a FileSystem význam operací; podporuje také vnořené load.
 */
class Shell {
public:
    /**
     * @brief Vytvoří obsluhu příkazů a připojí jí jeden virtuální disk.
     * @param image Hostitelská cesta k obrazu předaná při spuštění.
     * @param output Stream výpisů a chyb; musí žít déle než tato obsluha.
     */
    Shell(const std::string& image, std::ostream& output);

    /**
     * @brief Postupně vykonává řádky až do konce vstupu nebo příkazu exit.
     * @param input Standardní vstup nebo otevřený soubor příkazů.
     * @param depth Aktuální hloubka vnoření load; běžné spuštění používá nulu.
     * @throws Error Při závažné chybě čtení vstupního streamu.
     * @note std::getline čte řádky bez umělého limitu; přijímáme LF i CRLF.
     * @note Chyby jednotlivých příkazů zpracuje processLine a smyčka pokračuje.
     */
    void run(std::istream& input, unsigned depth = 0);

private:
    /**
     * @brief Implementační limit vnořených skriptů, který zastaví i cyklické load.
     * @details Hloubka standardního vstupu je nula; lze otevřít nejvýše 16 úrovní.
     */
    static constexpr unsigned maxLoadDepth = 16;

    FileSystem filesystem_;  ///< Virtuální disk obsluhovaný celou příkazovou relací.
    std::ostream& output_;   ///< Nevlastněný stream výsledků a zachycených chyb.
    bool exiting_ = false;   ///< Sdílené ukončení pro standardní vstup i všechny vnořené skripty.

    /**
     * @brief Oddělí chybu jednoho příkazu od dalšího zpracování vstupu.
     * @param line Načtený řádek příkazu.
     * @param depth Aktuální hloubka load předávaná vykonání.
     * @note Zachytí běžné výjimky včetně nedostatku paměti a vypíše jejich význam.
     */
    void processLine(const std::string& line, unsigned depth);

    /**
     * @brief Vyřídí exit a format, ověří stav systému a předá ostatní příkazy službám.
     * @param command Syntakticky ověřený příkaz.
     * @param depth Hloubka aktuálního vstupu pro případ dalšího load.
     * @throws Error Při sémantické chybě nebo neúspěšné diskové operaci.
     * @note OK vypisuje pouze pro úspěšné změnové příkazy; výpisové mají vlastní výstup.
     */
    void execute(const Command& command, unsigned depth);

    /**
     * @brief Předá souborové změnové příkazy odpovídající metodě FileSystem.
     * @param command Syntakticky ověřený příkaz.
     * @return true, pokud byl příkaz této skupiny úspěšně proveden, jinak false.
     * @throws Error Pokud vybraná souborová operace selže.
     */
    bool executeFileCommand(const Command& command);

    /**
     * @brief Předá mkdir, rmdir a cd příslušné adresářové operaci.
     * @param command Syntakticky ověřený příkaz.
     * @return true pro provedený příkaz této skupiny, jinak false.
     * @throws Error Pokud vybraná adresářová operace selže.
     */
    bool executeDirectoryCommand(const Command& command);

    /**
     * @brief Vyřídí ls, cat, pwd a info bez přidaného hlášení OK.
     * @param command Ověřený příkaz, který nezpracovala jiná skupina.
     * @throws Error Pro nepodporovaný typ nebo chybu vybrané výpisové operace.
     */
    void executeOutputCommand(const Command& command);

    /**
     * @brief Otevře hostitelský skript a zpracuje jej stejnou smyčkou jako standardní vstup.
     * @param path Hostitelská cesta k textovému souboru příkazů.
     * @param depth Dosavadní hloubka vnoření, před otevřením dalšího souboru.
     * @throws Error Při překročení maxLoadDepth, neplatném zdroji nebo chybě čtení.
     * @note Exit uvnitř skriptu ukončí všechny vstupy; jinak se po skriptu vypíše OK.
     */
    void load(const std::string& path, unsigned depth);
};

} // namespace fat
