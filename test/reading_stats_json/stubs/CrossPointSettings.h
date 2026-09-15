#pragma once
// Host stub: ReadingStatsStore.h pulls settings in only for the daily-goal helper,
// which the serialiser never touches.
#include <cstdint>
struct CrossPointSettingsStub {
  uint64_t getDailyGoalMs() const { return 0; }
};
inline CrossPointSettingsStub SETTINGS;
