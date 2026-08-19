#include <scwx/qt/util/palette_file.hpp>
#include <scwx/qt/util/file.hpp>
#include <scwx/util/logger.hpp>
#include <scwx/util/streams.hpp>

#include <algorithm>
#include <fstream>
#include <sstream>

#include <boost/algorithm/string.hpp>

namespace scwx::qt::util
{

static const std::string logPrefix_ = "scwx::qt::util::palette_file";
static const auto        logger_    = scwx::util::Logger::Create(logPrefix_);

namespace
{

bool IsStopDirective(const std::string& token)
{
   return boost::iequals(token, "Color:") || boost::iequals(token, "Color4:") ||
          boost::iequals(token, "SolidColor:") ||
          boost::iequals(token, "SolidColor4:");
}

int ClampChannel(const std::string& token)
{
   return std::clamp(std::stoi(token), 0, 255);
}

// Returns nullopt if the line is a stop directive but not one of the two
// simple single-color forms this editor supports (e.g. it has a second,
// banded color) -- the caller preserves such lines verbatim rather than
// guessing at a lossy simplification.
std::optional<PaletteStop> ParseSimpleStop(
   const std::vector<std::string>& tokenList)
{
   const bool isColor4 = boost::iequals(tokenList[0], "Color4:") ||
                         boost::iequals(tokenList[0], "SolidColor4:");
   const bool isSolid = boost::iequals(tokenList[0], "SolidColor:") ||
                        boost::iequals(tokenList[0], "SolidColor4:");

   // Directive + value + (r g b [a]) -- exactly one color, nothing more
   const std::size_t perColorTokens = isColor4 ? 4 : 3;
   const std::size_t expectedTokens = 2 + perColorTokens;

   if (tokenList.size() != expectedTokens)
   {
      // Either malformed, or a banded two-color stop -- preserve verbatim
      return std::nullopt;
   }

   PaletteStop stop;
   stop.value = std::stof(tokenList[1]);
   stop.solid = isSolid;

   const int r = ClampChannel(tokenList[2]);
   const int g = ClampChannel(tokenList[3]);
   const int b = ClampChannel(tokenList[4]);
   const int a = isColor4 ? ClampChannel(tokenList[5]) : 255;

   stop.color = QColor(r, g, b, a);

   return stop;
}

std::string SerializeStop(const PaletteStop& stop)
{
   // Always emit the alpha-explicit directive form. This is lossless for
   // stops that were originally alpha-less (alpha simply reads back as
   // 255) and keeps the writer to one simple, well-tested code path
   // rather than several nearly-identical ones.
   const char* directive = stop.solid ? "SolidColor4:" : "Color4:";

   std::ostringstream oss;
   oss << directive << ' ' << stop.value << ' ' << stop.color.red() << ' '
       << stop.color.green() << ' ' << stop.color.blue() << ' '
       << stop.color.alpha();

   return oss.str();
}

} // namespace

std::optional<PaletteFile> PaletteFile::Load(const std::string& path)
{
   std::unique_ptr<std::istream> is = OpenFile(path);

   if (is == nullptr || !*is)
   {
      logger_->warn("Could not open palette file: {}", path);
      return std::nullopt;
   }

   return Load(*is);
}

std::optional<PaletteFile> PaletteFile::Load(std::istream& is)
{
   PaletteFile result;

   std::string line;
   while (scwx::util::getline(is, line))
   {
      std::string              token;
      std::istringstream       tokens(line);
      std::vector<std::string> tokenList;

      while (tokens >> token)
      {
         if (token.find(';') != std::string::npos)
         {
            break;
         }

         tokenList.push_back(std::move(token));
      }

      bool handled = false;

      if (tokenList.size() >= 2 && IsStopDirective(tokenList[0]))
      {
         try
         {
            std::optional<PaletteStop> stop = ParseSimpleStop(tokenList);
            if (stop.has_value())
            {
               result.stops_.push_back(*stop);
               handled = true;
            }
         }
         catch (const std::exception&)
         {
            // Fall through -- preserve the line rather than dropping it
         }
      }

      if (!handled)
      {
         result.preservedLines_.push_back(line);
      }
   }

   std::ranges::stable_sort(result.stops_,
                            {},
                            &PaletteStop::value);

   return result;
}

const std::vector<PaletteStop>& PaletteFile::stops() const
{
   return stops_;
}

void PaletteFile::SetStops(std::vector<PaletteStop> stops)
{
   std::ranges::stable_sort(stops, {}, &PaletteStop::value);
   stops_ = std::move(stops);
}

std::size_t PaletteFile::PreservedLineCount() const
{
   return preservedLines_.size();
}

std::string PaletteFile::ToPalText() const
{
   std::ostringstream oss;

   for (const auto& line : preservedLines_)
   {
      oss << line << '\n';
   }

   for (const auto& stop : stops_)
   {
      oss << SerializeStop(stop) << '\n';
   }

   return oss.str();
}

bool PaletteFile::SaveAs(const std::string& path) const
{
   std::ofstream f(path, std::ios_base::out | std::ios_base::trunc);
   if (!f)
   {
      logger_->warn("Could not open destination for writing: {}", path);
      return false;
   }

   f << ToPalText();

   return f.good();
}

} // namespace scwx::qt::util
