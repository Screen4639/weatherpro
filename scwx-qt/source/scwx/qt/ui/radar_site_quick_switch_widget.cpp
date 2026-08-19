#include <scwx/qt/ui/radar_site_quick_switch_widget.hpp>
#include <scwx/qt/config/radar_site.hpp>
#include <scwx/qt/manager/position_manager.hpp>
#include <scwx/qt/model/radar_site_model.hpp>

#include <algorithm>
#include <vector>

#include <QFrame>
#include <QGeoPositionInfo>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace scwx
{
namespace qt
{
namespace ui
{

namespace
{
// Enough to be useful without turning the popover into a scrollable list --
// NEXRAD site spacing means a handful of nearby options is already the
// practical ceiling for a "just pick one" quick-switch.
constexpr std::size_t kMaxNearest_ = 6;

void ClearLayout(QLayout* layout)
{
   QLayoutItem* item;
   while ((item = layout->takeAt(0)) != nullptr)
   {
      delete item->widget();
      delete item;
   }
}
} // namespace

class RadarSiteQuickSwitchWidgetImpl : public QObject
{
   Q_OBJECT

public:
   explicit RadarSiteQuickSwitchWidgetImpl(RadarSiteQuickSwitchWidget* self) :
       self_ {self}
   {
      auto* layout = new QVBoxLayout(self);

      titleLabel_ = new QLabel(tr("Radar Site"), self);
      layout->addWidget(titleLabel_);

      nearestLabel_ = new QLabel(tr("Nearest"), self);
      layout->addWidget(nearestLabel_);
      nearestContainer_ = new QWidget(self);
      nearestLayout_    = new QVBoxLayout(nearestContainer_);
      nearestLayout_->setContentsMargins(0, 0, 0, 0);
      layout->addWidget(nearestContainer_);

      favoritesSeparator_ = new QFrame(self);
      favoritesSeparator_->setFrameShape(QFrame::Shape::HLine);
      favoritesSeparator_->setFrameShadow(QFrame::Shadow::Sunken);
      layout->addWidget(favoritesSeparator_);

      favoritesLabel_ = new QLabel(tr("Favorites"), self);
      layout->addWidget(favoritesLabel_);
      favoritesContainer_ = new QWidget(self);
      favoritesLayout_    = new QVBoxLayout(favoritesContainer_);
      favoritesLayout_->setContentsMargins(0, 0, 0, 0);
      layout->addWidget(favoritesContainer_);

      auto* separator = new QFrame(self);
      separator->setFrameShape(QFrame::Shape::HLine);
      separator->setFrameShadow(QFrame::Shadow::Sunken);
      layout->addWidget(separator);

      moreButton_ = new QPushButton(tr("More..."), self);
      layout->addWidget(moreButton_);

      connect(moreButton_,
              &QPushButton::clicked,
              this,
              [this]()
              {
                 self_->hide();
                 Q_EMIT self_->MoreRequested();
              });
   }
   ~RadarSiteQuickSwitchWidgetImpl() override = default;

   QPushButton* AddRow(QVBoxLayout* container, const std::string& siteId)
   {
      auto site = config::RadarSite::Get(siteId);
      auto text = QString("%1  -  %2")
                     .arg(QString::fromStdString(siteId))
                     .arg(QString::fromStdString(site->location_name()));

      auto* button = new QPushButton(text, self_);
      button->setFlat(true);
      button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
      container->addWidget(button);

      connect(button,
              &QPushButton::clicked,
              this,
              [this, siteId]()
              {
                 self_->hide();
                 Q_EMIT self_->SiteSelected(siteId);
              });

      return button;
   }

   void ShowFor(const std::string& currentSiteId)
   {
      ClearLayout(nearestLayout_);
      ClearLayout(favoritesLayout_);

      // Prefer GPS position (when location tracking is enabled and has a
      // fix) over the active map's center -- this is the gap this widget
      // exists to close; the map-center fallback keeps the list useful for
      // anyone not using GPS tracking.
      double latitude  = referenceLatitude_;
      double longitude = referenceLongitude_;

      auto positionManager = manager::PositionManager::Instance();
      if (positionManager->IsLocationTracked())
      {
         QGeoPositionInfo position = positionManager->position();
         if (position.isValid())
         {
            latitude  = position.coordinate().latitude();
            longitude = position.coordinate().longitude();
         }
      }

      auto radarSiteModel = model::RadarSiteModel::Instance();
      radarSiteModel->HandleMapUpdate(latitude, longitude);

      std::vector<std::shared_ptr<config::RadarSite>> sites =
         config::RadarSite::GetAll();

      std::erase_if(sites,
                    [&currentSiteId](const auto& site)
                    { return site->id() == currentSiteId; });

      std::ranges::sort(sites,
                        [&radarSiteModel](const auto& a, const auto& b)
                        {
                           return radarSiteModel->Distance(a->id()) <
                                  radarSiteModel->Distance(b->id());
                        });

      const std::size_t nearestCount = std::min(kMaxNearest_, sites.size());
      for (std::size_t i = 0; i < nearestCount; ++i)
      {
         const std::string& siteId = sites[i]->id();
         QPushButton*        button = AddRow(nearestLayout_, siteId);
         button->setText(button->text() + "  (" +
                         radarSiteModel->DistanceText(siteId) + ")");
      }
      nearestLabel_->setVisible(nearestCount > 0);

      std::vector<std::string> favorites {};
      for (const std::string& siteId : radarSiteModel->presets())
      {
         favorites.push_back(siteId);
      }
      std::ranges::sort(favorites);

      for (const std::string& siteId : favorites)
      {
         AddRow(favoritesLayout_, siteId);
      }

      const bool hasFavorites = !favorites.empty();
      favoritesLabel_->setVisible(hasFavorites);
      favoritesContainer_->setVisible(hasFavorites);
      favoritesSeparator_->setVisible(hasFavorites);
   }

   RadarSiteQuickSwitchWidget* self_;

   double referenceLatitude_ {};
   double referenceLongitude_ {};

   QLabel*      titleLabel_ {};
   QLabel*      nearestLabel_ {};
   QWidget*     nearestContainer_ {};
   QVBoxLayout* nearestLayout_ {};
   QFrame*      favoritesSeparator_ {};
   QLabel*      favoritesLabel_ {};
   QWidget*     favoritesContainer_ {};
   QVBoxLayout* favoritesLayout_ {};
   QPushButton* moreButton_ {};
};

RadarSiteQuickSwitchWidget::RadarSiteQuickSwitchWidget(QWidget* parent) :
    QWidget(parent), p {std::make_shared<RadarSiteQuickSwitchWidgetImpl>(this)}
{
   setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
}

RadarSiteQuickSwitchWidget::~RadarSiteQuickSwitchWidget() = default;

void RadarSiteQuickSwitchWidget::SetReferenceCoordinate(double latitude,
                                                        double longitude)
{
   p->referenceLatitude_  = latitude;
   p->referenceLongitude_ = longitude;
}

void RadarSiteQuickSwitchWidget::ShowFor(const std::string& currentSiteId,
                                         const QPoint&       globalPos)
{
   p->ShowFor(currentSiteId);
   adjustSize();
   move(globalPos);
   show();
}

} // namespace ui
} // namespace qt
} // namespace scwx

#include "radar_site_quick_switch_widget.moc"
