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

class RadarSiteQuickSwitchWidgetImpl;

/**
 * @brief A small, transient popover offering fast radar-site selection:
 * the nearest sites to the user (GPS position when location tracking is
 * enabled, otherwise the active map's center) and the user's starred
 * favorites, plus an escape hatch to the full radar site dialog for
 * search/precision selection.
 *
 * Selection does not apply anything directly -- the owner is responsible
 * for routing the chosen site through the existing view-link-aware
 * selection path (SiteSelected signal), matching how the former presets
 * menu and the radar site dialog both hand off selection to the owner.
 */
class RadarSiteQuickSwitchWidget : public QWidget
{
   Q_OBJECT
   Q_DISABLE_COPY_MOVE(RadarSiteQuickSwitchWidget)

public:
   explicit RadarSiteQuickSwitchWidget(QWidget* parent = nullptr);
   ~RadarSiteQuickSwitchWidget() override;

   /**
    * @brief Caches the active map's center, used as the "nearest" reference
    * point whenever GPS location tracking is not enabled/available. Cheap
    * to call frequently (e.g. on every map move).
    */
   void SetReferenceCoordinate(double latitude, double longitude);

   /**
    * @brief Populates the popover's Nearest/Favorites lists and shows it,
    * anchored just below the given global point.
    *
    * @param [in] currentSiteId Site ID to exclude from the Nearest list
    * (there is no value in suggesting the site already being viewed).
    * @param [in] globalPos Position to anchor the popover to.
    */
   void ShowFor(const std::string& currentSiteId, const QPoint& globalPos);

signals:
   /**
    * @brief Emitted when the user picks a site from either list. The
    * popover hides itself; the owner is responsible for actually applying
    * the selection.
    */
   void SiteSelected(const std::string& siteId);

   /**
    * @brief Emitted when the user requests the full radar site dialog
    * (e.g. to search by name/state or browse the complete list). The
    * popover hides itself; the owner is responsible for showing the
    * dialog.
    */
   void MoreRequested();

private:
   std::shared_ptr<RadarSiteQuickSwitchWidgetImpl> p;
};

} // namespace ui
} // namespace qt
} // namespace scwx
