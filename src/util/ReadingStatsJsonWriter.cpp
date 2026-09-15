#include "ReadingStatsJsonWriter.h"

#include <cstdio>
#include <cstring>

namespace ReadingStatsJson {

namespace {

// Buffers small writes so a save costs a handful of SD writes rather than one per
// value, without holding any part of the document. 512 bytes is well under the
// smallest heap block the network paths need and never grows.
class BufferedEmitter {
  static constexpr size_t CAPACITY = 512;
  Sink& sink;
  char buffer[CAPACITY];
  size_t used = 0;

 public:
  explicit BufferedEmitter(Sink& sink) : sink(sink) {}
  ~BufferedEmitter() { flush(); }

  BufferedEmitter(const BufferedEmitter&) = delete;
  BufferedEmitter& operator=(const BufferedEmitter&) = delete;

  void flush() {
    if (used > 0) {
      sink.write(buffer, used);
      used = 0;
    }
  }

  void raw(const char* data, const size_t length) {
    if (length >= CAPACITY) {
      flush();
      sink.write(data, length);
      return;
    }
    if (used + length > CAPACITY) {
      flush();
    }
    memcpy(buffer + used, data, length);
    used += length;
  }

  void raw(const char* text) { raw(text, strlen(text)); }
  void ch(const char c) { raw(&c, 1); }

  // JSON string escaping, matching ArduinoJson's writeChar exactly. Its escape
  // table covers only " \\ \b \f \n \r \t; every other non-zero byte is written
  // raw, and a NUL becomes \u0000. So UTF-8 text — accents, curly quotes, CJK —
  // passes through unchanged, as it already does.
  //
  // Writing other control characters raw rather than as \u00XX is, strictly, a
  // JSON-spec violation on ArduinoJson's part. It is reproduced here deliberately:
  // this writer's contract is byte-identical output, and diverging would mean the
  // live file, the backups and the browser editor's export stopped matching. Such
  // bytes would have to come from a malformed EPUB's metadata to appear at all.
  void string(const std::string& value) {
    ch('"');
    for (const char c : value) {
      switch (c) {
        case '"': raw("\\\""); break;
        case '\\': raw("\\\\"); break;
        case '\b': raw("\\b"); break;
        case '\f': raw("\\f"); break;
        case '\n': raw("\\n"); break;
        case '\r': raw("\\r"); break;
        case '\t': raw("\\t"); break;
        case '\0': raw("\\u0000"); break;
        default: ch(c); break;
      }
    }
    ch('"');
  }

  void number(const uint64_t value) {
    char digits[21];
    const int length = snprintf(digits, sizeof(digits), "%llu", static_cast<unsigned long long>(value));
    if (length > 0) {
      raw(digits, static_cast<size_t>(length));
    }
  }

  void boolean(const bool value) { raw(value ? "true" : "false"); }

  // "key":  — the comma before it is the caller's business, since only the caller
  // knows whether a conditional field was actually emitted.
  void key(const char* name) {
    string(std::string(name));
    ch(':');
  }
};

void writeDayArray(BufferedEmitter& out, const std::vector<ReadingDayStats>& days) {
  out.ch('[');
  bool first = true;
  for (const auto& day : days) {
    if (!first) out.ch(',');
    first = false;
    out.ch('{');
    out.key("dayOrdinal");
    out.number(day.dayOrdinal);
    out.ch(',');
    out.key("readingMs");
    out.number(day.readingMs);
    out.ch('}');
  }
  out.ch(']');
}

}  // namespace

void writeDocument(Sink& sink, const std::vector<ReadingDayStats>& readingDays,
                   const std::vector<ReadingDayStats>& legacyReadingDays,
                   const std::vector<ReadingSessionLogEntry>& sessionLog,
                   const std::vector<ReadingBookStats>& books) {
  BufferedEmitter out(sink);

  out.ch('{');
  out.key("formatVersion");
  out.number(6);

  out.ch(',');
  out.key("readingDays");
  writeDayArray(out, readingDays);

  out.ch(',');
  out.key("legacyReadingDays");
  writeDayArray(out, legacyReadingDays);

  out.ch(',');
  out.key("sessionLog");
  out.ch('[');
  bool firstSession = true;
  for (const auto& session : sessionLog) {
    if (!firstSession) out.ch(',');
    firstSession = false;
    out.ch('{');
    out.key("dayOrdinal");
    out.number(session.dayOrdinal);
    out.ch(',');
    out.key("sessionMs");
    out.number(session.sessionMs);
    // Both fields are omitted when empty, as the ArduinoJson version does. A
    // missing field and an empty one read identically in both the firmware and
    // the browser editor, so this is purely about matching the existing bytes.
    if (!session.bookId.empty()) {
      out.ch(',');
      out.key("bookId");
      out.string(session.bookId);
    }
    if (!session.path.empty()) {
      out.ch(',');
      out.key("path");
      out.string(session.path);
    }
    out.ch('}');
  }
  out.ch(']');

  out.ch(',');
  out.key("books");
  out.ch('[');
  bool firstBook = true;
  for (const auto& book : books) {
    if (!firstBook) out.ch(',');
    firstBook = false;
    out.ch('{');

    out.key("bookId");
    out.string(book.bookId);

    out.ch(',');
    out.key("path");
    out.string(book.path);

    out.ch(',');
    out.key("knownPaths");
    out.ch('[');
    bool firstPath = true;
    for (const auto& knownPath : book.knownPaths) {
      if (!firstPath) out.ch(',');
      firstPath = false;
      out.string(knownPath);
    }
    out.ch(']');

    out.ch(',');
    out.key("title");
    out.string(book.title);

    out.ch(',');
    out.key("author");
    out.string(book.author);

    out.ch(',');
    out.key("coverBmpPath");
    out.string(book.coverBmpPath);

    out.ch(',');
    out.key("chapterTitle");
    out.string(book.chapterTitle);

    out.ch(',');
    out.key("totalReadingMs");
    out.number(book.totalReadingMs);

    out.ch(',');
    out.key("sessions");
    out.number(book.sessions);

    out.ch(',');
    out.key("lastSessionMs");
    out.number(book.lastSessionMs);

    out.ch(',');
    out.key("firstReadAt");
    out.number(book.firstReadAt);

    out.ch(',');
    out.key("lastReadAt");
    out.number(book.lastReadAt);

    out.ch(',');
    out.key("completedAt");
    out.number(book.completedAt);

    out.ch(',');
    out.key("lastProgressPercent");
    out.number(book.lastProgressPercent);

    out.ch(',');
    out.key("chapterProgressPercent");
    out.number(book.chapterProgressPercent);

    out.ch(',');
    out.key("completed");
    out.boolean(book.completed);

    out.ch(',');
    out.key("readingDays");
    writeDayArray(out, book.readingDays);

    out.ch('}');
  }
  out.ch(']');

  out.ch('}');
  out.flush();
}

}  // namespace ReadingStatsJson
