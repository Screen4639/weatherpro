#include <scwx/qt/ui/radar_toolbox_rail_widget.hpp>

#include <QIcon>
#include <QToolButton>
#include <QVBoxLayout>

namespace scwx
{
namespace qt
{
namespace ui
{

class RadarToolboxRailWidgetImpl
{
public:
   explicit RadarToolboxRailWidgetImpl(RadarToolboxRailWidget* self) :
       self_ {self}
   {
      auto* layout = new QVBoxLayout(self_);
      layout->setContentsMargins(2, 4, 2, 4);
      layout->setSpacing(2);

      productsButton_ = MakeButton(
         QStringLiteral(":/res/icons/font-awesome-6/square-caret-down-regular.svg"),
         QObject::tr("Products"),
         QObject::tr("Show radar product/elevation selection"));
      productsButton_->setCheckable(true);
      layout->addWidget(productsButton_);

      mapButton_ =
         MakeButton(QStringLiteral(":/res/icons/font-awesome-6/earth-americas-solid.svg"),
                    QObject::tr("Map"),
                    QObject::tr("Show map style/behavior settings"));
      mapButton_->setCheckable(true);
      layout->addWidget(mapButton_);

      // Manual "exclusive but optional" handling: QtWidgets' QButtonGroup
      // only supports a plain all-or-nothing `exclusive` bool -- the
      // ExclusionPolicy/"optional" concept (re-clicking the active button
      // is allowed to uncheck it) is a QML/Quick-Controls-only API, not
      // available here. Connecting to clicked() (fired only on real user
      // interaction, never on a programmatic setChecked()) and manually
      // unchecking the sibling reproduces the same two-page-accordion
      // behavior without a feedback loop.
      QObject::connect(productsButton_,
                       &QToolButton::clicked,
                       self_,
                       [this](bool checked)
                       {
                          if (checked)
                          {
                             mapButton_->setChecked(false);
                          }
                          Q_EMIT self_->ProductsPageToggled(checked);
                       });
      QObject::connect(mapButton_,
                       &QToolButton::clicked,
                       self_,
                       [this](bool checked)
                       {
                          if (checked)
                          {
                             productsButton_->setChecked(false);
                          }
                          Q_EMIT self_->MapPageToggled(checked);
                       });

      layout->addSpacing(6);

      layersButton_ =
         MakeButton(QStringLiteral(":/res/icons/font-awesome-6/layer-group-solid.svg"),
                    QObject::tr("Layers"),
                    QObject::tr("Manage map layers"));
      layout->addWidget(layersButton_);
      QObject::connect(layersButton_,
                       &QToolButton::clicked,
                       self_,
                       &RadarToolboxRailWidget::LayersRequested);

      toolsButton_ = MakeButton(QStringLiteral(":/res/icons/font-awesome-6/briefcase-solid.svg"),
                                QObject::tr("Tools"),
                                QObject::tr("Placefile and marker tools"));
      toolsButton_->setPopupMode(QToolButton::InstantPopup);
      layout->addWidget(toolsButton_);

      alertsButton_ =
         MakeButton(QStringLiteral(":/res/icons/font-awesome-6/book-solid.svg"),
                    QObject::tr("Alerts"),
                    QObject::tr("Show active alerts"));
      layout->addWidget(alertsButton_);
      QObject::connect(alertsButton_,
                       &QToolButton::clicked,
                       self_,
                       &RadarToolboxRailWidget::AlertsRequested);

      layout->addStretch(1);

      settingsButton_ =
         MakeButton(QStringLiteral(":/res/icons/font-awesome-6/gears-solid.svg"),
                    QObject::tr("Settings"),
                    QObject::tr("Open settings"));
      layout->addWidget(settingsButton_);
      QObject::connect(settingsButton_,
                       &QToolButton::clicked,
                       self_,
                       &RadarToolboxRailWidget::SettingsRequested);
   }

   QToolButton* MakeButton(const QString& iconPath,
                           const QString& text,
                           const QString& toolTip) const
   {
      auto* button = new QToolButton(self_);
      button->setIcon(QIcon(iconPath));
      button->setText(text);
      button->setToolTip(toolTip);
      button->setToolButtonStyle(Qt::ToolButtonIconOnly);
      button->setAutoRaise(true);
      return button;
   }

   RadarToolboxRailWidget* self_;

   QToolButton* productsButton_ {};
   QToolButton* mapButton_ {};
   QToolButton* layersButton_ {};
   QToolButton* toolsButton_ {};
   QToolButton* alertsButton_ {};
   QToolButton* settingsButton_ {};
};

RadarToolboxRailWidget::RadarToolboxRailWidget(QWidget* parent) :
    QWidget(parent), p {std::make_unique<RadarToolboxRailWidgetImpl>(this)}
{
}

RadarToolboxRailWidget::~RadarToolboxRailWidget() = default;

QToolButton* RadarToolboxRailWidget::ToolsButton() const
{
   return p->toolsButton_;
}

} // namespace ui
} // namespace qt
} // namespace scwx
