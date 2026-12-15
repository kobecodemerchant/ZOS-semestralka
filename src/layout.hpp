/**
 * @file layout.hpp
 * @brief Pevné rozměry a zvláštní hodnoty našeho diskového formátu.
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace fat {

/** @brief Zvolená velikost datového clusteru 4 KiB; zadání konkrétní hodnotu neurčuje. */
constexpr uint32_t clusterSize = 4096;
/** @brief Zvolená značka volného clusteru ve 32bitové položce FAT. */
constexpr uint32_t freeCluster = 0xffffffffU;
/** @brief Zvolená značka konce řetězce; také první cluster prázdného souboru. */
constexpr uint32_t endOfChain = 0xfffffffeU;
/** @brief Zvolená délka diskové položky: 12 bajtů názvu dle zadání a 20 bajtů metadat. */
constexpr size_t entrySize = 32;
/** @brief Zvolená délka hlavičky obrazu; jednotlivá pole popisuje README.md. */
constexpr size_t headerSize = 64;
/** @brief Implementační strop 600 MB; odpovídá horní velikosti příkladů v zadání. */
constexpr uint64_t maxImageSize = 600000000;

/**
 * @brief Spočítá celé clustery potřebné pro přesný počet bajtů.
 * @param bytes Velikost obsahu v bajtech, ve volajících omezená velikostí obrazu.
 * @return Podíl zaokrouhlený nahoru; prázdný obsah potřebuje nula clusterů.
 */
inline size_t clustersFor(uint64_t bytes) {
    size_t count = static_cast<size_t>(bytes / clusterSize);
    if (bytes % clusterSize != 0) {
        ++count;
    }
    return count;
}

} // namespace fat
