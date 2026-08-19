#include <scwx/qt/ui/palette_picker_widget.hpp>
#include <scwx/qt/settings/palette_settings.hpp>
#include <scwx/qt/util/color_table_preview.hpp>
#include <scwx/qt/util/file.hpp>
#include <scwx/common/color_table.hpp>
#include <scwx/util/threads.hpp>

#include <QFrame>
#include <QLabel>
#include <QMetaObject>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

namespace scwx
{
namespace qt
{
namespace ui
{

namespace
{
// Rasterized swatch size -- matches the Settings dialog's Color Tables tab
// preview so the two surfaces present the same visual language.
constexpr int kSwatchWidth_  = 96;
constexpr int kSwatchHeight_ = 20;

/**
 * @brief Loads a .pal file and rasterizes its gradient into a QPixmap on a
 * background thread, then hands the result to a QToolButton's icon on the
 * GUI thread -- mirrors SettingsDialogImpl::LoadColorTablePreview's
 * async-load-then-invokeMethod-on-the-widget pattern. The button outlives
 * this call (it is owned by the popover, which is a persistent MainWindow
 * member, not destroyed on dismissal), so a plain pointer capture is safe.
 */
void LoadSwatchIcon(const std::string& key,
                    const std::string& path,
                    QToolButton*       button)
{
   scwx::util::async(
      [key, path, button]()
      {
         std::unique_ptr<std::istream>       is = util::OpenFile(path);
         std::shared_ptr<common::ColorTable> colorTable =
            common::ColorTable::Load(*is);

         if (!colorTable->IsValid())
         {
            return;
         }

         const auto& conversions = util::GetColorTableConversions(key);
         QPixmap     image =
            QPixmap::fromImage(
               util::GenerateColorTableImage(colorTable,
                                             conversions.rangeMin,
                                             conversions.rangeMax,
                                             conversions.offset,
                                             conversions.scale))
               .scaled(kSwatchWidth_, kSwatchHeight_);

         QMetaObject::invokeMethod(button,
                                   [button, image]()
                                   { button->setIcon(QIcon(image)); });
      });
}
} // namespace

class PalettePickerWidgetImpl : public QObject
{
   Q_OBJECT

public:
   explicit PalettePickerWidgetImpl(PalettePickerWidget* self) : self_ {self}
   {
      auto* layout = new QVBoxLayout(self);

      titleLabel_ = new QLabel(self);
      layout->addWidget(titleLabel_);

      currentRow_          = new QWidget(self);
      auto* currentLayout  = new QVBoxLayout(currentRow_);
      currentLayout->setContentsMargins(0, 0, 0, 0);
      currentLabel_ = new QLabel(tr("Current"), currentRow_);
      currentLayout->addWidget(currentLabel_);
      currentButton_ = new QToolButton(currentRow_);
      currentButton_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
      currentButton_->setIconSize(QSize(kSwatchWidth_, kSwatchHeight_));
      currentButton_->setEnabled(false);
      currentLayout->addWidget(currentButton_);
      layout->addWidget(currentRow_);

      defaultButton_ = new QToolButton(self);
      defaultButton_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
      defaultButton_->setIconSize(QSize(kSwatchWidth_, kSwatchHeight_));
      layout->addWidget(defaultButton_);

      auto* separator = new QFrame(self);
      separator->setFrameShape(QFrame::Shape::HLine);
      separator->setFrameShadow(QFrame::Shadow::Sunken);
      layout->addWidget(separator);

      moreButton_ = new QPushButton(tr("More..."), self);
      layout->addWidget(moreButton_);

      connect(defaultButton_,
              &QToolButton::clicked,
              this,
              &PalettePickerWidgetImpl::HandleDefaultClicked);
      connect(moreButton_,
              &QPushButton::clicked,
              this,
              [this]()
              {
                 self_->hide();
                 Q_EMIT self_->MoreRequested();
              });
   }
   ~PalettePickerWidgetImpl() override = default;

   void HandleDefaultClicked()
   {
      if (key_.empty())
      {
         return;
      }

      auto& variable = settings::PaletteSettings::Instance().palette(key_);
      variable.SetValue(variable.GetDefault());

      // The active map's color table live-reloads via
      // PaletteSettings::changed_signal(), already wired in MapWidget --
      // this widget only needs to refresh its own display (current now
      // equals default, so the "Current" row disappears) and notify the
      // owner so any "current palette" indicator can catch up.
      ShowFor(key_);
      Q_EMIT self_->PaletteApplied();
   }

   void ShowFor(const std::string& key)
   {
      key_ = key;

      if (key.empty())
      {
         titleLabel_->setText(tr("Palette"));
         currentRow_->setVisible(false);
         defaultButton_->setVisible(false);
         return;
      }

      titleLabel_->setText(
         tr("Palette - %1")
            .arg(QString::fromStdString(util::GetColorTableLabel(key))));

      auto&             variable    = settings::PaletteSettings::Instance().palette(key);
      const std::string currentPath = variable.GetValue();
      const std::string defaultPath = variable.GetDefault();
      const bool         isCustom   = (currentPath != defaultPath);

      currentRow_->setVisible(isCustom);
      defaultButton_->setVisible(true);
      defaultButton_->setText(isCustom ? tr("Default") :
                                         tr("Default (current)"));
      defaultButton_->setIcon(QIcon());

      if (isCustom)
      {
         currentButton_->setIcon(QIcon());
         LoadSwatchIcon(key, currentPath, currentButton_);
      }

      LoadSwatchIcon(key, defaultPath, defaultButton_);
   }

   PalettePickerWidget* self_;
   std::string          key_ {};

   QLabel*      titleLabel_ {};
   QWidget*     currentRow_ {};
   QLabel*      currentLabel_ {};
   QToolButton* currentButton_ {};
   QToolButton* defaultButton_ {};
   QPushButton* moreButton_ {};
};

PalettePickerWidget::PalettePickerWidget(QWidget* parent) :
    QWidget(parent), p {std::make_shared<PalettePickerWidgetImpl>(this)}
{
   setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
}

PalettePickerWidget::~PalettePickerWidget() = default;

void PalettePickerWidget::ShowFor(const std::string& key,
                                  const QPoint&       globalPos)
{
   if (key.empty())
   {
      return;
   }

   p->ShowFor(key);
   adjustSize();
   move(globalPos);
   show();
}

} // namespace ui
} // namespace qt
} // namespace scwx

#include "palette_picker_widget.moc"
