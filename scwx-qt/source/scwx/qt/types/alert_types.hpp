#pragma once

#include <scwx/qt/types/text_event_key.hpp>
#include <scwx/awips/impact_based_warnings.hpp>
#include <scwx/awips/phenomenon.hpp>
#include <scwx/common/geographic.hpp>
#include <scwx/util/iterator.hpp>

#include <string>
#include <vector>

namespace scwx
{
namespace qt
{
namespace types
{

enum class AlertAction
{
   Go,
   View,
   Unknown
};
typedef scwx::util::Iterator<AlertAction, AlertAction::Go, AlertAction::View>
   AlertActionIterator;

AlertAction GetAlertAction(const std::string& name);
std::string GetAlertActionName(AlertAction alertAction);

const std::vector<awips::Phenomenon>& GetAlertAudioPhenomena();

/**
 * @brief A compact, read-only snapshot of a single active alert, for
 * lightweight surfaces (e.g. the alert badge popover) that want to show a
 * short list without holding a live view onto AlertModel/AlertProxyModel.
 */
struct AlertSummary
{
   TextEventKey                key;
   std::string                 description; ///< e.g. "Tornado Warning - OK"
   common::Coordinate          centroid;
   awips::ibw::ThreatCategory  threatCategory {awips::ibw::ThreatCategory::Base};
};

} // namespace types
} // namespace qt
} // namespace scwx
