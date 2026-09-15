// Asserts the streaming reading-stats serialiser (BUG-016) produces byte-for-byte
// the same document as the ArduinoJson tree it replaces.
//
// The reference below is a verbatim copy of the building code from
// JsonSettingsIO::saveReadingStats as it stood before the change. That is the
// point: the test's claim is "new output == old output", so the old code is the
// oracle. If the reference is ever edited, it must be edited to match whatever
// the firmware actually does, never to match the streaming writer.
#include <ArduinoJson.h>

#include <cstdio>
#include <string>
#include <vector>

#include "ReadingStatsJsonWriter.h"

static int testsPassed = 0;
static int testsFailed = 0;

namespace {

struct StringSink final : ReadingStatsJson::Sink {
  std::string out;
  void write(const char* data, const size_t length) override { out.append(data, length); }
};

// --- reference implementation: the pre-change ArduinoJson path, copied verbatim ---
std::string referenceSerialise(const std::vector<ReadingDayStats>& readingDays,
                               const std::vector<ReadingDayStats>& legacyReadingDays,
                               const std::vector<ReadingSessionLogEntry>& sessionLog,
                               const std::vector<ReadingBookStats>& books) {
  JsonDocument doc;
  doc["formatVersion"] = 6;

  JsonArray days = doc["readingDays"].to<JsonArray>();
  for (const auto& day : readingDays) {
    JsonObject dayObj = days.add<JsonObject>();
    dayObj["dayOrdinal"] = day.dayOrdinal;
    dayObj["readingMs"] = day.readingMs;
  }

  JsonArray legacyDays = doc["legacyReadingDays"].to<JsonArray>();
  for (const auto& day : legacyReadingDays) {
    JsonObject dayObj = legacyDays.add<JsonObject>();
    dayObj["dayOrdinal"] = day.dayOrdinal;
    dayObj["readingMs"] = day.readingMs;
  }

  JsonArray sessions = doc["sessionLog"].to<JsonArray>();
  for (const auto& session : sessionLog) {
    JsonObject sessionObj = sessions.add<JsonObject>();
    sessionObj["dayOrdinal"] = session.dayOrdinal;
    sessionObj["sessionMs"] = session.sessionMs;
    if (!session.bookId.empty()) {
      sessionObj["bookId"] = session.bookId;
    }
    if (!session.path.empty()) {
      sessionObj["path"] = session.path;
    }
  }

  JsonArray bookArray = doc["books"].to<JsonArray>();
  for (const auto& book : books) {
    JsonObject obj = bookArray.add<JsonObject>();
    obj["bookId"] = book.bookId;
    obj["path"] = book.path;
    JsonArray knownPaths = obj["knownPaths"].to<JsonArray>();
    for (const auto& knownPath : book.knownPaths) {
      knownPaths.add(knownPath);
    }
    obj["title"] = book.title;
    obj["author"] = book.author;
    obj["coverBmpPath"] = book.coverBmpPath;
    obj["chapterTitle"] = book.chapterTitle;
    obj["totalReadingMs"] = book.totalReadingMs;
    obj["sessions"] = book.sessions;
    obj["lastSessionMs"] = book.lastSessionMs;
    obj["firstReadAt"] = book.firstReadAt;
    obj["lastReadAt"] = book.lastReadAt;
    obj["completedAt"] = book.completedAt;
    obj["lastProgressPercent"] = book.lastProgressPercent;
    obj["chapterProgressPercent"] = book.chapterProgressPercent;
    obj["completed"] = book.completed;

    JsonArray bookDays = obj["readingDays"].to<JsonArray>();
    for (const auto& day : book.readingDays) {
      JsonObject dayObj = bookDays.add<JsonObject>();
      dayObj["dayOrdinal"] = day.dayOrdinal;
      dayObj["readingMs"] = day.readingMs;
    }
  }

  std::string out;
  serializeJson(doc, out);
  return out;
}

std::string streamSerialise(const std::vector<ReadingDayStats>& readingDays,
                            const std::vector<ReadingDayStats>& legacyReadingDays,
                            const std::vector<ReadingSessionLogEntry>& sessionLog,
                            const std::vector<ReadingBookStats>& books) {
  StringSink sink;
  ReadingStatsJson::writeDocument(sink, readingDays, legacyReadingDays, sessionLog, books);
  return sink.out;
}

void check(const char* name, const std::vector<ReadingDayStats>& readingDays,
           const std::vector<ReadingDayStats>& legacyReadingDays,
           const std::vector<ReadingSessionLogEntry>& sessionLog, const std::vector<ReadingBookStats>& books) {
  const std::string expected = referenceSerialise(readingDays, legacyReadingDays, sessionLog, books);
  const std::string actual = streamSerialise(readingDays, legacyReadingDays, sessionLog, books);
  if (expected == actual) {
    testsPassed++;
    return;
  }
  testsFailed++;
  fprintf(stderr, "  FAIL: %s\n", name);
  size_t i = 0;
  while (i < expected.size() && i < actual.size() && expected[i] == actual[i]) i++;
  fprintf(stderr, "    diverges at byte %zu\n", i);
  fprintf(stderr, "    expected: ...%.60s\n", expected.c_str() + (i > 20 ? i - 20 : 0));
  fprintf(stderr, "    actual:   ...%.60s\n", actual.c_str() + (i > 20 ? i - 20 : 0));
}

ReadingDayStats day(const uint32_t ordinal, const uint64_t ms) {
  ReadingDayStats d;
  d.dayOrdinal = ordinal;
  d.readingMs = ms;
  return d;
}

ReadingSessionLogEntry session(const uint32_t ordinal, const uint32_t ms, const std::string& bookId,
                               const std::string& path) {
  ReadingSessionLogEntry s;
  s.dayOrdinal = ordinal;
  s.sessionMs = ms;
  s.bookId = bookId;
  s.path = path;
  return s;
}

ReadingBookStats book(const std::string& title, const std::string& author) {
  ReadingBookStats b;
  b.bookId = "645f0a3a2ab9e0af66ec0e3129b64540";
  b.path = "/books/" + title + ".epub";
  b.knownPaths = {b.path};
  b.title = title;
  b.author = author;
  b.coverBmpPath = "/.crosspoint/epub_2724900001/cover.bmp";
  b.chapterTitle = "Chapter 70";
  b.totalReadingMs = 206237;
  b.sessions = 4;
  b.lastSessionMs = 657372;
  b.firstReadAt = 1789442339;
  b.lastReadAt = 1789451570;
  b.completedAt = 0;
  b.lastProgressPercent = 1;
  b.chapterProgressPercent = 2;
  b.completed = false;
  b.readingDays = {day(20710, 657372)};
  return b;
}

}  // namespace

void testEmptyStore() { check("empty store", {}, {}, {}, {}); }

void testTypicalStore() {
  check("typical store", {day(20710, 337408), day(20711, 1200)}, {},
        {session(20710, 657372, "645f0a3a", "/books/Vol 2.epub")},
        {book("After the Disabled God of War Became My Concubine Vol. 3", "Liu Gou Hua")});
}

void testSessionWithoutBookIdOrPath() {
  // Both optional fields omitted — the two-key session object.
  check("session with neither optional field", {}, {}, {session(20710, 5000, "", "")}, {});
}

void testSessionWithOnlyBookId() {
  check("session with bookId only", {}, {}, {session(20710, 5000, "abc", "")}, {});
}

void testSessionWithOnlyPath() {
  check("session with path only", {}, {}, {session(20710, 5000, "", "/books/x.epub")}, {});
}

void testQuotesAndBackslashes() {
  check("quotes and backslashes in strings", {}, {}, {},
        {book("He said \"hello\" \\ goodbye", "A\\B \"C\"")});
}

void testNonAscii() {
  // UTF-8 must pass through unescaped: CJK, accents, curly quotes, an em dash.
  check("non-ascii text", {}, {}, {}, {book("千金裘 — Qiáng Jìn Jiǔ", "唐酒卿 “TJQ”")});
}

void testControlCharacters() {
  check("control characters", {}, {}, {}, {book("line\nbreak\ttab\rreturn", "bell\x07 and \x1f")});
}

void testEmbeddedNul() {
  // std::string can hold a NUL; ArduinoJson writes \u0000 for it, uniquely among
  // the control characters. Asserted so that special case can't quietly drift.
  ReadingBookStats b = book("before", "after");
  b.title = std::string("mid\0dle", 7);
  check("embedded NUL", {}, {}, {}, {b});
}

void testRawControlCharactersArePreserved() {
  // ArduinoJson writes control characters other than the short escapes raw, which
  // is a spec violation this writer reproduces on purpose. Pinned here so the
  // decision is visible rather than incidental.
  check("raw control characters", {}, {}, {}, {book("bell\x07 unit\x1f", "A")});
}

void testEmptyStringsEverywhere() {
  ReadingBookStats b;
  b.path = "/books/x.epub";  // the loader skips a book with no path, so keep one
  check("empty strings", {}, {}, {}, {b});
}

void testLargeValues() {
  ReadingBookStats b = book("Big", "Numbers");
  b.totalReadingMs = 18446744073709551615ULL;  // uint64 max
  b.sessions = 4294967295U;                    // uint32 max
  b.lastProgressPercent = 255;                 // uint8 max
  check("boundary numeric values", {day(4294967295U, 18446744073709551615ULL)}, {}, {}, {b});
}

void testLegacyDaysPopulated() {
  check("legacy reading days", {day(20710, 100)}, {day(20700, 200), day(20701, 300)}, {}, {});
}

void testManyEntriesCrossesBufferBoundary() {
  // The emitter flushes at 512 bytes; this spans many flushes, catching any
  // boundary bug that a small document would hide.
  std::vector<ReadingSessionLogEntry> sessions;
  std::vector<ReadingDayStats> days;
  for (uint32_t i = 0; i < 400; i++) {
    sessions.push_back(session(20000 + i, i * 1000 + 1, "id" + std::to_string(i), "/books/book " + std::to_string(i) + ".epub"));
    days.push_back(day(20000 + i, i * 7919ULL));
  }
  check("400 sessions across buffer flushes", days, {}, sessions, {});
}

void testKnownPathsVariants() {
  ReadingBookStats none = book("No known paths", "A");
  none.knownPaths.clear();
  ReadingBookStats many = book("Many known paths", "B");
  many.knownPaths = {"/books/a.epub", "/books/b.epub", "/books/c \"quoted\".epub"};
  check("knownPaths empty and multiple", {}, {}, {}, {none, many});
}

int main() {
  testEmptyStore();
  testTypicalStore();
  testSessionWithoutBookIdOrPath();
  testSessionWithOnlyBookId();
  testSessionWithOnlyPath();
  testQuotesAndBackslashes();
  testNonAscii();
  testControlCharacters();
  testEmbeddedNul();
  testRawControlCharactersArePreserved();
  testEmptyStringsEverywhere();
  testLargeValues();
  testLegacyDaysPopulated();
  testManyEntriesCrossesBufferBoundary();
  testKnownPathsVariants();

  printf("\n=== Results: %d passed, %d failed ===\n", testsPassed, testsFailed);
  return testsFailed > 0 ? 1 : 0;
}
