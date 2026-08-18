#pragma once

#include <scwx/qt/types/appearance_values.hpp>

#include <memory>

#include <QPoint>
#include <QWidget>

namespace scwx
{
namespace qt
{
namespace ui
{

class AppearancePopoverWidgetImpl;

/**
 * @brief A small, transient popover exposing the four live, non-destructive
 * appearance controls (Intensity/Contrast/Brightness/Opacity) for the
 * currently targeted pane/product. Auto-dismisses on outside click. Holds
 * no pane reference itself -- the owner supplies/reads values via
 * SetAppearance()/AppearanceChanged().
 */
class AppearancePopoverWidget : public QWidget
{
   Q_OBJECT
   Q_DISABLE_COPY_MOVE(AppearancePopoverWidget)

public:
   explicit AppearancePopoverWidget(QWidget* parent = nullptr);
   ~AppearancePopoverWidget() override;

   /**
    * @brief Populates the popover's controls from the given values without
    * emitting AppearanceChanged.
    */
   void SetAppearance(const types::AppearanceValues& appearance);

   /**
    * @brief Shows the popover, anchored just below the given global point.
    */
   void ShowAt(const QPoint& globalPos);

signals:
   /**
    * @brief Emitted live as any control changes (slider drag, spin box
    * edit, or Reset) -- no separate Apply step.
    */
   void AppearanceChanged(types::AppearanceValues appearance);

private:
   std::shared_ptr<AppearancePopoverWidgetImpl> p;
};

} // namespace ui
} // namespace qt
} // namespace scwx
