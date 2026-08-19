#include <scwx/qt/util/palette_file.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>

#include <gtest/gtest.h>

namespace scwx
{
namespace qt
{
namespace util
{

static const std::string kSamplePal = R"(Product: BR
; A header comment
Units: dBZ
Scale: 2.0
Offset: 66.0
Color: 2 0 0 0
Color4: 30 0 255 0 255
SolidColor: 60 255 0 0
Color: 30 0 255 0 0 0 128 0
Frobnicate: 42
)";

TEST(PaletteFileTest, LoadParsesSimpleStops)
{
   std::istringstream is {kSamplePal};

   std::optional<PaletteFile> file = PaletteFile::Load(is);
   ASSERT_TRUE(file.has_value());

   // Three simple single-color stops recognized: Color: 2, Color4: 30,
   // SolidColor: 60. The banded "Color: 30 ..." line has a second embedded
   // color and must NOT be treated as an editable stop.
   ASSERT_EQ(file->stops().size(), 3u);

   EXPECT_FLOAT_EQ(file->stops()[0].value, 2.0f);
   EXPECT_EQ(file->stops()[0].color, QColor(0, 0, 0, 255));
   EXPECT_FALSE(file->stops()[0].solid);

   EXPECT_FLOAT_EQ(file->stops()[1].value, 30.0f);
   EXPECT_EQ(file->stops()[1].color, QColor(0, 255, 0, 255));
   EXPECT_FALSE(file->stops()[1].solid);

   EXPECT_FLOAT_EQ(file->stops()[2].value, 60.0f);
   EXPECT_EQ(file->stops()[2].color, QColor(255, 0, 0, 255));
   EXPECT_TRUE(file->stops()[2].solid);
}

TEST(PaletteFileTest, PreservesEverythingNotASimpleStop)
{
   std::istringstream is {kSamplePal};

   std::optional<PaletteFile> file = PaletteFile::Load(is);
   ASSERT_TRUE(file.has_value());

   // Product:, comment, Units:, Scale:, Offset:, the banded Color: line,
   // the unrecognized Frobnicate: directive, and the trailing blank line
   // -- 8 lines, none of them silently dropped.
   EXPECT_EQ(file->PreservedLineCount(), 8u);

   const std::string text = file->ToPalText();
   EXPECT_NE(text.find("Product: BR"), std::string::npos);
   EXPECT_NE(text.find("; A header comment"), std::string::npos);
   EXPECT_NE(text.find("Scale: 2.0"), std::string::npos);
   EXPECT_NE(text.find("Frobnicate: 42"), std::string::npos);
   EXPECT_NE(text.find("Color: 30 0 255 0 0 0 128 0"), std::string::npos);
}

TEST(PaletteFileTest, SetStopsSortsByValue)
{
   PaletteFile file;

   file.SetStops({
      {.value = 100.0f, .color = QColor(255, 0, 0), .solid = false},
      {.value = 0.0f, .color = QColor(0, 0, 0), .solid = false},
      {.value = 50.0f, .color = QColor(0, 255, 0), .solid = false},
   });

   ASSERT_EQ(file.stops().size(), 3u);
   EXPECT_FLOAT_EQ(file.stops()[0].value, 0.0f);
   EXPECT_FLOAT_EQ(file.stops()[1].value, 50.0f);
   EXPECT_FLOAT_EQ(file.stops()[2].value, 100.0f);
}

TEST(PaletteFileTest, RoundTripsThroughSaveAndReload)
{
   const std::filesystem::path tempPath =
      std::filesystem::temp_directory_path() /
      "scwx_palette_file_test_roundtrip.pal";

   PaletteFile original;
   original.SetStops({
      {.value = 2.0f, .color = QColor(0, 0, 0, 255), .solid = false},
      {.value = 60.0f, .color = QColor(255, 0, 0, 200), .solid = true},
   });

   ASSERT_TRUE(original.SaveAs(tempPath.string()));

   std::optional<PaletteFile> reloaded = PaletteFile::Load(tempPath.string());
   ASSERT_TRUE(reloaded.has_value());

   ASSERT_EQ(reloaded->stops().size(), original.stops().size());
   for (std::size_t i = 0; i < original.stops().size(); ++i)
   {
      EXPECT_FLOAT_EQ(reloaded->stops()[i].value, original.stops()[i].value);
      EXPECT_EQ(reloaded->stops()[i].color, original.stops()[i].color);
      EXPECT_EQ(reloaded->stops()[i].solid, original.stops()[i].solid);
   }

   std::filesystem::remove(tempPath);
}

TEST(PaletteFileTest, LoadReturnsNulloptForMissingFile)
{
   std::optional<PaletteFile> file =
      PaletteFile::Load("/nonexistent/path/that/should/not/exist.pal");
   EXPECT_FALSE(file.has_value());
}

} // namespace util
} // namespace qt
} // namespace scwx
