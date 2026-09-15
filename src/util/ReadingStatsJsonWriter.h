#pragma once

#include <cstddef>
#include <vector>

#include "ReadingStatsTypes.h"

// Streaming serialiser for the reading-stats document (BUG-016).
//
// The document used to be built as an in-memory ArduinoJson tree and then
// serialised, which meant holding a second, heavier copy of the whole reading
// history alongside the store's own. On a 380 KB device that allocation fails
// once the history grows — and because the pre-network save is what fails, the
// memory release it guards never runs and TLS dies with it.
//
// This writes the same bytes straight out of the store's own vectors, one value
// at a time, so peak cost is a fixed buffer rather than the size of the history.
// Output is byte-for-byte identical to the ArduinoJson form, which the host test
// in test/reading_stats_json asserts against ArduinoJson itself — it has to be:
// the same function writes the live file, the rollback backup, the dated
// autobackups, and the export the browser stats editor reads.
namespace ReadingStatsJson {

// Destination for serialised bytes. Implemented over a file on device and over a
// std::string in tests; the writer itself does no I/O and cannot fail.
struct Sink {
  virtual ~Sink() = default;
  virtual void write(const char* data, size_t length) = 0;
};

// A Sink that counts bytes without storing them, for the write-integrity check.
class CountingSink final : public Sink {
  size_t total = 0;

 public:
  void write(const char*, const size_t length) override { total += length; }
  size_t count() const { return total; }
};

// Writes the complete format-version-6 document. Key order, conditional field
// omission and escaping all match the ArduinoJson implementation exactly.
void writeDocument(Sink& sink, const std::vector<ReadingDayStats>& readingDays,
                   const std::vector<ReadingDayStats>& legacyReadingDays,
                   const std::vector<ReadingSessionLogEntry>& sessionLog,
                   const std::vector<ReadingBookStats>& books);

}  // namespace ReadingStatsJson
