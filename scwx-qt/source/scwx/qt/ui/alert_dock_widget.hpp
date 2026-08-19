#pragma once

#include <scwx/qt/types/alert_types.hpp>
#include <scwx/qt/types/text_event_key.hpp>

#include <vector>

#include <QDockWidget>

namespace Ui
{
class AlertDockWidget;
}

namespace scwx
{
namespace qt
{
namespace ui
{

class AlertDockWidgetImpl;

class AlertDockWidget : public QDockWidget
{
   Q_OBJECT

public:
   explicit AlertDockWidget(QWidget* parent = nullptr);
   ~AlertDockWidget();

   /**
    * @brief Number of alerts currently passing the dock's active-alerts
    * filter (i.e. what the dock's own list is showing right now).
    */
   [[nodiscard]] int ActiveAlertCount() const;

   /**
    * @brief The highest threat category among all alerts currently passing
    * the dock's active-alerts filter (Base if there are no active alerts).
    */
   [[nodiscard]] awips::ibw::ThreatCategory MaxActiveThreatCategory() const;

   /**
    * @brief A snapshot of up to maxCount active alerts, in the dock's
    * current sort order -- for lightweight surfaces (e.g. the alert badge
    * popover) that want a short list without holding a live view onto the
    * dock's model.
    */
   [[nodiscard]] std::vector<types::AlertSummary>
   ActiveAlertSummaries(std::size_t maxCount) const;

protected:
   void showEvent(QShowEvent*) override;

signals:
   void MoveMap(double latitude, double longitude);

   /**
    * @brief Emitted whenever the set of alerts passing the active-alerts
    * filter changes (count and/or membership).
    */
   void ActiveAlertsChanged();

public slots:
   void HandleMapUpdate(double latitude, double longitude);
   void SelectAlert(const types::TextEventKey& key);

private:
   friend class AlertDockWidgetImpl;
   std::unique_ptr<AlertDockWidgetImpl> p;
   Ui::AlertDockWidget*                 ui;
};

} // namespace ui
} // namespace qt
} // namespace scwx
