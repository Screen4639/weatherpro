#pragma once

#include <memory>

#include <QToolButton>

namespace scwx
{
namespace qt
{
namespace ui
{

class AlertDockWidget;
class AlertBadgeWidgetImpl;

/**
 * @brief A small, always-in-place status bar indicator showing the current
 * active alert count, severity-tinted, that renders nothing when the count
 * is zero. Clicking it opens a compact popover subset of AlertDockWidget's
 * list (its exact active-alert data, snapshotted -- not reimplemented); the
 * full dock remains available, unchanged, for pinned-open use.
 */
class AlertBadgeWidget : public QToolButton
{
   Q_OBJECT
   Q_DISABLE_COPY_MOVE(AlertBadgeWidget)

public:
   explicit AlertBadgeWidget(AlertDockWidget* alertDockWidget,
                             QWidget*          parent = nullptr);
   ~AlertBadgeWidget() override;

signals:
   /**
    * @brief Emitted when the user picks "Go" on a popover row, matching
    * AlertDockWidget::MoveMap's meaning (center the map on this alert).
    */
   void MoveMap(double latitude, double longitude);

private:
   std::shared_ptr<AlertBadgeWidgetImpl> p;
};

} // namespace ui
} // namespace qt
} // namespace scwx
