#include <scwx/qt/ui/appearance_popover_widget.hpp>
#include <scwx/qt/ui/widgets/focused_double_spin_box.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>

namespace scwx
{
namespace qt
{
namespace ui
{

namespace
{
/** Slider steps per 1.0 physical unit -- 0.01 granularity. */
constexpr int kStepsPerUnit = 100;

[[nodiscard]] float SliderToPhysical(int sliderValue, float rangeMin)
{
   return rangeMin + static_cast<float>(sliderValue) /
                        static_cast<float>(kStepsPerUnit);
}

[[nodiscard]] int PhysicalToSlider(float physicalValue, float rangeMin)
{
   return static_cast<int>(
      std::lround((physicalValue - rangeMin) *
                  static_cast<float>(kStepsPerUnit)));
}

struct ControlSpec
{
   const char*                      label_;
   float types::AppearanceValues::* member_;
   float                             minValue_;
   float                             maxValue_;
};

// Labels are plain identifiers here (not QObject::tr()) -- static globals
// are initialized before the translation system is ready. Translation
// happens where the QLabel is actually created, in the Impl constructor.
const std::array<ControlSpec, 4> kControls {{
   {"Intensity", &types::AppearanceValues::intensity_, 0.0f, 2.0f},
   {"Contrast", &types::AppearanceValues::contrast_, 0.5f, 2.0f},
   {"Brightness", &types::AppearanceValues::brightness_, 0.5f, 1.5f},
   {"Opacity", &types::AppearanceValues::opacity_, 0.0f, 1.0f},
}};
} // namespace

class AppearancePopoverWidgetImpl : public QObject
{
   Q_OBJECT

public:
   struct ControlRow
   {
      QSlider*         slider_ {};
      QDoubleSpinBox*  spinBox_ {};
      const ControlSpec* spec_ {};
   };

   explicit AppearancePopoverWidgetImpl(AppearancePopoverWidget* self) :
       self_ {self}
   {
      auto* layout = new QVBoxLayout(self);

      for (const ControlSpec& spec : kControls)
      {
         auto* rowLayout = new QHBoxLayout();

         auto* label = new QLabel(tr(spec.label_), self);
         label->setMinimumWidth(kLabelWidth_);
         rowLayout->addWidget(label);

         auto* slider = new QSlider(Qt::Horizontal, self);
         slider->setRange(PhysicalToSlider(spec.minValue_, spec.minValue_),
                          PhysicalToSlider(spec.maxValue_, spec.minValue_));
         rowLayout->addWidget(slider);

         auto* spinBox = new QFocusedDoubleSpinBox(self);
         spinBox->setDecimals(2);
         spinBox->setRange(spec.minValue_, spec.maxValue_);
         spinBox->setSingleStep(1.0 / kStepsPerUnit);
         rowLayout->addWidget(spinBox);

         layout->addLayout(rowLayout);

         rows_.push_back({slider, spinBox, &spec});

         connect(slider,
                 &QSlider::valueChanged,
                 this,
                 [this, index = rows_.size() - 1](int value)
                 { HandleSliderChanged(index, value); });

         connect(spinBox,
                 &QDoubleSpinBox::valueChanged,
                 this,
                 [this, index = rows_.size() - 1](double value)
                 { HandleSpinBoxChanged(index, value); });
      }

      auto* disclosureLabel = new QLabel(
         tr("Adjusts display only -- palette, threshold, and radar data "
            "are unchanged."),
         self);
      disclosureLabel->setWordWrap(true);
      layout->addWidget(disclosureLabel);

      resetButton_ = new QPushButton(tr("Reset"), self);
      layout->addWidget(resetButton_);

      connect(resetButton_,
              &QPushButton::clicked,
              this,
              &AppearancePopoverWidgetImpl::HandleResetClicked);

      ApplyToRows();
   }
   ~AppearancePopoverWidgetImpl() override = default;

   void HandleSliderChanged(std::size_t index, int sliderValue)
   {
      if (suppressSignal_)
      {
         return;
      }

      const ControlRow& row   = rows_[index];
      const float physical = SliderToPhysical(sliderValue, row.spec_->minValue_);

      current_.*(row.spec_->member_) = physical;

      suppressSignal_ = true;
      row.spinBox_->setValue(physical);
      suppressSignal_ = false;

      Q_EMIT self_->AppearanceChanged(current_);
   }

   void HandleSpinBoxChanged(std::size_t index, double value)
   {
      if (suppressSignal_)
      {
         return;
      }

      const ControlRow& row      = rows_[index];
      const auto        physical = static_cast<float>(value);

      current_.*(row.spec_->member_) = physical;

      suppressSignal_ = true;
      row.slider_->setValue(PhysicalToSlider(physical, row.spec_->minValue_));
      suppressSignal_ = false;

      Q_EMIT self_->AppearanceChanged(current_);
   }

   void HandleResetClicked()
   {
      current_ = types::AppearanceValues {};
      ApplyToRows();

      Q_EMIT self_->AppearanceChanged(current_);
   }

   void ApplyToRows()
   {
      suppressSignal_ = true;
      for (const ControlRow& row : rows_)
      {
         const float physical = current_.*(row.spec_->member_);
         row.slider_->setValue(PhysicalToSlider(physical, row.spec_->minValue_));
         row.spinBox_->setValue(physical);
      }
      suppressSignal_ = false;
   }

   static constexpr int kLabelWidth_ = 80;

   AppearancePopoverWidget* self_;
   types::AppearanceValues  current_ {};
   bool                     suppressSignal_ {false};

   std::vector<ControlRow> rows_ {};
   QPushButton*             resetButton_ {};
};

AppearancePopoverWidget::AppearancePopoverWidget(QWidget* parent) :
    QWidget(parent), p {std::make_shared<AppearancePopoverWidgetImpl>(this)}
{
   setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
}

AppearancePopoverWidget::~AppearancePopoverWidget() = default;

void AppearancePopoverWidget::SetAppearance(
   const types::AppearanceValues& appearance)
{
   p->current_ = appearance;
   p->ApplyToRows();
}

void AppearancePopoverWidget::ShowAt(const QPoint& globalPos)
{
   adjustSize();
   move(globalPos);
   show();
}

} // namespace ui
} // namespace qt
} // namespace scwx

#include "appearance_popover_widget.moc"
