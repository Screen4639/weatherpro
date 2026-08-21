#include <scwx/qt/ui/control_dock_widget.hpp>

#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QToolButton>

namespace scwx
{
namespace qt
{
namespace ui
{

class ControlDockWidgetImpl
{
public:
   explicit ControlDockWidgetImpl(ControlDockWidget* self) : self_ {self}
   {
      auto* layout = new QHBoxLayout(self_);
      layout->setContentsMargins(6, 4, 6, 4);
      layout->setSpacing(4);

      siteButton_ = MakeButton(QStringLiteral(":/res/icons/font-awesome-6/location-pin.svg"),
                               QObject::tr("Site"),
                               QObject::tr("Change radar site"));
      productButton_ =
         MakeButton(QStringLiteral(":/res/icons/font-awesome-6/square-caret-down-regular.svg"),
                    QObject::tr("Product"),
                    QObject::tr("Select radar product"));
      paletteButton_ =
         MakeButton(QStringLiteral(":/res/icons/font-awesome-6/palette-solid.svg"),
                    QObject::tr("Palette"),
                    QObject::tr("Choose color palette"));
      appearanceButton_ =
         MakeButton(QStringLiteral(":/res/icons/font-awesome-6/sliders-solid.svg"),
                    QObject::tr("Appearance"),
                    QObject::tr("Adjust display appearance"));
      layersButton_ =
         MakeButton(QStringLiteral(":/res/icons/font-awesome-6/layer-group-solid.svg"),
                    QObject::tr("Layers"),
                    QObject::tr("Manage map layers"));
      toolsButton_ = MakeButton(QStringLiteral(":/res/icons/font-awesome-6/briefcase-solid.svg"),
                                QObject::tr("Tools"),
                                QObject::tr("Placefile and marker tools"));
      toolsButton_->setPopupMode(QToolButton::InstantPopup);
      settingsButton_ =
         MakeButton(QStringLiteral(":/res/icons/font-awesome-6/gears-solid.svg"),
                    QObject::tr("Settings"),
                    QObject::tr("Open settings"));

      layout->addWidget(siteButton_);
      layout->addWidget(productButton_);
      layout->addWidget(paletteButton_);
      layout->addWidget(appearanceButton_);
      layout->addWidget(MakeSeparator());
      layout->addWidget(layersButton_);
      layout->addWidget(toolsButton_);
      layout->addStretch(1);
      layout->addWidget(settingsButton_);

      QObject::connect(
         siteButton_, &QToolButton::clicked, self_, &ControlDockWidget::SiteRequested);
      QObject::connect(productButton_,
                       &QToolButton::clicked,
                       self_,
                       &ControlDockWidget::ProductRequested);
      QObject::connect(paletteButton_,
                       &QToolButton::clicked,
                       self_,
                       &ControlDockWidget::PaletteRequested);
      QObject::connect(appearanceButton_,
                       &QToolButton::clicked,
                       self_,
                       &ControlDockWidget::AppearanceRequested);
      QObject::connect(layersButton_,
                       &QToolButton::clicked,
                       self_,
                       &ControlDockWidget::LayersRequested);
      QObject::connect(settingsButton_,
                       &QToolButton::clicked,
                       self_,
                       &ControlDockWidget::SettingsRequested);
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

   QFrame* MakeSeparator() const
   {
      auto* separator = new QFrame(self_);
      separator->setFrameShape(QFrame::Shape::VLine);
      separator->setFrameShadow(QFrame::Shadow::Sunken);
      return separator;
   }

   ControlDockWidget* self_;

   QToolButton* siteButton_ {};
   QToolButton* productButton_ {};
   QToolButton* paletteButton_ {};
   QToolButton* appearanceButton_ {};
   QToolButton* layersButton_ {};
   QToolButton* toolsButton_ {};
   QToolButton* settingsButton_ {};
};

ControlDockWidget::ControlDockWidget(QWidget* parent) :
    QWidget(parent), p {std::make_unique<ControlDockWidgetImpl>(this)}
{
}

ControlDockWidget::~ControlDockWidget() = default;

QToolButton* ControlDockWidget::ToolsButton() const
{
   return p->toolsButton_;
}

} // namespace ui
} // namespace qt
} // namespace scwx
