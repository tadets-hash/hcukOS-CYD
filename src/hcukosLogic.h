#pragma once
// hcukOS CYD v0.1.0-beta.3 pure logic helpers (host-testable in pio test -e native).
// Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

#define HCUKOS_CYD_VERSION "v0.1.0-beta.3"
#define HCUKOS_STRATUM_UA "hcukOS/0.1.0-beta.3 (CYD)"
#define HCUKOS_CREDIT "Designed, directed, and hardware-tested by @HashChaserUK \xC2\xB7 Built with Grok Bot"
#define HCUKOS_FACTORY_POOL_URL "stratum.directpool.io"
#define HCUKOS_FACTORY_POOL_PORT 3333
#define HCUKOS_FACTORY_JFF_ADDR "bc1qjrgpckpzygr3k2805zkrtaljq72yhevacw6p84"

// ------------------------------------------------ Quiet Hours window logic --
// nowMin, startMin, endMin are minutes since midnight [0..1439].
// Supports both same-day windows (start < end) and overnight wrap (start > end).
// Equal start == end means an empty window (never active).
static inline bool hcukIsInQuietHours(int nowMin, int startMin, int endMin)
{
  if (nowMin < 0 || nowMin >= 1440) return false;
  if (startMin < 0 || startMin >= 1440 || endMin < 0 || endMin >= 1440) return false;
  if (startMin == endMin) return false;
  if (startMin < endMin)
    return nowMin >= startMin && nowMin < endMin;
  // Overnight wrap (e.g. 22:00 -> 07:00)
  return nowMin >= startMin || nowMin < endMin;
}

// --------------------------------------------- Factory-default banner rule --
// True ONLY when BOTH the factory pool (stratum.directpool.io:3333) AND
// the Justice for Fury address are active (ignores .worker suffix).
static inline bool hcukStrEqIgnoreCase(const char *a, const char *b)
{
  if (!a || !b) return false;
  while (*a && *b)
  {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
      return false;
    ++a;
    ++b;
  }
  return *a == '\0' && *b == '\0';
}

static inline bool hcukIsFactoryDefault(const char *poolUrl, int poolPort, const char *wallet)
{
  if (!poolUrl || !wallet) return false;
  if (poolPort != HCUKOS_FACTORY_POOL_PORT) return false;
  if (!hcukStrEqIgnoreCase(poolUrl, HCUKOS_FACTORY_POOL_URL)) return false;
  const char *dot = strchr(wallet, '.');
  const size_t addrLen = dot ? (size_t)(dot - wallet) : strlen(wallet);
  const size_t jffLen = strlen(HCUKOS_FACTORY_JFF_ADDR);
  if (addrLen != jffLen) return false;
  for (size_t i = 0; i < jffLen; ++i)
  {
    if (tolower((unsigned char)wallet[i]) != tolower((unsigned char)HCUKOS_FACTORY_JFF_ADDR[i]))
      return false;
  }
  return true;
}

// ------------------------------------------ Unified Device Name / Hostname --
// Sanitizes Device Name to an mDNS/RFC-1123 hostname (lowercase a-z, 0-9, '-').
static inline void hcukSanitizeHostname(const char *deviceName, char *out, size_t outSize)
{
  if (!out || outSize == 0) return;
  size_t w = 0;
  bool lastDash = true; // avoid leading '-'
  if (deviceName)
  {
    for (size_t i = 0; deviceName[i] && w + 1 < outSize && w < 32; ++i)
    {
      unsigned char c = (unsigned char)deviceName[i];
      if (isalnum(c))
      {
        out[w++] = (char)tolower(c);
        lastDash = false;
      }
      else if (!lastDash && (c == '-' || c == '_' || c == ' ' || c == '.'))
      {
        out[w++] = '-';
        lastDash = true;
      }
    }
  }
  while (w > 0 && out[w - 1] == '-') --w;
  if (w == 0)
  {
    snprintf(out, outSize, "hcukos-cyd");
  }
  else
  {
    out[w] = '\0';
  }
}

// Formats the Stratum worker username: if wallet already has '.worker', keeps
// it untouched; otherwise appends '.<sanitizedDeviceName>' when deviceName is set.
static inline void hcukFormatStratumWorker(const char *wallet, const char *deviceName, char *out, size_t outSize)
{
  if (!out || outSize == 0) return;
  if (!wallet)
  {
    out[0] = '\0';
    return;
  }
  if (strchr(wallet, '.') != nullptr || !deviceName || !deviceName[0])
  {
    snprintf(out, outSize, "%s", wallet);
    return;
  }
  char worker[33];
  size_t w = 0;
  for (size_t i = 0; deviceName[i] && w + 1 < sizeof(worker); ++i)
  {
    unsigned char c = (unsigned char)deviceName[i];
    if (isalnum(c) || c == '-' || c == '_')
      worker[w++] = (char)c;
    else if (c == ' ')
      worker[w++] = '-';
  }
  worker[w] = '\0';
  if (w == 0)
  {
    snprintf(out, outSize, "%s", wallet);
    return;
  }
  snprintf(out, outSize, "%s.%s", wallet, worker);
}

// -------------------------------------------- 365-Day UTC Daily Best Ring --
// 365 * 8 bytes = 2,920 bytes (+ 16-byte header = 2,936 bytes on SPIFFS).
static constexpr uint32_t HCUK_RING_MAGIC = 0x48434452UL; // "HCDR"
static constexpr uint16_t HCUK_RING_VER = 1;
static constexpr uint16_t HCUK_RING_DAYS = 365;

struct DailyBestEntry
{
  uint32_t dayIndex; // UTC epoch / 86400
  float bestDiff;
};

struct DailyRingStore
{
  uint32_t magic;
  uint16_t version;
  uint16_t reserved;
  uint32_t firstDayIndex; // earliest UTC day recorded (for stepped highlight rule)
  uint32_t lastDayIndex;
  DailyBestEntry slots[HCUK_RING_DAYS];
};

struct RollingBestSummary
{
  uint32_t historyDays; // 1 = Day 1, 2 = Day 2, etc.
  double w1d;
  double w7d;
  double w30d;
  double w60d;
  double w90d;
  double w180d;
  double w365d;
  bool lit1d;
  bool lit7d;
  bool lit30d;
  bool lit60d;
  bool lit90d;
  bool lit180d;
  bool lit365d;
};

static inline void hcukDailyRingInit(DailyRingStore &ring)
{
  memset(&ring, 0, sizeof(ring));
  ring.magic = HCUK_RING_MAGIC;
  ring.version = HCUK_RING_VER;
}

static inline bool hcukDailyRingValid(const DailyRingStore &ring)
{
  return ring.magic == HCUK_RING_MAGIC && ring.version == HCUK_RING_VER;
}

// Returns true if the ring was modified (caller should schedule a Core 0 flush).
static inline bool hcukDailyRingRecord(DailyRingStore &ring, uint32_t dayIndex, double diff)
{
  if (dayIndex < 19000UL || !(diff > 0.0)) // 19000 ~= Jan 2022
    return false;
  bool changed = false;
  if (ring.firstDayIndex == 0 || dayIndex < ring.firstDayIndex)
  {
    ring.firstDayIndex = dayIndex;
    changed = true;
  }
  if (dayIndex > ring.lastDayIndex)
  {
    ring.lastDayIndex = dayIndex;
    changed = true;
  }
  DailyBestEntry &slot = ring.slots[dayIndex % HCUK_RING_DAYS];
  const float fDiff = (float)diff;
  if (slot.dayIndex != dayIndex)
  {
    slot.dayIndex = dayIndex;
    slot.bestDiff = fDiff;
    changed = true;
  }
  else if (fDiff > slot.bestDiff)
  {
    slot.bestDiff = fDiff;
    changed = true;
  }
  return changed;
}

static inline double hcukDailyRingGetDay(const DailyRingStore &ring, uint32_t dayIndex)
{
  if (dayIndex == 0) return 0.0;
  const DailyBestEntry &slot = ring.slots[dayIndex % HCUK_RING_DAYS];
  return (slot.dayIndex == dayIndex && slot.bestDiff > 0.0f) ? (double)slot.bestDiff : 0.0;
}

static inline double hcukDailyRingMaxWindow(const DailyRingStore &ring, uint32_t todayDayIndex, uint32_t windowDays)
{
  if (todayDayIndex == 0 || windowDays == 0) return 0.0;
  if (windowDays > HCUK_RING_DAYS) windowDays = HCUK_RING_DAYS;
  const uint32_t minDay = (todayDayIndex + 1 > windowDays) ? (todayDayIndex + 1 - windowDays) : 0;
  double best = 0.0;
  for (uint16_t i = 0; i < HCUK_RING_DAYS; ++i)
  {
    const DailyBestEntry &e = ring.slots[i];
    if (e.dayIndex >= minDay && e.dayIndex <= todayDayIndex && (double)e.bestDiff > best)
      best = (double)e.bestDiff;
  }
  return best;
}

// Locked stepped highlight rule:
//   All-Time: always lit
//   1D (24H): Day 1+ (historyDays >= 1)
//   7D:       Day 2+ (historyDays > 1)
//   30D:      Day 8+ (historyDays > 7)
//   60D:      Day 31+ (historyDays > 30)
//   90D:      Day 61+ (historyDays > 60)
//   180D:     Day 91+ (historyDays > 90)
//   365D:     Day 181+ (historyDays > 180)
static inline RollingBestSummary hcukDailyRingComputeRolling(const DailyRingStore &ring, uint32_t todayDayIndex, double fallbackToday)
{
  RollingBestSummary s;
  memset(&s, 0, sizeof(s));
  if (todayDayIndex > 0 && ring.firstDayIndex > 0 && todayDayIndex >= ring.firstDayIndex)
    s.historyDays = (todayDayIndex - ring.firstDayIndex) + 1;
  else
    s.historyDays = 1;

  s.w1d = hcukDailyRingMaxWindow(ring, todayDayIndex, 1);
  if (fallbackToday > s.w1d) s.w1d = fallbackToday;
  s.w7d = hcukDailyRingMaxWindow(ring, todayDayIndex, 7);
  if (s.w1d > s.w7d) s.w7d = s.w1d;
  s.w30d = hcukDailyRingMaxWindow(ring, todayDayIndex, 30);
  if (s.w7d > s.w30d) s.w30d = s.w7d;
  s.w60d = hcukDailyRingMaxWindow(ring, todayDayIndex, 60);
  if (s.w30d > s.w60d) s.w60d = s.w30d;
  s.w90d = hcukDailyRingMaxWindow(ring, todayDayIndex, 90);
  if (s.w60d > s.w90d) s.w90d = s.w60d;
  s.w180d = hcukDailyRingMaxWindow(ring, todayDayIndex, 180);
  if (s.w90d > s.w180d) s.w180d = s.w90d;
  s.w365d = hcukDailyRingMaxWindow(ring, todayDayIndex, 365);
  if (s.w180d > s.w365d) s.w365d = s.w180d;

  s.lit1d = (s.historyDays >= 1);
  s.lit7d = (s.historyDays > 1);
  s.lit30d = (s.historyDays > 7);
  s.lit60d = (s.historyDays > 30);
  s.lit90d = (s.historyDays > 60);
  s.lit180d = (s.historyDays > 90);
  s.lit365d = (s.historyDays > 180);
  return s;
}

// Convert UTC dayIndex (days since 1970-01-01) to "YYYY-MM-DD".
static inline void hcukDayIndexToIsoDate(uint32_t dayIndex, char *out, size_t outSize)
{
  if (!out || outSize < 11) return;
  int64_t z = (int64_t)dayIndex + 719468;
  int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  uint32_t doe = (uint32_t)(z - era * 146097);
  uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t y = (int64_t)yoe + era * 400;
  uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  uint32_t mp = (5 * doy + 2) / 153;
  uint32_t d = doy - (153 * mp + 2) / 5 + 1;
  uint32_t m = mp < 10 ? mp + 3 : mp - 9;
  y += (m <= 2);
  snprintf(out, outSize, "%04d-%02u-%02u", (int)y, (unsigned)m, (unsigned)d);
}
