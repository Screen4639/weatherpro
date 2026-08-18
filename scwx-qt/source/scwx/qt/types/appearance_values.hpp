#pragma once

namespace scwx
{
namespace qt
{
namespace types
{

/**
 * Live, non-destructive display adjustments applied after the palette color
 * lookup. These affect presentation only -- they never modify palette data,
 * threshold values, or radar data interpretation.
 */
struct AppearanceValues
{
   float intensity_ {1.0f};
   float contrast_ {1.0f};
   float brightness_ {1.0f};
   float opacity_ {1.0f};

   [[nodiscard]] bool IsDefault() const
   {
      return *this == AppearanceValues {};
   }

   friend bool operator==(const AppearanceValues&,
                          const AppearanceValues&) = default;
};

} // namespace types
} // namespace qt
} // namespace scwx
