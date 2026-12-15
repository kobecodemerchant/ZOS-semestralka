/**
 * @file entry_codec.hpp
 * @brief Validace názvů 8.3 a serializace adresářových položek.
 */

#pragma once

#include "types.hpp"

#include <array>

namespace fat {

/**
 * @brief Validace názvů a převod jedné adresářové položky na 32 bajtů a zpět.
 * @details Název má na disku pole 8 + 3 + NUL; tečka je pouze v paměťovém názvu.
 */
class EntryCodec {
public:
    /// Přesně jedna serializovaná adresářová položka.
    using Bytes = std::array<unsigned char, entrySize>;

    /**
     * @brief Ověří ASCII název 8.3 před jeho použitím v adresáři.
     * @param name Jméno s nepovinnou tečkou a příponou; nikoliv celá cesta.
     * @throws Error Při neplatné délce, znacích nebo prázdné příponě.
     * @note Zvláštní části cest . a .. zpracovává PathResolver, zde nejsou jmény.
     */
    static void validateName(const std::string& name);

    /**
     * @brief Převede neprázdnou diskovou položku na strukturu a ověří její formát.
     * @param bytes Začátek alespoň entrySize čitelných bajtů.
     * @return Název s obnovenou tečkou, typ, první cluster a velikost.
     * @throws Error Při neplatném názvu, typu nebo nenulové rezervě.
     * @pre Volající již vyřadil prázdný slot pomocí isEmpty.
     */
    static Entry decode(const unsigned char* bytes);

    /**
     * @brief Serializuje položku do pevného 32bajtového formátu adresáře.
     * @param entry Položka s platným názvem; tečka se do názvu 8 + 3 + NUL neukládá.
     * @return Bajty položky s nulovou výplní a little endian čísly.
     * @throws Error Při neplatném názvu.
     */
    static Bytes encode(const Entry& entry);

    /**
     * @brief Rozpozná volný slot a ověří, že je celý vynulovaný.
     * @param bytes Začátek alespoň entrySize čitelných bajtů.
     * @return true pro volný slot, false pro položku s neprázdným jménem.
     * @throws Error Pokud je první bajt nulový, ale zbytek slotu obsahuje data.
     */
    static bool isEmpty(const unsigned char* bytes);

private:
    /**
     * @brief Ověří povolené znaky jedné části názvu bez tečky.
     * @param part Samotné jméno nebo přípona.
     * @return true pro povolené ASCII znaky i prázdnou část; délku ověřuje validateName.
     */
    static bool validPart(const std::string& part);

    /**
     * @brief Načte jednu nulami doplněnou část diskového názvu.
     * @param bytes Začátek čitelného úseku délky count.
     * @param count Pevná délka pole: osm bajtů pro jméno nebo tři pro příponu.
     * @return Text bez nulové výplně.
     * @throws Error Pokud po první nule následuje nenulový znak.
     */
    static std::string readPart(const unsigned char* bytes, size_t count);
};

} // namespace fat
