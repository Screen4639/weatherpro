#include <scwx/qt/ui/alert_badge_widget.hpp>
#include <scwx/qt/types/alert_types.hpp>
#include <scwx/qt/ui/alert_dock_widget.hpp>
#include <scwx/common/geographic.hpp>

#include <vector>

#include <QFrame>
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

      titleLabel_ = new QLabel(QObject::tr("Active Alerts"), popover_);
      layout->addWidget(titleLabel_);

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

      for (const auto& summary : summaries)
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
      }

      popover_->adjustSize();
      popover_->move(
         self_->mapToGlobal(QPoint(0, -popover_->sizeHint().height())));
      popover_->show();
   }

   AlertBadgeWidget* self_;
   AlertDockWidget*  alertDockWidget_;

   QWidget*     popover_ {};
   QLabel*      titleLabel_ {};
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
