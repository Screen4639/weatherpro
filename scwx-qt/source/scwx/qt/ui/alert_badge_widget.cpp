#include <scwx/qt/ui/alert_badge_widget.hpp>
#include <scwx/qt/types/alert_types.hpp>
#include <scwx/qt/ui/alert_dock_widget.hpp>
#include <scwx/awips/impact_based_warnings.hpp>
#include <scwx/common/geographic.hpp>

#include <array>
#include <vector>

#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPoint>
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
// Enough for a "what's going on" glance without turning the popover into a
// scrollable list -- the full dock is one click away for anything beyond
// this.
constexpr std::size_t kMaxPopoverRows_ = 8;
} // namespace

class AlertBadgeWidgetImpl : public QObject
{
   Q_OBJECT

public:
   explicit AlertBadgeWidgetImpl(AlertBadgeWidget* self,
                                 AlertDockWidget*  alertDockWidget) :
       self_ {self}, alertDockWidget_ {alertDockWidget}
   {
      self_->setToolButtonStyle(Qt::ToolButtonTextOnly);
      self_->setAutoRaise(true);
      self_->setToolTip(QObject::tr("Active alerts"));

      popover_ = new QWidget(self_);
      popover_->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);

      auto* layout = new QVBoxLayout(popover_);

      auto* headerLayout = new QHBoxLayout();
      titleLabel_ = new QLabel(QObject::tr("Active Alerts"), popover_);
      QFont titleFont = titleLabel_->font();
      titleFont.setBold(true);
      titleLabel_->setFont(titleFont);
      headerLayout->addWidget(titleLabel_);

      countLabel_ = new QLabel(popover_);
      countLabel_->setStyleSheet(QStringLiteral("color: palette(mid);"));
      headerLayout->addWidget(countLabel_);

      headerLayout->addStretch(1);

      // Alerts are always current (unlike the radar imagery, they are not
      // subject to the live/archive view toggle), so a static "LIVE" pill
      // -- matching TopBarWidget's own LIVE styling -- is an accurate,
      // not aspirational, indicator here.
      liveLabel_ = new QLabel(QObject::tr("LIVE"), popover_);
      liveLabel_->setStyleSheet(
         QStringLiteral("color: #2ecc71; font-weight: bold;"));
      headerLayout->addWidget(liveLabel_);

      layout->addLayout(headerLayout);

      rowsContainer_ = new QWidget(popover_);
      rowsLayout_    = new QVBoxLayout(rowsContainer_);
      rowsLayout_->setContentsMargins(0, 0, 0, 0);
      layout->addWidget(rowsContainer_);

      auto* separator = new QFrame(popover_);
      separator->setFrameShape(QFrame::Shape::HLine);
      separator->setFrameShadow(QFrame::Shadow::Sunken);
      layout->addWidget(separator);

      viewAllButton_ = new QPushButton(QObject::tr("View All..."), popover_);
      layout->addWidget(viewAllButton_);

      QObject::connect(self_,
                       &QToolButton::clicked,
                       this,
                       &AlertBadgeWidgetImpl::ShowPopover);
      QObject::connect(viewAllButton_,
                       &QPushButton::clicked,
                       this,
                       [this]()
                       {
                          popover_->hide();
                          alertDockWidget_->show();
                          alertDockWidget_->raise();
                       });
      QObject::connect(alertDockWidget_,
                       &AlertDockWidget::ActiveAlertsChanged,
                       this,
                       &AlertBadgeWidgetImpl::Refresh);

      Refresh();
   }
   ~AlertBadgeWidgetImpl() override = default;

   void Refresh()
   {
      const int count = alertDockWidget_->ActiveAlertCount();

      self_->setVisible(count > 0);
      self_->setText(QString::number(count));
      countLabel_->setText(
         count == 1 ? QObject::tr("1 active") :
                      QObject::tr("%1 active").arg(count));

      const awips::ibw::ThreatCategory maxCategory =
         alertDockWidget_->MaxActiveThreatCategory();

      const char* style = "";
      if (maxCategory >= awips::ibw::ThreatCategory::Destructive)
      {
         style = "QToolButton { background-color: #b3261e; color: white; "
                 "font-weight: bold; padding: 2px 6px; }";
      }
      else if (maxCategory >= awips::ibw::ThreatCategory::Considerable)
      {
         style = "QToolButton { background-color: #c47f17; color: white; "
                 "font-weight: bold; padding: 2px 6px; }";
      }
      else
      {
         style = "QToolButton { font-weight: bold; padding: 2px 6px; }";
      }
      self_->setStyleSheet(QString::fromUtf8(style));
   }

   void ShowPopover()
   {
      QLayoutItem* item;
      while ((item = rowsLayout_->takeAt(0)) != nullptr)
      {
         delete item->widget();
         delete item;
      }

      const std::vector<types::AlertSummary> summaries =
         alertDockWidget_->ActiveAlertSummaries(kMaxPopoverRows_);

      auto addRow = [this](const types::AlertSummary& summary)
      {
         auto* button =
            new QPushButton(QString::fromStdString(summary.description),
                            rowsContainer_);
         button->setFlat(true);
         button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
         rowsLayout_->addWidget(button);

         const common::Coordinate centroid = summary.centroid;
         QObject::connect(button,
                          &QPushButton::clicked,
                          this,
                          [this, centroid]()
                          {
                             popover_->hide();
                             Q_EMIT self_->MoveMap(centroid.latitude_,
                                                   centroid.longitude_);
                          });
      };

      // Grouped by severity tier, most severe first -- matching the
      // reference-app popover's categorized layout. Uses the existing
      // per-summary threatCategory (already populated by
      // AlertDockWidget::ActiveAlertSummaries, no new plumbing) and the
      // existing awips::ibw::GetThreatCategoryName helper for consistent
      // labels with the rest of the app.
      static constexpr std::array kSeverityTiers_ {
         awips::ibw::ThreatCategory::Catastrophic,
         awips::ibw::ThreatCategory::Destructive,
         awips::ibw::ThreatCategory::Considerable,
         awips::ibw::ThreatCategory::Significant,
         awips::ibw::ThreatCategory::Base,
         awips::ibw::ThreatCategory::Unknown};

      for (const awips::ibw::ThreatCategory tier : kSeverityTiers_)
      {
         bool tierHeaderAdded = false;

         for (const auto& summary : summaries)
         {
            if (summary.threatCategory != tier)
            {
               continue;
            }

            if (!tierHeaderAdded)
            {
               auto* tierLabel = new QLabel(
                  QString::fromStdString(
                     awips::ibw::GetThreatCategoryName(tier))
                     .toUpper(),
                  rowsContainer_);
               tierLabel->setStyleSheet(
                  QStringLiteral("color: palette(mid); font-weight: bold;"));
               rowsLayout_->addWidget(tierLabel);
               tierHeaderAdded = true;
            }

            addRow(summary);
         }
      }

      popover_->adjustSize();
      // Anchored below the badge -- the badge now lives in the top bar,
      // near the top of the window, so opening upward (the prior
      // status-bar-anchored behavior) would push the popover off-screen.
      popover_->move(self_->mapToGlobal(QPoint(0, self_->height())));
      popover_->show();
   }

   AlertBadgeWidget* self_;
   AlertDockWidget*  alertDockWidget_;

   QWidget*     popover_ {};
   QLabel*      titleLabel_ {};
   QLabel*      countLabel_ {};
   QLabel*      liveLabel_ {};
   QWidget*     rowsContainer_ {};
   QVBoxLayout* rowsLayout_ {};
   QPushButton* viewAllButton_ {};
};

AlertBadgeWidget::AlertBadgeWidget(AlertDockWidget* alertDockWidget,
                                   QWidget*          parent) :
    QToolButton(parent),
    p {std::make_shared<AlertBadgeWidgetImpl>(this, alertDockWidget)}
{
}

AlertBadgeWidget::~AlertBadgeWidget() = default;

} // namespace ui
} // namespace qt
} // namespace scwx

#include "alert_badge_widget.moc"
