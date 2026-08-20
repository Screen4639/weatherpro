#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include <QImage>

namespace scwx::common
{
class ColorTable;
} // namespace scwx::common

namespace scwx::qt::util
{

/**
 * @brief Value-range conversion used to rasterize a preview gradient for a
 * palette key -- roughly based upon:
 * - ICD for RDA-RPG: Data Moment Characteristics and Conversion for Data
 *   Names
 * - ICD for the RPG to Class 1 User
 */
struct ColorTableConversions
{
   std::uint16_t rangeMin {0u};
   std::uint16_t rangeMax {255u};
   float         offset {0.0f};
   float         scale {1.0f};
};

/**
 * @brief The ordered set of palette keys shown in Settings -> Palettes ->
 * Color Tables, paired with a short display label (e.g. "PHI2" -> "KDP
 * (L2)"). Shared between the Settings dialog and the quick palette picker
 * so both present the same keys in the same order with the same labels.
 */
const std::array<std::pair<std::string, std::string>, 16>& GetColorTableTypes();

/**
 * @brief Gets the display label for a palette key (e.g. "PHI2" -> "KDP
 * (L2)"), or the key itself if it is not one of the recognized types.
 */
std::string GetColorTableLabel(const std::string& key);

/**
 * @brief Gets a plain-language description of what a palette key represents
 * (e.g. "SRV" -> "Storm Relative Velocity -- ..."), suitable for a tooltip.
 * Returns an empty string if the key is not one of the recognized types.
 */
std::string GetColorTableDescription(const std::string& key);

/**
 * @brief Gets the value-range conversion used to rasterize a preview
 * gradient for a palette key. Falls back to the "???" (Default) entry if
 * the key is not recognized.
 */
const ColorTableConversions& GetColorTableConversions(const std::string& key);

/**
 * @brief Rasterizes a 1-pixel-tall horizontal gradient strip across
 * [min, max] for the given color table, converting each raw index to a
 * physical value via (index - offset) / scale.
 */
QImage GenerateColorTableImage(std::shared_ptr<common::ColorTable> colorTable,
                               std::uint16_t                       min,
                               std::uint16_t                       max,
                               float                                offset,
                               float                                scale);

} // namespace scwx::qt::util
