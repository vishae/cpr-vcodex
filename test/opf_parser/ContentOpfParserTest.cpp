// Host tests for ContentOpfParser's metadata extraction, with a focus on the two
// series forms: EPUB 2's calibre:series meta tags and EPUB 3's
// belongs-to-collection with its refining group-position / collection-type.
//
// The parser is device code — it derives from Arduino's Print and writes a temp
// manifest index through the SD storage layer — so stubs/ supplies host stand-ins
// for Print, FsFile/Storage, the logging macros, Arduino String, and CssParser.
// Everything under test is the real ContentOpfParser.cpp.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

#include "ContentOpfParser.h"

StorageStub Storage;

// Never called: every test passes a null cache, so the spine branch is skipped.
void BookMetadataCache::createSpineEntry(const std::string&) {}

static int testsPassed = 0;
static int testsFailed = 0;

#define ASSERT_EQ(a, b)                                                                  \
  do {                                                                                   \
    auto _a = (a);                                                                       \
    auto _b = (b);                                                                       \
    if (_a != _b) {                                                                      \
      fprintf(stderr, "  FAIL: %s:%d: %s != expected\n", __FILE__, __LINE__, #a);        \
      testsFailed++;                                                                     \
      return;                                                                            \
    }                                                                                    \
  } while (0)

namespace {

// Wraps a metadata block in the smallest package/manifest/spine an OPF needs.
std::string opf(const std::string& metadata, const char* packageVersion = "3.0") {
  return std::string(
             "<?xml version='1.0' encoding='utf-8'?>\n<package xmlns=\"http://www.idpf.org/2007/opf\" version=\"") +
         packageVersion +
         "\" unique-identifier=\"BookId\">\n  <metadata "
         "xmlns:dc=\"http://purl.org/dc/elements/1.1/\">\n" +
         metadata +
         "\n  </metadata>\n  <manifest><item id=\"t\" href=\"t.xhtml\" "
         "media-type=\"application/xhtml+xml\"/></manifest>\n  <spine><itemref idref=\"t\"/></spine>\n</package>\n";
}

struct Result {
  bool parsed = false;
  std::string title;
  std::string author;
  std::string series;
  float seriesIndex = -1.0f;
};

Result parse(const std::string& xml) {
  static const std::string cachePath = ".";
  static const std::string basePath;
  ContentOpfParser parser(cachePath, basePath, xml.size(), nullptr);
  Result r;
  if (!parser.setup()) {
    return r;
  }
  r.parsed = parser.write(reinterpret_cast<const uint8_t*>(xml.data()), xml.size()) == xml.size();
  r.title = parser.title;
  r.author = parser.author;
  r.series = parser.series;
  r.seriesIndex = parser.seriesIndex;
  return r;
}

}  // namespace

// ---------------------------------------------------------------- core metadata

void testTitleAndAuthor() {
  const auto r = parse(opf("    <dc:title>Night Watch</dc:title>\n    <dc:creator>Sergei Lukyanenko</dc:creator>"));
  ASSERT_EQ(r.parsed, true);
  ASSERT_EQ(r.title, std::string("Night Watch"));
  ASSERT_EQ(r.author, std::string("Sergei Lukyanenko"));
  testsPassed++;
}

void testNoSeriesLeavesFieldsEmpty() {
  const auto r = parse(opf("    <dc:title>Immortal</dc:title>"));
  ASSERT_EQ(r.parsed, true);
  ASSERT_EQ(r.series.empty(), true);
  ASSERT_EQ(r.seriesIndex, -1.0f);
  testsPassed++;
}

// -------------------------------------------------------------- calibre:series

void testCalibreSeries() {
  const auto r = parse(opf(
      "    <dc:title>Day Watch</dc:title>\n"
      "    <meta name=\"calibre:series\" content=\"Night Watch\"/>\n"
      "    <meta name=\"calibre:series_index\" content=\"2\"/>",
      "2.0"));
  ASSERT_EQ(r.series, std::string("Night Watch"));
  ASSERT_EQ(r.seriesIndex, 2.0f);
  testsPassed++;
}

void testCalibreSeriesFirstWins() {
  const auto r = parse(opf(
      "    <meta name=\"calibre:series\" content=\"First\"/>\n"
      "    <meta name=\"calibre:series\" content=\"Second\"/>",
      "2.0"));
  ASSERT_EQ(r.series, std::string("First"));
  testsPassed++;
}

// ------------------------------------------------- EPUB 3 belongs-to-collection

void testBelongsToCollection() {
  const auto r = parse(opf(
      "    <dc:title>Qiang Jin Jiu Vol. 8</dc:title>\n"
      "    <meta property=\"belongs-to-collection\" id=\"c1\">Ballad of Sword and Wine</meta>\n"
      "    <meta refines=\"#c1\" property=\"collection-type\">series</meta>\n"
      "    <meta refines=\"#c1\" property=\"group-position\">8</meta>"));
  ASSERT_EQ(r.series, std::string("Ballad of Sword and Wine"));
  ASSERT_EQ(r.seriesIndex, 8.0f);
  testsPassed++;
}

void testCollectionWithOpfPrefixedElements() {
  // Calibre's ebook-meta writes the prefixed spelling; ebook-polish writes the bare one.
  const auto r = parse(opf(
      "    <opf:meta property=\"belongs-to-collection\" id=\"c1\">Prefixed</opf:meta>\n"
      "    <opf:meta refines=\"#c1\" property=\"group-position\">3</opf:meta>"));
  ASSERT_EQ(r.series, std::string("Prefixed"));
  ASSERT_EQ(r.seriesIndex, 3.0f);
  testsPassed++;
}

void testCollectionTypeAbsentIsTreatedAsSeries() {
  // collection-type is optional in the spec; requiring it would drop real series.
  const auto r = parse(opf(
      "    <meta property=\"belongs-to-collection\" id=\"c1\">No Type Given</meta>\n"
      "    <meta refines=\"#c1\" property=\"group-position\">4</meta>"));
  ASSERT_EQ(r.series, std::string("No Type Given"));
  ASSERT_EQ(r.seriesIndex, 4.0f);
  testsPassed++;
}

void testExplicitSetCollectionIsDiscarded() {
  const auto r = parse(opf(
      "    <meta property=\"belongs-to-collection\" id=\"c1\">A Boxed Set</meta>\n"
      "    <meta refines=\"#c1\" property=\"collection-type\">set</meta>"));
  ASSERT_EQ(r.series.empty(), true);
  testsPassed++;
}

void testSetIsDiscardedSoALaterSeriesStillWins() {
  const auto r = parse(opf(
      "    <meta property=\"belongs-to-collection\" id=\"c1\">A Boxed Set</meta>\n"
      "    <meta refines=\"#c1\" property=\"collection-type\">set</meta>\n"
      "    <meta property=\"belongs-to-collection\" id=\"c2\">The Real Series</meta>\n"
      "    <meta refines=\"#c2\" property=\"collection-type\">series</meta>\n"
      "    <meta refines=\"#c2\" property=\"group-position\">2</meta>"));
  ASSERT_EQ(r.series, std::string("The Real Series"));
  ASSERT_EQ(r.seriesIndex, 2.0f);
  testsPassed++;
}

void testGroupPositionMatchesItsOwnCollectionId() {
  // A group-position refining a different collection must not be adopted.
  const auto r = parse(opf(
      "    <meta property=\"belongs-to-collection\" id=\"c1\">Wanted Series</meta>\n"
      "    <meta refines=\"#other\" property=\"group-position\">99</meta>"));
  ASSERT_EQ(r.series, std::string("Wanted Series"));
  ASSERT_EQ(r.seriesIndex, -1.0f);
  testsPassed++;
}

void testCollectionNameIsTrimmed() {
  const auto r = parse(opf("    <meta property=\"belongs-to-collection\" id=\"c1\">\n      Padded Name\n    </meta>"));
  ASSERT_EQ(r.series, std::string("Padded Name"));
  testsPassed++;
}

void testFractionalGroupPosition() {
  const auto r = parse(opf(
      "    <meta property=\"belongs-to-collection\" id=\"c1\">Side Stories</meta>\n"
      "    <meta refines=\"#c1\" property=\"group-position\">2.5</meta>"));
  ASSERT_EQ(r.seriesIndex, 2.5f);
  testsPassed++;
}

void testUnrelatedRefinesDoNotDisturbParsing() {
  const auto r = parse(opf(
      "    <dc:title id=\"t1\">Titled</dc:title>\n"
      "    <meta refines=\"#t1\" property=\"title-type\">main</meta>\n"
      "    <meta property=\"dcterms:modified\">2026-09-15T00:00:00Z</meta>\n"
      "    <meta property=\"belongs-to-collection\" id=\"c1\">Still Found</meta>"));
  ASSERT_EQ(r.title, std::string("Titled"));
  ASSERT_EQ(r.series, std::string("Still Found"));
  testsPassed++;
}

// -------------------------------------------------------------------- precedence

void testCalibreSeriesWinsWhenListedFirst() {
  const auto r = parse(opf(
      "    <meta name=\"calibre:series\" content=\"Legacy Wins\"/>\n"
      "    <meta name=\"calibre:series_index\" content=\"1\"/>\n"
      "    <meta property=\"belongs-to-collection\" id=\"c1\">Collection Loses</meta>\n"
      "    <meta refines=\"#c1\" property=\"group-position\">9</meta>"));
  ASSERT_EQ(r.series, std::string("Legacy Wins"));
  ASSERT_EQ(r.seriesIndex, 1.0f);
  testsPassed++;
}

void testCalibreSeriesWinsWhenListedSecond() {
  // Precedence must not depend on document order: promotion happens at </metadata>.
  const auto r = parse(opf(
      "    <meta property=\"belongs-to-collection\" id=\"c1\">Collection Loses</meta>\n"
      "    <meta refines=\"#c1\" property=\"group-position\">9</meta>\n"
      "    <meta name=\"calibre:series\" content=\"Legacy Wins\"/>\n"
      "    <meta name=\"calibre:series_index\" content=\"1\"/>"));
  ASSERT_EQ(r.series, std::string("Legacy Wins"));
  ASSERT_EQ(r.seriesIndex, 1.0f);
  testsPassed++;
}

void testCollectionFillsIndexWhenCalibreIndexMissing() {
  const auto r = parse(opf(
      "    <meta property=\"belongs-to-collection\" id=\"c1\">Collection Name</meta>\n"
      "    <meta refines=\"#c1\" property=\"group-position\">6</meta>"));
  ASSERT_EQ(r.series, std::string("Collection Name"));
  ASSERT_EQ(r.seriesIndex, 6.0f);
  testsPassed++;
}

// --------------------------------------------------------- known limitation

void testRefinesBeforeCollectionLosesTheIndexOnly() {
  // Documented limitation: a refining element that precedes its collection can't be
  // matched, since the id isn't known yet. The name still survives; only the number
  // is lost. Calibre writes collection-first, so no real file hits this.
  const auto r = parse(opf(
      "    <meta refines=\"#c1\" property=\"group-position\">5</meta>\n"
      "    <meta property=\"belongs-to-collection\" id=\"c1\">Out Of Order</meta>"));
  ASSERT_EQ(r.series, std::string("Out Of Order"));
  ASSERT_EQ(r.seriesIndex, -1.0f);
  testsPassed++;
}

int main() {
  testTitleAndAuthor();
  testNoSeriesLeavesFieldsEmpty();
  testCalibreSeries();
  testCalibreSeriesFirstWins();
  testBelongsToCollection();
  testCollectionWithOpfPrefixedElements();
  testCollectionTypeAbsentIsTreatedAsSeries();
  testExplicitSetCollectionIsDiscarded();
  testSetIsDiscardedSoALaterSeriesStillWins();
  testGroupPositionMatchesItsOwnCollectionId();
  testCollectionNameIsTrimmed();
  testFractionalGroupPosition();
  testUnrelatedRefinesDoNotDisturbParsing();
  testCalibreSeriesWinsWhenListedFirst();
  testCalibreSeriesWinsWhenListedSecond();
  testCollectionFillsIndexWhenCalibreIndexMissing();
  testRefinesBeforeCollectionLosesTheIndexOnly();

  printf("\n=== Results: %d passed, %d failed ===\n", testsPassed, testsFailed);
  return testsFailed > 0 ? 1 : 0;
}
