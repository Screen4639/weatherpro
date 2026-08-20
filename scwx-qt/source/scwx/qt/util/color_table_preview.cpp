#include <scwx/qt/util/color_table_preview.hpp>
#include <scwx/common/color_table.hpp>

#include <unordered_map>

namespace scwx::qt::util
{

const std::array<std::pair<std::string, std::string>, 16>&
GetColorTableTypes()
{
   static const std::array<std::pair<std::string, std::string>, 16> types {
      std::pair {"BR", "BR"},
      std::pair {"BV", "BV"},
      std::pair {"SW", "SW"},
      std::pair {"ZDR", "ZDR"},
      std::pair {"PHI2", "KDP (L2)"},
      std::pair {"CC", "CC"},
      std::pair {"DOD", "DOD"},
      std::pair {"DSD", "DSD"},
      std::pair {"ET", "ET"},
      std::pair {"HC", "HC"},
      std::pair {"OHP", "OHP"},
      std::pair {"PHI3", "KDP"},
      std::pair {"SRV", "SRV"},
      std::pair {"STP", "STP"},
      std::pair {"VIL", "VIL"},
      std::pair {"???", "Default"}};
   return types;
}

std::string GetColorTableLabel(const std::string& key)
{
   for (const auto& type : GetColorTableTypes())
   {
      if (type.first == key)
      {
         return type.second;
      }
   }
   return key;
}

std::string GetColorTableDescription(const std::string& key)
{
   static const std::unordered_map<std::string, std::string> descriptions {
      {"BR",
       "Reflectivity -- echo intensity, indicating precipitation location "
       "and strength"},
      {"BV", "Velocity -- radial wind speed toward or away from the radar"},
      {"SW",
       "Spectrum Width -- variability of velocity within a radar bin; "
       "often used as a turbulence indicator"},
      {"ZDR",
       "Differential Reflectivity -- dual-pol; helps distinguish rain "
       "from hail or snow by particle shape"},
      {"PHI2",
       "Specific Differential Phase (Level 2) -- dual-pol; used to "
       "identify areas of heavy rain and hail"},
      {"CC",
       "Correlation Coefficient -- dual-pol; distinguishes precipitation "
       "from non-meteorological returns (debris, birds, ground clutter)"},
      {"DOD",
       "Digital One-Hour Difference Accumulation -- change in one-hour "
       "rainfall accumulation"},
      {"DSD",
       "Digital Storm Total Difference Accumulation -- change in "
       "storm-total rainfall accumulation"},
      {"ET",
       "Echo Tops -- maximum height of detectable radar echo; higher "
       "tops often indicate stronger storms"},
      {"HC",
       "Hydrometeor Classification -- dual-pol; classifies the type of "
       "precipitation being detected (rain, hail, snow, etc.)"},
      {"OHP",
       "One-Hour Precipitation -- estimated rainfall accumulation over "
       "the past hour"},
      {"PHI3",
       "Specific Differential Phase -- dual-pol; used to identify areas "
       "of heavy rain and hail"},
      {"SRV",
       "Storm Relative Velocity -- velocity relative to storm motion; "
       "used to spot rotation within a storm"},
      {"STP",
       "Storm Total Precipitation -- estimated rainfall accumulation "
       "since the radar began tracking the storm"},
      {"VIL",
       "Vertically Integrated Liquid -- total liquid water in a "
       "vertical column; a common hail/severe-storm indicator"},
      {"???",
       "Default -- generic palette used for products without a "
       "dedicated color table"}};

   auto it = descriptions.find(key);
   return (it != descriptions.end()) ? it->second : std::string {};
}

const ColorTableConversions& GetColorTableConversions(const std::string& key)
{
   // Color table conversions for display, roughly based upon:
   // - ICD for RDA-RPG: Data Moment Characteristics and Conversion for Data
   //   Names
   // - ICD for the RPG to Class 1 User
   //
   // rangeMin is 2, not 0, for the six Level2 keys (BR/BV/SW/ZDR/PHI2/CC) --
   // raw values 0/1 are reserved "below threshold"/"range folded" sentinel
   // codes per the ICD, not real data. This must match the dataThreshold
   // values in Level2ProductView::GetColorTableRange()'s per-product switch,
   // which computes the live threshold-slider range from the same
   // convention; the two were previously out of sync (rangeMin 0 here vs. 2
   // there), producing a swatch preview that started two raw codes lower
   // than what the same palette actually renders for live data.
   static const std::unordered_map<std::string, ColorTableConversions>
      conversions {{"BR", {2u, 255u, 66.0f, 2.0f}},
                   {"BV", {2u, 255u, 129.0f, 2.0f}},
                   {"SW", {2u, 255u, 129.0f, 2.0f}},
                   {"ZDR", {2u, 1058u, 418.0f, 32.0f}},
                   {"PHI2", {2u, 1023u, 2.0f, 2.8361f}},
                   {"CC", {2u, 255u, -60.5f, 300.0f}},
                   {"DOD", {0u, 255u, 128.0f, 1.5f}},
                   {"DSD", {0u, 255u, 128.0f, 1.5f}},
                   {"ET", {0u, 255u, 2.0f, 1.0f}},
                   {"HC", {10u, 160u, 0.0f, 1.0f}},
                   {"OHP", {0u, 255u, 0.0f, 2.5f}},
                   {"PHI3", {0u, 255u, 43.0f, 20.0f}},
                   {"SRV", {0u, 255u, 128.0f, 2.0f}},
                   {"STP", {0u, 255u, 0.0f, 1.25f}},
                   {"VIL", {0u, 255u, 1.0f, 2.5f}},
                   {"???", {0u, 15u, 0.0f, 1.0f}}};

   auto it = conversions.find(key);
   return (it != conversions.end()) ? it->second : conversions.at("???");
}

QImage GenerateColorTableImage(std::shared_ptr<common::ColorTable> colorTable,
                               std::uint16_t                       min,
                               std::uint16_t                       max,
                               float                                offset,
                               float                                scale)
{
   std::size_t width  = max - min + 1u;
   std::size_t height = 1u;
   QImage      image(static_cast<int>(width),
                static_cast<int>(height),
                QImage::Format::Format_ARGB32);

   for (std::size_t i = min; i <= max; ++i)
   {
      const float               value = (i - offset) / scale;
      boost::gil::rgba8_pixel_t pixel = colorTable->Color(value);
      image.setPixel(static_cast<int>(i - min),
                     0,
                     qRgba(static_cast<int>(pixel[0]),
                           static_cast<int>(pixel[1]),
                           static_cast<int>(pixel[2]),
                           static_cast<int>(pixel[3])));
   }

   return image;
}

} // namespace scwx::qt::util
