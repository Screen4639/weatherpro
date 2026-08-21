#include <scwx/qt/ui/top_bar_widget.hpp>
#include <scwx/qt/settings/button_settings.hpp>
#include <scwx/qt/settings/palette_settings.hpp>
#include <scwx/qt/settings/radar_site_status_palette_settings.hpp>
#include <scwx/qt/util/color.hpp>

#include <QColor>
#include <QCoreApplication>
#include <QCursor>
#include <QFont>
#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QMenuBar>
#include <QResizeEvent>
#include <QToolButton>

namespace scwx
{
namespace qt
{
namespace ui
{

static constexpr int kStatusDotDiameter_ = 8;

// Sized for the fully-populated state ("<status dot> KTLX · Location │
// VCP 212 │ LIVE │ <alert badge>"); see the constructor comment on why
// this must be reserved up front rather than left to grow dynamically.
static constexpr int kReservedWidth_ = 450;

class TopBarWidgetImpl
{
public:
   explicit TopBarWidgetImpl(TopBarWidget* self) : self_ {self}
   {
      auto* layout = new QHBoxLayout(self_);
      layout->setContentsMargins(8, 2, 8, 2);
      layout->setSpacing(6);

      // No app-name label here -- the window title bar already shows
      // "Supercell Wx", and every pixel of corner-widget width is scarce
      // (see the width-reservation note on kReservedWidth_ below).

      // Replaces the former toolbox radarSiteHomeButton (now hidden) --
      // same icon/behavior, just relocated per the Phase E disposition.
      homeButton_ = new QToolButton(self_);
      homeButton_->setIcon(
         QIcon(QStringLiteral(":/res/icons/font-awesome-6/house-solid.svg")));
      homeButton_->setToolButtonStyle(Qt::ToolButtonIconOnly);
      homeButton_->setAutoRaise(true);
      homeButton_->setToolTip(QObject::tr("Jump to default radar site"));
      QObject::connect(
         homeButton_, &QToolButton::clicked, self_, &TopBarWidget::HomeRequested);
      layout->addWidget(homeButton_);

      layout->addWidget(MakeSeparator());

      statusDot_ = new QFrame(self_);
      statusDot_->setFixedSize(kStatusDotDiameter_, kStatusDotDiameter_);
      statusDot_->setVisible(false);
      layout->addWidget(statusDot_);

      // A flat tool button (not a label) so the radar site/location display
      // is clickable -- clicking it opens a site selector, matching the
      // radar-site-presets button's existing affordance.
      siteLabel_ = new QToolButton(self_);
      siteLabel_->setToolButtonStyle(Qt::ToolButtonTextOnly);
      siteLabel_->setAutoRaise(true);
      siteLabel_->setCursor(Qt::PointingHandCursor);
      siteLabel_->setToolTip(QObject::tr("Change radar site"));
      QFont siteFont = siteLabel_->font();
      siteFont.setBold(true);
      siteLabel_->setFont(siteFont);
      QObject::connect(
         siteLabel_, &QToolButton::clicked, self_, &TopBarWidget::SiteInfoClicked);
      layout->addWidget(siteLabel_);

      layout->addWidget(MakeSeparator());

      vcpLabel_ = new QLabel(self_);
      vcpLabel_->setStyleSheet(QStringLiteral("color: palette(mid);"));
      vcpLabel_->setVisible(false);
      layout->addWidget(vcpLabel_);

      layout->addWidget(MakeSeparator());

      liveLabel_ = new QLabel(self_);
      liveLabel_->setVisible(false);
      layout->addWidget(liveLabel_);

      // Exposed for the owner to append pre-built widgets into (e.g. the
      // existing AlertBadgeWidget), matching CollapsibleGroup's pattern.
      contentsLayout_ = new QHBoxLayout();
      contentsLayout_->setContentsMargins(0, 0, 0, 0);
      contentsLayout_->setSpacing(4);
      layout->addLayout(contentsLayout_);

      ClearSiteInfo();

      // QMenuBar::setCornerWidget positions/sizes this widget once, based
      // on its content at the moment it's set -- it does not renegotiate
      // space when the corner widget's own content grows afterward (e.g.
      // when SetSiteInfo/SetVcp/UpdateLiveState later populate previously-
      // empty/hidden labels). Without a reserved minimum width up front,
      // that mismatch leaves the widget sitting in its original (near-
      // empty-state) narrow slot near the window's right edge, so later,
      // wider content silently overflows past the window boundary instead
      // of being shown or elided. Reserving generous width for the
      // fully-populated state at construction time avoids ever needing
      // that renegotiation.
      self_->setMinimumWidth(kReservedWidth_);
   }

   QFrame* MakeSeparator() const
   {
      auto* separator = new QFrame(self_);
      separator->setFrameShape(QFrame::Shape::VLine);
      separator->setFrameShadow(QFrame::Shadow::Sunken);
      return separator;
   }

   // QMenuBar::setCornerWidget positions/sizes the corner widget by
   // reading its sizeHint() -- once, during the menu bar's own
   // resizeEvent -- and does not re-read it just because the corner
   // widget's child content (and therefore its sizeHint()) changed later.
   // setMinimumWidth() alone does not fix this: sizeHint() is unaffected
   // by minimumWidth, so the menu bar keeps using a stale, smaller value
   // captured before SetVcp/UpdateLiveState/the alert badge populated
   // this widget. The safe, side-effect-free fix is to explicitly hand
   // the menu bar a same-size resize event, which re-enters its
   // resizeEvent() (and therefore its internal corner-widget geometry
   // recalculation) without actually moving or resizing anything.
   void NotifyMenuBarLayoutChanged() const
   {
      auto* menuBar = qobject_cast<QMenuBar*>(self_->parentWidget());
      if (menuBar != nullptr)
      {
         QResizeEvent resizeEvent(menuBar->size(), menuBar->size());
         QCoreApplication::sendEvent(menuBar, &resizeEvent);
      }
   }

   void SetSiteInfo(const QString&          siteId,
                    const QString&          location,
                    types::RadarSiteStatus status)
   {
      siteLabel_->setText(location.isEmpty() ?
                             siteId :
                             QString("%1 · %2").arg(siteId, location));

      auto& buttonSettings = settings::PaletteSettings::Instance()
                                .radar_site_status_palette(status)
                                .button();
      const QColor dotColor(QString::fromStdString(
         util::color::ToArgbString(buttonSettings.GetButtonColorRgba8())));

      statusDot_->setStyleSheet(
         QString("background-color: %1; border-radius: %2px;")
            .arg(dotColor.name(QColor::HexRgb))
            .arg(kStatusDotDiameter_ / 2));
      statusDot_->setToolTip(
         QString::fromStdString(types::GetRadarSiteStatusLongName(status)));
      statusDot_->setVisible(true);

      NotifyMenuBarLayoutChanged();
   }

   void ClearSiteInfo()
   {
      siteLabel_->setText(QObject::tr("No radar selected"));
      statusDot_->setVisible(false);

      NotifyMenuBarLayoutChanged();
   }

   void SetVcp(std::uint16_t vcp, const QString& description)
   {
      // Compact form inline (full description is tooltip-only) -- this is
      // a fixed-width corner widget hosted by QMenuBar, which does not
      // renegotiate space once set (see kReservedWidth_), so every field
      // here is kept as short as legibility allows.
      vcpLabel_->setText(QString("VCP %1").arg(vcp));
      vcpLabel_->setToolTip(QString("VCP %1: %2").arg(vcp).arg(description));
      vcpLabel_->setVisible(true);

      NotifyMenuBarLayoutChanged();
   }

   void ClearVcp()
   {
      vcpLabel_->setVisible(false);

      NotifyMenuBarLayoutChanged();
   }

   void UpdateLiveState(types::MapTime viewType)
   {
      liveLabel_->setText(
         QString::fromStdString(types::GetMapTimeName(viewType)).toUpper());
      liveLabel_->setStyleSheet(
         viewType == types::MapTime::Live ?
            QStringLiteral("color: #2ecc71; font-weight: bold;") :
            QStringLiteral("color: #e0a030; font-weight: bold;"));
      liveLabel_->setVisible(true);

      NotifyMenuBarLayoutChanged();
   }

   TopBarWidget* self_;

   QToolButton* homeButton_ {};
   QFrame*      statusDot_ {};
   QToolButton* siteLabel_ {};
   QLabel*      vcpLabel_ {};
   QLabel*      liveLabel_ {};
   QHBoxLayout* contentsLayout_ {};
};

TopBarWidget::TopBarWidget(QWidget* parent) :
    QWidget(parent), p {std::make_unique<TopBarWidgetImpl>(this)}
{
}

TopBarWidget::~TopBarWidget() = default;

QHBoxLayout* TopBarWidget::GetContentsLayout() const
{
   return p->contentsLayout_;
}

void TopBarWidget::NotifyLayoutChanged()
{
   // The owner must call this after adding/removing widgets in
   // GetContentsLayout() (e.g. AlertBadgeWidget) -- see the comment on
   // TopBarWidgetImpl::NotifyMenuBarLayoutChanged() for why this can't
   // happen automatically.
   p->NotifyMenuBarLayoutChanged();
}

void TopBarWidget::SetSiteInfo(const QString&          siteId,
                               const QString&          location,
                               types::RadarSiteStatus status)
{
   p->SetSiteInfo(siteId, location, status);
}

void TopBarWidget::ClearSiteInfo()
{
   p->ClearSiteInfo();
}

void TopBarWidget::SetVcp(std::uint16_t vcp, const QString& description)
{
   p->SetVcp(vcp, description);
}

void TopBarWidget::ClearVcp()
{
   p->ClearVcp();
}

void TopBarWidget::UpdateLiveState(types::MapTime viewType)
{
   p->UpdateLiveState(viewType);
}

} // namespace ui
} // namespace qt
} // namespace scwx
