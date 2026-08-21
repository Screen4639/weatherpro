#pragma once

#include <memory>

#include <QWidget>

class QToolButton;

namespace scwx
{
namespace qt
{
namespace ui
{

class RadarToolboxRailWidgetImpl;

/**
 * @brief A compact, presentation-only, icon-only vertical rail hosted
 * inside the existing radarToolboxDock, alongside the (unchanged)
 * scrollable toolbox content. Owns no radar/map/settings state.
 *
 * "Products" and "Map" are checkable, mutually-exclusive-but-optional page
 * buttons (re-clicking the active one unchecks it) -- the owner is
 * responsible for expanding/collapsing the corresponding existing
 * CollapsibleGroup in response, via ProductsPageToggled/MapPageToggled.
 * "Layers", "Tools", "Alerts", and "Settings" are momentary buttons that
 * fire a request signal (or, for Tools, expose the button so the owner can
 * attach an existing QMenu), mirroring ControlDockWidget's own pattern.
 */
class RadarToolboxRailWidget : public QWidget
{
   Q_OBJECT
   Q_DISABLE_COPY_MOVE(RadarToolboxRailWidget)

public:
   explicit RadarToolboxRailWidget(QWidget* parent = nullptr);
   ~RadarToolboxRailWidget() override;

   /**
    * @brief The Tools button, exposed so the owner can attach an existing
    * QMenu (Placefile Manager / Marker Manager, etc.) directly.
    */
   [[nodiscard]] QToolButton* ToolsButton() const;

signals:
   void ProductsPageToggled(bool checked);
   void MapPageToggled(bool checked);
   void LayersRequested();
   void AlertsRequested();
   void SettingsRequested();

private:
   std::unique_ptr<RadarToolboxRailWidgetImpl> p;
};

} // namespace ui
} // namespace qt
} // namespace scwx
