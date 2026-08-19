#pragma once

#include <memory>
#include <string>

#include <QDialog>

namespace scwx
{
namespace qt
{
namespace ui
{

class PaletteEditorDialogImpl;

/**
 * @brief A per-stop .pal color table editor.
 *
 * Data-safety design (see util::PaletteFile for the full rationale):
 * - Save As-only. There is no "Save" that writes back to the file that was
 *   opened -- every save prompts for a destination, so opening a built-in
 *   or someone else's palette to explore/tweak it can never silently
 *   overwrite it.
 * - Only simple, single-color stops are editable. Anything this editor
 *   doesn't model (headers, comments, banded two-color stops, unrecognized
 *   directives) is preserved verbatim, never silently dropped, with a
 *   visible count shown to the user.
 * - The live preview renders through the real, unmodified
 *   common::ColorTable/GenerateColorTableImage path (via
 *   PaletteFile::ToPalText(), fed back through ColorTable::Load()), so
 *   what's previewed is guaranteed to match what will actually render --
 *   not a hand-rolled approximation.
 */
class PaletteEditorDialog : public QDialog
{
   Q_OBJECT
   Q_DISABLE_COPY_MOVE(PaletteEditorDialog)

public:
   explicit PaletteEditorDialog(QWidget* parent = nullptr);
   ~PaletteEditorDialog() override;

   /**
    * @brief Loads a .pal file for editing (real path or Qt resource path).
    *
    * @return false if the file could not be read; the dialog's contents
    * are left unchanged in that case.
    */
   bool LoadFile(const std::string& path);

signals:
   /**
    * @brief Emitted after a successful Save As.
    */
   void Saved(const QString& path);

private:
   std::shared_ptr<PaletteEditorDialogImpl> p;
};

} // namespace ui
} // namespace qt
} // namespace scwx
