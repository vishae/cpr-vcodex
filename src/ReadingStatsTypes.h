#pragma once

// Plain data types for the reading-stats store, split out of ReadingStatsStore.h
// so code that only touches the data — the streaming serialiser, and its host
// test — doesn't have to drag in settings, the display HAL and ArduinoJson
// (CGV-BUG-016). ReadingStatsStore.h includes this, so nothing else changed.

#include <cstdint>
#include <string>
#include <vector>

struct ReadingDayStats {
  uint32_t dayOrdinal = 0;
  uint64_t readingMs = 0;
};

struct ReadingBookStats {
  std::string bookId;
  std::string path;
  std::vector<std::string> knownPaths;
  std::string title;
  std::string author;
  std::string coverBmpPath;
  std::string chapterTitle;
  std::vector<ReadingDayStats> readingDays;
  uint64_t totalReadingMs = 0;
  uint32_t sessions = 0;
  uint32_t lastSessionMs = 0;
  uint32_t firstReadAt = 0;
  uint32_t lastReadAt = 0;
  uint32_t completedAt = 0;
  uint8_t lastProgressPercent = 0;
  uint8_t chapterProgressPercent = 0;
  bool completed = false;
};

struct ReadingSessionSnapshot {
  bool valid = false;
  uint32_t serial = 0;
  std::string bookId;
  std::string path;
  uint32_t sessionMs = 0;
  bool counted = false;
  bool completedThisSession = false;
  uint8_t startProgressPercent = 0;
  uint8_t endProgressPercent = 0;
};

struct ReadingSessionLogEntry {
  uint32_t dayOrdinal = 0;
  uint32_t sessionMs = 0;
  std::string bookId;
  std::string path;
};
