#pragma once

#include <scwx/qt/map/map_widget.hpp>

#include <optional>

namespace scwx::qt::ui
{

class Level3SettingsWidgetImpl;

class Level3SettingsWidget : public QWidget
{
   Q_OBJECT
   Q_DISABLE_COPY_MOVE(Level3SettingsWidget)

public:
   explicit Level3SettingsWidget(QWidget* parent = nullptr);
   ~Level3SettingsWidget() override;

   bool UpdateThreshold(map::MapWidget* activeMap);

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
   void ThresholdChanged(std::optional<float> threshold);
   void OpenAppearancePopover();
   void OpenPalettePopover();

private:
   std::shared_ptr<Level3SettingsWidgetImpl> p;
};

} // namespace scwx::qt::ui
