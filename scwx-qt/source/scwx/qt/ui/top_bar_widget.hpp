#pragma once

#include <scwx/qt/types/map_types.hpp>
#include <scwx/qt/types/radar_site_types.hpp>

#include <cstdint>
#include <memory>

#include <QHBoxLayout>
#include <QWidget>

namespace scwx
{
namespace qt
{
namespace ui
{

class TopBarWidgetImpl;

/**
 * @brief A compact, presentation-only status strip mounted in the native
 * menu bar's corner, showing the active pane's radar site/location/status,
 * VCP, and the current LIVE/ARCHIVE state (the application name itself is
 * intentionally omitted -- the window title bar already shows it, and
 * corner-widget width is scarce). Also hosts (but does not own) the
 * existing AlertBadgeWidget instance.
 *
 * TopBarWidget holds no radar, timeline, alert, map, or settings state of
 * its own -- all displayed information is pushed in by the owner
 * (MainWindowImpl), which remains the single source of truth.
 */
class TopBarWidget : public QWidget
{
   Q_OBJECT
   Q_DISABLE_COPY_MOVE(TopBarWidget)

public:
   explicit TopBarWidget(QWidget* parent = nullptr);
   ~TopBarWidget() override;

   /**
    * @brief The layout into which additional widgets (e.g. the existing
    * AlertBadgeWidget) can be appended, following the same
    * expose-a-layout pattern as CollapsibleGroup::GetContentsLayout().
    */
   [[nodiscard]] QHBoxLayout* GetContentsLayout() const;

   /**
    * @brief Must be called by the owner after adding or removing widgets
    * in GetContentsLayout() (e.g. AlertBadgeWidget), so the menu bar
    * recalculates this widget's allotted space to match its new content.
    */
   void NotifyLayoutChanged();

   /**
    * @brief Updates the active-pane radar site/location/status display.
    */
   void SetSiteInfo(const QString&          siteId,
                    const QString&          location,
                    types::RadarSiteStatus status);

   /**
    * @brief Clears the radar site display to a clean empty state (e.g. no
    * pane is currently active).
    */
   void ClearSiteInfo();

   /**
    * @brief Updates the active-pane VCP (Volume Coverage Pattern) display.
    */
   void SetVcp(std::uint16_t vcp, const QString& description);

   /**
    * @brief Clears the VCP display (e.g. no pane is currently active).
    */
   void ClearVcp();

public slots:
   void UpdateLiveState(types::MapTime viewType);

signals:
   /**
    * @brief Emitted when the user clicks the radar site/location display.
    * The owner is responsible for showing a site selector (e.g. the radar
    * site quick-switch popover, anchored at this widget).
    */
   void SiteInfoClicked();

   /**
    * @brief Emitted when the user clicks the home button. The owner is
    * responsible for jumping the active pane to the configured default
    * radar site -- this replaces the former toolbox radarSiteHomeButton,
    * which is hidden now that this is its one entry point.
    */
   void HomeRequested();

private:
   std::unique_ptr<TopBarWidgetImpl> p;
};

} // namespace ui
} // namespace qt
} // namespace scwx
