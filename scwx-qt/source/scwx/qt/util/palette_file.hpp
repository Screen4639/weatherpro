#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <QColor>

namespace scwx::qt::util
{

/**
 * @brief A single editable color-value pair from a .pal file.
 *
 * Only the two simplest, most common .pal stop forms are represented here
 * -- a single-color smooth stop (Color:/Color4:) and a single-color solid
 * "plateau" stop (SolidColor:/SolidColor4:). The rarer two-color banded
 * form (a stop line embedding a second RGB(A) to blend toward, e.g.
 * "Color: 10 0 255 0 0 200 0") is intentionally not modeled here -- see
 * PaletteFile's class comment for why.
 */
struct PaletteStop
{
   float  value {0.0f};
   QColor color {Qt::white};
   bool   solid {false};

   friend bool operator==(const PaletteStop&, const PaletteStop&) = default;
};

/**
 * @brief A .pal file loaded for editing.
 *
 * This is a separate, editor-only reader/writer from common::ColorTable --
 * ColorTable remains the single, unmodified source of truth used for
 * actual rendering (see PaletteFile::ToPalText(), which round-trips
 * through the real ColorTable/GenerateColorTableImage path for previews,
 * rather than reimplementing rendering here).
 *
 * Every line NOT recognized as a simple single-color stop -- Product:,
 * Units:, Scale:, Offset:, Step:, RF:, comments, blank lines, any
 * unrecognized directive, and the rarer two-color banded stop form -- is
 * preserved verbatim and re-emitted ahead of the (edited) stop list on
 * save. Nothing this class doesn't model is ever silently dropped: it is
 * either intentionally edited (the stop list) or preserved byte-for-byte
 * (everything else), though non-stop lines are reordered to precede the
 * stop list rather than kept in their original interleaved position.
 */
class PaletteFile
{
public:
   /**
    * @brief Loads a .pal file for editing. Accepts both real filesystem
    * paths and Qt resource paths (":/...", e.g. a bundled built-in
    * palette), matching util::OpenFile's convention.
    *
    * @return std::nullopt if the file could not be opened.
    */
   static std::optional<PaletteFile> Load(const std::string& path);
   static std::optional<PaletteFile> Load(std::istream& is);

   [[nodiscard]] const std::vector<PaletteStop>& stops() const;
   void                                          SetStops(std::vector<PaletteStop> stops);

   /**
    * @brief Number of lines from the source file that are preserved
    * verbatim but not shown/editable in the stop list (comments, headers,
    * banded stops, etc.) -- for a UI disclosure note.
    */
   [[nodiscard]] std::size_t PreservedLineCount() const;

   /**
    * @brief Renders the current edit state (preserved lines + stops) as
    * .pal file text, without touching disk -- intended to be fed directly
    * to common::ColorTable::Load(std::istream&) for a preview that is
    * guaranteed to match what will actually render, since it exercises
    * the same real parser used at runtime.
    */
   [[nodiscard]] std::string ToPalText() const;

   /**
    * @brief Writes the current edit state to path. This class has no
    * in-place "Save" -- the caller is always responsible for prompting
    * for a destination path (Save As), which is the data-safety
    * requirement this editor is built around: an in-place edit can never
    * silently overwrite the file that was opened.
    */
   [[nodiscard]] bool SaveAs(const std::string& path) const;

private:
   std::vector<std::string> preservedLines_;
   std::vector<PaletteStop> stops_;
};

} // namespace scwx::qt::util
