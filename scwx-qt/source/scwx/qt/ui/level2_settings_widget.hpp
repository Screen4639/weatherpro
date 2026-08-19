#pragma once

#include <scwx/qt/map/map_widget.hpp>

#include <optional>

namespace scwx
{
namespace qt
{
namespace ui
{

class Level2SettingsWidgetImpl;

class Level2SettingsWidget : public QWidget
{
   Q_OBJECT

public:
   explicit Level2SettingsWidget(QWidget* parent = nullptr);
   ~Level2SettingsWidget();

   bool event(QEvent* event) override;
   void showEvent(QShowEvent* event) override;

   void UpdateElevationSelection(float elevation);
   void UpdateIncomingElevation(std::optional<float> incomingElevation);
   void UpdateSettings(map::MapWidget* activeMap);
   void UpdateThreshold(map::MapWidget* activeMap);

   /**
    * @brief Updates the appearance trigger's adjusted-state indicator.
    *
    * @param [in] isAdjusted Whether the active pane/product's appearance
    * currently differs from its identity defaults.
    */
   void UpdateAppearanceIndicator(bool isAdjusted);

   /**
    * @brief Updates the palette trigger's non-default-state indicator.
    *
    * @param [in] isCustom Whether the active pane/product's palette
    * currently differs from its built-in default file.
    */
   void UpdatePaletteIndicator(bool isCustom);

signals:
   void ElevationSelected(float elevation);
   void ThresholdChanged(std::optional<float> threshold);
   void OpenAppearancePopover();
   void OpenPalettePopover();

private:
   std::shared_ptr<Level2SettingsWidgetImpl> p;
};

} // namespace ui
} // namespace qt
} // namespace scwx
