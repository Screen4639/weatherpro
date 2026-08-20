#include <scwx/qt/ui/palette_editor_dialog.hpp>
#include <scwx/qt/util/palette_file.hpp>
#include <scwx/common/color_table.hpp>
#include <scwx/util/logger.hpp>

#include <sstream>

#include <boost/gil/typedefs.hpp>

#include <QCheckBox>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QImage>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace scwx
{
namespace qt
{
namespace ui
{

static const std::string logPrefix_ = "scwx::qt::ui::palette_editor_dialog";
static const auto        logger_    = scwx::util::Logger::Create(logPrefix_);

namespace
{
constexpr int kColumnValue  = 0;
constexpr int kColumnColor  = 1;
constexpr int kColumnSolid  = 2;
constexpr int kColumnRemove = 3;

constexpr double kSpinRange     = 1'000'000.0;
constexpr int    kValueSpinWidth = 100;

// A QDoubleSpinBox that only responds to the mouse wheel while it has
// keyboard focus. Without this, simply scrolling the mouse wheel to move
// through the stop table -- with no intent to edit anything -- silently
// changes whatever value the cursor happens to be resting over.
class NoScrollDoubleSpinBox : public QDoubleSpinBox
{
public:
   using QDoubleSpinBox::QDoubleSpinBox;

protected:
   void wheelEvent(QWheelEvent* event) override
   {
      if (hasFocus())
      {
         QDoubleSpinBox::wheelEvent(event);
      }
      else
      {
         event->ignore();
      }
   }
};

QImage RasterizePreview(const std::shared_ptr<common::ColorTable>& colorTable,
                        float                                       minPhysical,
                        float                                       maxPhysical)
{
   constexpr int width  = 256;
   constexpr int height = 20;

   QImage image(width, height, QImage::Format::Format_ARGB32);

   for (int x = 0; x < width; ++x)
   {
      const float t =
         (width == 1) ? 0.0f : static_cast<float>(x) / (width - 1);
      const float value = minPhysical + t * (maxPhysical - minPhysical);

      const boost::gil::rgba8_pixel_t pixel = colorTable->Color(value);
      const QRgb                      color = qRgba(pixel[0],
                                pixel[1],
                                pixel[2],
                                pixel[3]);

      for (int y = 0; y < height; ++y)
      {
         image.setPixel(x, y, color);
      }
   }

   return image;
}

QString SwatchStyle(const QColor& color)
{
   return QString(
             "background-color: rgba(%1, %2, %3, %4); border: 1px solid "
             "palette(mid);")
      .arg(color.red())
      .arg(color.green())
      .arg(color.blue())
      .arg(color.alpha());
}
} // namespace

class PaletteEditorDialogImpl : public QObject
{
   Q_OBJECT

public:
   explicit PaletteEditorDialogImpl(PaletteEditorDialog* self) : self_ {self}
   {
      auto* layout = new QVBoxLayout(self_);

      sourceLabel_ = new QLabel(self_);
      layout->addWidget(sourceLabel_);

      previewLabel_ = new QLabel(self_);
      previewLabel_->setFixedHeight(24);
      previewLabel_->setFrameShape(QFrame::Shape::Box);
      previewLabel_->setFrameShadow(QFrame::Shadow::Plain);
      // Stretch the (fixed-size) rasterized pixmap to fill the label at
      // paint time, rather than re-rasterizing to the label's *current*
      // width on every refresh -- the latter turns the label's own
      // pixmap-driven sizeHint() into a function of its own current size,
      // which can ratchet the dialog wider on every edit and never shrink
      // it back (Qt grows a top-level window to fit an increased minimum
      // size but never shrinks it when the minimum size decreases again).
      previewLabel_->setScaledContents(true);
      layout->addWidget(previewLabel_);

      table_ = new QTableWidget(0, 4, self_);
      table_->setHorizontalHeaderLabels(
         {tr("Value"), tr("Color"), tr("Solid"), QString()});
      table_->horizontalHeader()->setSectionResizeMode(
         kColumnValue, QHeaderView::ResizeMode::Stretch);
      table_->horizontalHeader()->setSectionResizeMode(
         kColumnColor, QHeaderView::ResizeMode::Stretch);
      // Fixed (not content-driven) so these two never contribute to the
      // dialog's minimum-size ratchet described above.
      table_->horizontalHeader()->setSectionResizeMode(
         kColumnSolid, QHeaderView::ResizeMode::Fixed);
      table_->horizontalHeader()->resizeSection(kColumnSolid, 50);
      table_->horizontalHeader()->setSectionResizeMode(
         kColumnRemove, QHeaderView::ResizeMode::Fixed);
      table_->horizontalHeader()->resizeSection(kColumnRemove, 40);
      table_->verticalHeader()->setVisible(false);
      layout->addWidget(table_);

      addButton_ = new QPushButton(tr("Add Stop"), self_);
      layout->addWidget(addButton_);

      preservedNoteLabel_ = new QLabel(self_);
      preservedNoteLabel_->setWordWrap(true);
      layout->addWidget(preservedNoteLabel_);

      auto* buttonBox =
         new QDialogButtonBox(QDialogButtonBox::StandardButton::Close, self_);
      saveAsButton_ = buttonBox->addButton(
         tr("Save As..."), QDialogButtonBox::ButtonRole::ActionRole);
      layout->addWidget(buttonBox);

      connect(addButton_,
              &QPushButton::clicked,
              this,
              &PaletteEditorDialogImpl::HandleAddStop);
      connect(saveAsButton_,
              &QPushButton::clicked,
              this,
              &PaletteEditorDialogImpl::HandleSaveAs);
      connect(buttonBox,
              &QDialogButtonBox::rejected,
              self_,
              &QDialog::reject);

      self_->setWindowTitle(tr("Palette Editor"));
      self_->resize(480, 480);
   }
   ~PaletteEditorDialogImpl() override = default;

   void RebuildTable()
   {
      table_->setRowCount(0);
      for (const auto& stop : file_.stops())
      {
         AddRow(stop);
      }
      RefreshPreview();
   }

   void AddRow(const util::PaletteStop& stop)
   {
      const int row = table_->rowCount();
      table_->insertRow(row);

      auto* valueSpin = new NoScrollDoubleSpinBox(table_);
      valueSpin->setRange(-kSpinRange, kSpinRange);
      valueSpin->setDecimals(3);
      valueSpin->setValue(stop.value);
      valueSpin->setFocusPolicy(Qt::StrongFocus);
      // Fixed width so the displayed number's digit count can never grow
      // the column's minimum size and, with it, ratchet the whole dialog
      // wider -- Qt grows a top-level window to fit a larger minimum size
      // but never shrinks it back down again.
      valueSpin->setFixedWidth(kValueSpinWidth);
      table_->setCellWidget(row, kColumnValue, valueSpin);

      auto* colorButton = new QToolButton(table_);
      colorButton->setAutoRaise(true);
      colorButton->setStyleSheet(SwatchStyle(stop.color));
      colorButton->setProperty("paletteColor", stop.color);
      table_->setCellWidget(row, kColumnColor, colorButton);

      auto* solidCheck = new QCheckBox(table_);
      solidCheck->setChecked(stop.solid);
      auto* solidCell       = new QWidget(table_);
      auto* solidCellLayout = new QHBoxLayout(solidCell);
      solidCellLayout->setContentsMargins(0, 0, 0, 0);
      solidCellLayout->setAlignment(Qt::AlignCenter);
      solidCellLayout->addWidget(solidCheck);
      table_->setCellWidget(row, kColumnSolid, solidCell);

      auto* removeButton = new QToolButton(table_);
      removeButton->setIcon(
         QIcon {":/res/icons/font-awesome-6/square-minus-regular.svg"});
      table_->setCellWidget(row, kColumnRemove, removeButton);

      connect(valueSpin,
              &QDoubleSpinBox::valueChanged,
              this,
              [this](double) { RefreshFromTable(); });
      connect(solidCheck,
              &QCheckBox::toggled,
              this,
              [this](bool) { RefreshFromTable(); });
      connect(colorButton,
              &QToolButton::clicked,
              this,
              [this, colorButton]()
              {
                 const QColor current =
                    colorButton->property("paletteColor").value<QColor>();
                 const QColor picked = QColorDialog::getColor(
                    current,
                    self_,
                    tr("Select Color"),
                    QColorDialog::ColorDialogOption::ShowAlphaChannel);

                 if (picked.isValid())
                 {
                    colorButton->setStyleSheet(SwatchStyle(picked));
                    colorButton->setProperty("paletteColor", picked);
                    RefreshFromTable();
                 }
              });
      connect(removeButton,
              &QToolButton::clicked,
              this,
              [this, removeButton]()
              {
                 for (int r = 0; r < table_->rowCount(); ++r)
                 {
                    if (table_->cellWidget(r, kColumnRemove) == removeButton)
                    {
                       table_->removeRow(r);
                       break;
                    }
                 }
                 RefreshFromTable();
              });
   }

   void RefreshFromTable()
   {
      std::vector<util::PaletteStop> stops;
      stops.reserve(static_cast<std::size_t>(table_->rowCount()));

      for (int row = 0; row < table_->rowCount(); ++row)
      {
         auto* valueSpin = qobject_cast<QDoubleSpinBox*>(
            table_->cellWidget(row, kColumnValue));
         auto* colorButton =
            qobject_cast<QToolButton*>(table_->cellWidget(row, kColumnColor));
         auto* solidCell = table_->cellWidget(row, kColumnSolid);
         auto* solidCheck =
            solidCell != nullptr ?
               solidCell->findChild<QCheckBox*>() :
               nullptr;

         if (valueSpin == nullptr || colorButton == nullptr ||
             solidCheck == nullptr)
         {
            continue;
         }

         util::PaletteStop stop;
         stop.value = static_cast<float>(valueSpin->value());
         stop.color = colorButton->property("paletteColor").value<QColor>();
         stop.solid = solidCheck->isChecked();

         stops.push_back(stop);
      }

      file_.SetStops(std::move(stops));
      RefreshPreview();
   }

   void RefreshPreview()
   {
      const std::string palText = file_.ToPalText();
      std::istringstream       stream(palText);
      std::shared_ptr<common::ColorTable> colorTable =
         common::ColorTable::Load(stream);

      if (colorTable != nullptr && colorTable->IsValid() &&
          !file_.stops().empty())
      {
         const float minRaw = file_.stops().front().value;
         const float maxRaw = file_.stops().back().value;

         const float offset = colorTable->offset();
         const float scale  = (colorTable->scale() != 0.0f) ?
                                 colorTable->scale() :
                                 1.0f;

         const float minPhysical = (minRaw - offset) / scale;
         const float maxPhysical = (maxRaw - offset) / scale;

         previewLabel_->setPixmap(QPixmap::fromImage(
            RasterizePreview(colorTable, minPhysical, maxPhysical)));
      }
      else
      {
         previewLabel_->clear();
         previewLabel_->setText(tr("No stops to preview"));
      }

      const std::size_t preservedCount = file_.PreservedLineCount();
      if (preservedCount > 0)
      {
         preservedNoteLabel_->setText(
            tr("This file also contains %1 line(s) not shown here "
               "(comments, headers, advanced multi-color stops, etc.) -- "
               "they will be preserved unchanged when you save.")
               .arg(preservedCount));
      }
      else
      {
         preservedNoteLabel_->clear();
      }
   }

   void HandleAddStop()
   {
      util::PaletteStop stop;
      if (!file_.stops().empty())
      {
         stop.value = file_.stops().back().value + 1.0f;
      }

      AddRow(stop);
      RefreshFromTable();
   }

   void HandleSaveAs()
   {
      RefreshFromTable();

      QString startDir;
      if (!sourcePath_.empty() && !sourcePath_.starts_with(':'))
      {
         startDir = QFileInfo(QString::fromStdString(sourcePath_)).path();
      }

      const QString path = QFileDialog::getSaveFileName(
         self_,
         tr("Save Palette As"),
         startDir,
         tr("Color Palettes (*.pal)"));

      if (path.isEmpty())
      {
         return;
      }

      if (!file_.SaveAs(path.toStdString()))
      {
         QMessageBox::warning(
            self_,
            tr("Save Failed"),
            tr("Could not save the palette to the selected location."));
         return;
      }

      logger_->info("Saved palette: {}", path.toStdString());
      Q_EMIT self_->Saved(path);
   }

   PaletteEditorDialog* self_;

   util::PaletteFile file_ {};
   std::string       sourcePath_ {};

   QLabel*       sourceLabel_ {};
   QLabel*       previewLabel_ {};
   QTableWidget* table_ {};
   QPushButton*  addButton_ {};
   QLabel*       preservedNoteLabel_ {};
   QPushButton*  saveAsButton_ {};
};

PaletteEditorDialog::PaletteEditorDialog(QWidget* parent) :
    QDialog(parent), p {std::make_shared<PaletteEditorDialogImpl>(this)}
{
}

PaletteEditorDialog::~PaletteEditorDialog() = default;

bool PaletteEditorDialog::LoadFile(const std::string& path)
{
   std::optional<util::PaletteFile> file = util::PaletteFile::Load(path);

   if (!file.has_value())
   {
      return false;
   }

   p->file_       = std::move(*file);
   p->sourcePath_ = path;
   p->sourceLabel_->setText(
      tr("Editing: %1").arg(QString::fromStdString(path)));

   p->RebuildTable();

   return true;
}

} // namespace ui
} // namespace qt
} // namespace scwx

#include "palette_editor_dialog.moc"
