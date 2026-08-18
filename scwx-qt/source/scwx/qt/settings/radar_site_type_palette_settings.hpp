#pragma once

#include <scwx/qt/settings/button_settings.hpp>
#include <scwx/qt/settings/settings_category.hpp>
#include <scwx/qt/types/radar_site_types.hpp>

#include <memory>

namespace scwx::qt::settings
{

class RadarSiteTypePaletteSettings : public SettingsCategory
{
public:
   explicit RadarSiteTypePaletteSettings(types::RadarType type);
   ~RadarSiteTypePaletteSettings() override;

   RadarSiteTypePaletteSettings(const RadarSiteTypePaletteSettings&) = delete;
   RadarSiteTypePaletteSettings&
   operator=(const RadarSiteTypePaletteSettings&) = delete;

   RadarSiteTypePaletteSettings(RadarSiteTypePaletteSettings&&) noexcept;
   RadarSiteTypePaletteSettings&
   operator=(RadarSiteTypePaletteSettings&&) noexcept;

   [[nodiscard]] ButtonSettings& button() const;

   friend bool operator==(const RadarSiteTypePaletteSettings& lhs,
                          const RadarSiteTypePaletteSettings& rhs);

private:
   class Impl;
   std::unique_ptr<Impl> p;
};

} // namespace scwx::qt::settings
