/**
 * @file binary_codec.hpp
 * @brief Převody pevných celočíselných polí diskového formátu.
 */

#pragma once

#include <cstdint>

namespace fat {

/**
 * @brief Převody celých čísel mezi pamětí a little endian diskovým formátem.
 * @details Neukládá nativní struktury ani jejich výplně; délku bufferu zaručuje volající.
 */
class BinaryCodec {
public:
    /**
     * @brief Načte 32bitové číslo uložené v little endian pořadí.
     * @param bytes Začátek čtyř čitelných bajtů; ukazatel se neposouvá.
     * @return Sestavená neznaménková hodnota.
     */
    static uint32_t read32(const unsigned char* bytes);

    /**
     * @brief Načte 64bitové číslo uložené v little endian pořadí.
     * @param bytes Začátek osmi čitelných bajtů; ukazatel se neposouvá.
     * @return Sestavená neznaménková hodnota.
     */
    static uint64_t read64(const unsigned char* bytes);

    /**
     * @brief Rozloží 32bitové číslo do čtyř bajtů v little endian pořadí.
     * @param[out] bytes Začátek bufferu pro alespoň čtyři bajty.
     * @param value Hodnota, jejíž nejnižší bajt se uloží jako první.
     */
    static void write32(unsigned char* bytes, uint32_t value);

    /**
     * @brief Rozloží 64bitové číslo do osmi bajtů v little endian pořadí.
     * @param[out] bytes Začátek bufferu pro alespoň osm bajtů.
     * @param value Hodnota, jejíž nejnižší bajt se uloží jako první.
     */
    static void write64(unsigned char* bytes, uint64_t value);
};

} // namespace fat
