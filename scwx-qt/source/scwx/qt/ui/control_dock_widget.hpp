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

class ControlDockWidgetImpl;

/**
 * @brief A compact, presentation-only row of contextual-control buttons
 * (Site, Product, Palette, Appearance, Layers, Tools, Settings), hosted
 * above the timeline in the bottom control dock. Owns no radar/map/settings
 * state -- clicking a button emits a request signal (or, for Tools, exposes
 * the button so the owner can attach an existing QMenu), and the owner
 * (MainWindowImpl) is responsible for showing the corresponding existing
 * dialog/popover for the active pane.
 */
class ControlDockWidget : public QWidget
{
   Q_OBJECT
   Q_DISABLE_COPY_MOVE(ControlDockWidget)

public:
   explicit ControlDockWidget(QWidget* parent = nullptr);
   ~ControlDockWidget() override;

   /**
    * @brief The Tools button, exposed so the owner can attach an existing
    * QMenu (Placefile Manager / Marker Manager, etc.) directly.
    */
   [[nodiscard]] QToolButton* ToolsButton() const;

signals:
   void SiteRequested();
   void ProductRequested();
   void PaletteRequested();
   void AppearanceRequested();
   void LayersRequested();
   void SettingsRequested();

private:
   std::unique_ptr<ControlDockWidgetImpl> p;
};

} // namespace ui
} // namespace qt
} // namespace scwx
