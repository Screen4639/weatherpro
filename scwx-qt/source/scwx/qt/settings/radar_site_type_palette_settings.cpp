#include <scwx/qt/settings/radar_site_type_palette_settings.hpp>
#include <scwx/qt/util/color.hpp>

#include <boost/gil.hpp>
#include <boost/unordered/unordered_flat_map.hpp>

namespace scwx::qt::settings
{

static const std::string logPrefix_ =
   "scwx::qt::settings::radar_site_type_palette_settings";

static const boost::unordered_flat_map<types::RadarType,
                                       std::tuple<boost::gil::rgba8_pixel_t,
                                                  boost::gil::rgba8_pixel_t,
                                                  boost::gil::rgba8_pixel_t>>
   kDefaultRadarSiteTypeButtonColors_ {
      // Colors: Button, Hover, Active
      // Hues kept well-separated on the color wheel (grey/neutral, ~45,
      // ~215, ~280, ~320) so adjacent types never look close to the same.
      {types::RadarType::WSR88D, // Grey (NEXRAD, long-range)
       {{170, 170, 170, 102}, {100, 100, 100, 255}, {80, 80, 80, 255}}},
      {types::RadarType::TDWR, // Yellow/orange (short-range, terminal)
       {{250, 150, 40, 102}, {150, 90, 24, 255}, {150, 70, 9, 255}}},
      {types::RadarType::FAA, // Blue (short-range, airport surveillance)
       {{60, 130, 250, 102}, {35, 78, 150, 255}, {9, 60, 150, 255}}},
      {types::RadarType::Research, // Purple (non-federal/research)
       {{180, 90, 250, 102}, {108, 54, 150, 255}, {90, 30, 150, 255}}},
      {types::RadarType::Unknown, // Magenta/pink
       {{250, 60, 200, 102}, {150, 35, 120, 255}, {150, 9, 110, 255}}},
   };

class RadarSiteTypePaletteSettings::Impl
{
public:
   explicit Impl(types::RadarType type) : type_ {type}
   {
      SetDefaultButtonData();
   }

   ~Impl()                       = default;
   Impl(const Impl&)             = delete;
   Impl& operator=(const Impl&)  = delete;
   Impl(const Impl&&)            = delete;
   Impl& operator=(const Impl&&) = delete;

   void SetDefaultButtonData();

   types::RadarType type_;

   ButtonSettings button_ {"button"};
};

RadarSiteTypePaletteSettings::RadarSiteTypePaletteSettings(
   types::RadarType type) :
    SettingsCategory(types::GetRadarTypeName(type)), p(std::make_unique<Impl>(type))
{
   RegisterSubcategory(p->button_);

   SetDefaults();
}

RadarSiteTypePaletteSettings::~RadarSiteTypePaletteSettings() = default;

RadarSiteTypePaletteSettings::RadarSiteTypePaletteSettings(
   RadarSiteTypePaletteSettings&&) noexcept = default;
RadarSiteTypePaletteSettings& RadarSiteTypePaletteSettings::operator=(
   RadarSiteTypePaletteSettings&&) noexcept = default;

ButtonSettings& RadarSiteTypePaletteSettings::button() const
{
   return p->button_;
}

void RadarSiteTypePaletteSettings::Impl::SetDefaultButtonData()
{
   auto& defaultColors = kDefaultRadarSiteTypeButtonColors_.at(type_);

   button_.button_color().SetDefault(
      util::color::ToArgbString(std::get<0>(defaultColors)));
   button_.hover_color().SetDefault(
      util::color::ToArgbString(std::get<1>(defaultColors)));
   button_.active_color().SetDefault(
      util::color::ToArgbString(std::get<2>(defaultColors)));
}

bool operator==(const RadarSiteTypePaletteSettings& lhs,
                const RadarSiteTypePaletteSettings& rhs)
{
   return (lhs.p->button_ == rhs.p->button_);
}

} // namespace scwx::qt::settings
