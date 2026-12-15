/**
 * @file command_parser.hpp
 * @brief Syntaktické zpracování jednoho příkazového řádku.
 */

#pragma once

#include "command.hpp"

#include <optional>

namespace fat {

/**
 * @brief Syntaktická validace příkazového řádku před vykonáním.
 * @details Neprovádí souborové operace; vrací příkaz se samostatnými parametry.
 */
class CommandParser {
public:
    /**
     * @brief Rozpozná příkaz a ověří počet jeho neprázdných parametrů.
     * @param line Jeden řádek příkazového vstupu bez konce řádku.
     * @return Typ příkazu s parametry, nebo nullopt pro prázdný řádek nebo řádek pouze s oddělovači.
     * @throws Error Při neplatných znacích, uvozovkách, názvu příkazu nebo počtu parametrů.
     * @note Existenci souborů a význam cest posuzuje až FileSystem.
     */
    static std::optional<Command> parse(const std::string& line);

private:
    /**
     * @brief Rozdělí řádek na slova s podporou jednoduchých a dvojitých uvozovek.
     * @param line Jeden příkazový řádek.
     * @return Slova bez oddělujících mezer a uvozovek; bez shellového rozvoje.
     * @throws Error Při nepovolených znacích, prázdném argumentu nebo nedokončené uvozovce.
     */
    static std::vector<std::string> tokenize(const std::string& line);

    /**
     * @brief Načte jeden argument a posune pozici na oddělovač nebo konec řádku.
     * @param line Příkazový řádek s již ověřenými znaky.
     * @param[in,out] position Platný index prvního znaku argumentu, nikoliv mezery.
     * @return Argument bez otevíracích a zavíracích uvozovek.
     * @throws Error Pokud je argument prázdný nebo uvozovka není uzavřena.
     * @note Uvozovka otevírá argument jen na začátku; escape sekvence nejsou podporovány.
     */
    static std::string readWord(const std::string& line, size_t& position);

    /**
     * @brief Odmítne řídicí znaky, které nesmějí být součástí příkazu.
     * @param line Řádek bez koncového CR a LF.
     * @throws Error Pro řídicí ASCII znaky a DEL; tabulátor zůstává povoleným oddělovačem.
     */
    static void validateCharacters(const std::string& line);

    /**
     * @brief Rozpozná dva povolené oddělovače slov příkazového řádku.
     * @param character Testovaný znak.
     * @return true pouze pro mezeru nebo tabulátor.
     */
    static bool isSpace(char character);
};

} // namespace fat
