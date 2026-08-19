#pragma once

#include <memory>
#include <string>

#include <QPoint>
#include <QWidget>

namespace scwx
{
namespace qt
{
namespace ui
{

class PalettePickerWidgetImpl;

/**
 * @brief A small, transient popover showing a visual gradient preview of the
 * palette currently active for a given palette key, with a one-click revert
 * to the built-in default and an escape hatch to the full Settings ->
 * Palettes dialog for custom/imported files.
 *
 * Selections are applied immediately by writing directly to
 * PaletteSettings -- the active map's color table live-reloads via the
 * existing PaletteSettings::changed_signal() wiring already in MapWidget, so
 * this widget does not need (and does not hold) a reference to the map
 * itself. Auto-dismisses on outside click, matching AppearancePopoverWidget.
 */
class PalettePickerWidget : public QWidget
{
   Q_OBJECT
   Q_DISABLE_COPY_MOVE(PalettePickerWidget)

public:
   explicit PalettePickerWidget(QWidget* parent = nullptr);
   ~PalettePickerWidget() override;

   /**
    * @brief Populates the popover for the given palette key and shows it,
    * anchored just below the given global point.
    *
    * @param [in] key Palette key (e.g. "BR", "PHI2"); a no-op if empty.
    * @param [in] globalPos Position to anchor the popover to.
    */
   void ShowFor(const std::string& key, const QPoint& globalPos);

signals:
   /**
    * @brief Emitted after a palette selection has been applied (written to
    * PaletteSettings), so the owner can refresh any "current palette"
    * indicator.
    */
   void PaletteApplied();

   /**
    * @brief Emitted when the user requests the full Settings > Palettes
    * dialog (e.g. to browse/import a custom .pal file). The popover hides
    * itself; the owner is responsible for actually showing the dialog.
    */
   void MoreRequested();

private:
   std::shared_ptr<PalettePickerWidgetImpl> p;
};

} // namespace ui
} // namespace qt
} // namespace scwx
