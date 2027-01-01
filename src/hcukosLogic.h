#pragma once
// hcukOS CYD/ESP32 v0.1.0-beta.6 pure logic helpers (host-testable in pio test -e native).
// Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#define HCUKOS_CYD_VERSION "v0.1.0-beta.6"
#if defined(ESP32_S3_HEADLESS) || defined(CONFIG_IDF_TARGET_ESP32S3)
#define HCUKOS_STRATUM_UA "hcukOS/0.1.0-beta.6 (ESP32-S3)"
#elif defined(ESP32_WROOM_HEADLESS) || defined(NO_DISPLAY)
#define HCUKOS_STRATUM_UA "hcukOS/0.1.0-beta.6 (ESP32)"
#else
#define HCUKOS_STRATUM_UA "hcukOS/0.1.0-beta.6 (CYD)"
#endif
#define HCUKOS_GITHUB_REPO "tadets-hash/hcukOS-CYD"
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
#if defined(ESP32_S3_HEADLESS) || defined(CONFIG_IDF_TARGET_ESP32S3)
    snprintf(out, outSize, "hcukos-esp32s3");
#elif defined(ESP32_WROOM_HEADLESS) || defined(NO_DISPLAY)
    snprintf(out, outSize, "hcukos-esp32");
#else
    snprintf(out, outSize, "hcukos-cyd");
#endif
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

// -------------------------------------------- Full Semver Comparison ------
// Compares full semver strings including optional leading 'v' and pre-release
// identifiers (e.g. v0.1.0-beta.5 < v0.1.0-beta.5 < v0.1.0-rc.1 < v0.1.0).
// Returns >0 if a > b, <0 if a < b, 0 if equal.
static inline int hcukComparePreId(const char *a, size_t alen, const char *b, size_t blen)
{
  bool aNum = alen > 0, bNum = blen > 0;
  for (size_t i = 0; i < alen; ++i) if (!isdigit((unsigned char)a[i])) { aNum = false; break; }
  for (size_t i = 0; i < blen; ++i) if (!isdigit((unsigned char)b[i])) { bNum = false; break; }
  if (aNum && bNum)
  {
    long av = strtol(a, nullptr, 10);
    long bv = strtol(b, nullptr, 10);
    return (av > bv) ? 1 : (av < bv ? -1 : 0);
  }
  if (aNum != bNum) return aNum ? -1 : 1; // SemVer 11.4.3: numeric < non-numeric
  const size_t n = alen < blen ? alen : blen;
  for (size_t i = 0; i < n; ++i)
  {
    int ca = tolower((unsigned char)a[i]);
    int cb = tolower((unsigned char)b[i]);
    if (ca != cb) return (ca > cb) ? 1 : -1;
  }
  return (alen > blen) ? 1 : (alen < blen ? -1 : 0);
}

static inline int hcukCompareSemver(const char *a, const char *b)
{
  if (!a) a = "";
  if (!b) b = "";
  if (*a == 'v' || *a == 'V') ++a;
  if (*b == 'v' || *b == 'V') ++b;

  long ma = 0, mia = 0, pa = 0;
  long mb = 0, mib = 0, pb = 0;
  const char *ea = a, *eb = b;
  ma = strtol(ea, (char **)&ea, 10); if (*ea == '.') { ++ea; mia = strtol(ea, (char **)&ea, 10); }
  if (*ea == '.') { ++ea; pa = strtol(ea, (char **)&ea, 10); }
  mb = strtol(eb, (char **)&eb, 10); if (*eb == '.') { ++eb; mib = strtol(eb, (char **)&eb, 10); }
  if (*eb == '.') { ++eb; pb = strtol(eb, (char **)&eb, 10); }

  if (ma != mb) return ma > mb ? 1 : -1;
  if (mia != mib) return mia > mib ? 1 : -1;
  if (pa != pb) return pa > pb ? 1 : -1;

  const char *preA = (*ea == '-') ? (ea + 1) : "";
  const char *preB = (*eb == '-') ? (eb + 1) : "";
  // Strip +build metadata if present
  const char *plusA = strchr(preA, '+');
  const char *plusB = strchr(preB, '+');
  size_t lenA = plusA ? (size_t)(plusA - preA) : strlen(preA);
  size_t lenB = plusB ? (size_t)(plusB - preB) : strlen(preB);

  if (lenA == 0 && lenB == 0) return 0;
  if (lenA == 0) return 1;  // release > prerelease
  if (lenB == 0) return -1; // prerelease < release

  size_t posA = 0, posB = 0;
  while (posA < lenA && posB < lenB)
  {
    size_t dotA = posA; while (dotA < lenA && preA[dotA] != '.') ++dotA;
    size_t dotB = posB; while (dotB < lenB && preB[dotB] != '.') ++dotB;
    int cmp = hcukComparePreId(preA + posA, dotA - posA, preB + posB, dotB - posB);
    if (cmp != 0) return cmp;
    posA = (dotA < lenA) ? dotA + 1 : lenA;
    posB = (dotB < lenB) ? dotB + 1 : lenB;
  }
  if (posA < lenA) return 1;
  if (posB < lenB) return -1;
  return 0;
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

// Full NerdQX rolling-window set: 1D, 7D, 30D..330D (30d steps), 365D.
struct RollingBestSummary
{
  uint32_t historyDays; // 1 = Day 1, 2 = Day 2, etc.
  double w1d;
  double w7d;
  double w30d;
  double w60d;
  double w90d;
  double w120d;
  double w150d;
  double w180d;
  double w210d;
  double w240d;
  double w270d;
  double w300d;
  double w330d;
  double w365d;
  bool lit1d;
  bool lit7d;
  bool lit30d;
  bool lit60d;
  bool lit90d;
  bool lit120d;
  bool lit150d;
  bool lit180d;
  bool lit210d;
  bool lit240d;
  bool lit270d;
  bool lit300d;
  bool lit330d;
  bool lit365d;
};

static inline bool hcukDailyRingValid(const DailyRingStore &ring)
{
  return ring.magic == HCUK_RING_MAGIC && ring.version == HCUK_RING_VER;
}

static inline void hcukDailyRingInit(DailyRingStore &ring)
{
  memset(&ring, 0, sizeof(ring));
  ring.magic = HCUK_RING_MAGIC;
  ring.version = HCUK_RING_VER;
}

static inline bool hcukDailyRingRecord(DailyRingStore &ring, uint32_t dayIndex, double diff)
{
  if (dayIndex == 0 || diff <= 0.0) return false;
  if (ring.magic != HCUK_RING_MAGIC || ring.version != HCUK_RING_VER)
    hcukDailyRingInit(ring);
  if (ring.firstDayIndex == 0 || dayIndex < ring.firstDayIndex)
    ring.firstDayIndex = dayIndex;
  if (dayIndex > ring.lastDayIndex)
    ring.lastDayIndex = dayIndex;

  DailyBestEntry &slot = ring.slots[dayIndex % HCUK_RING_DAYS];
  const float fdiff = (float)diff;
  if (slot.dayIndex != dayIndex || fdiff > slot.bestDiff)
  {
    slot.dayIndex = dayIndex;
    slot.bestDiff = fdiff;
    return true;
  }
  return false;
}

static inline double hcukDailyRingGetDay(const DailyRingStore &ring, uint32_t dayIndex)
{
  if (dayIndex == 0 || ring.magic != HCUK_RING_MAGIC) return 0.0;
  const DailyBestEntry &slot = ring.slots[dayIndex % HCUK_RING_DAYS];
  return (slot.dayIndex == dayIndex) ? (double)slot.bestDiff : 0.0;
}

static inline double hcukDailyRingMaxWindow(const DailyRingStore &ring, uint32_t todayDayIndex, uint32_t days)
{
  if (todayDayIndex == 0 || days == 0 || ring.magic != HCUK_RING_MAGIC) return 0.0;
  if (days > HCUK_RING_DAYS) days = HCUK_RING_DAYS;
  const uint32_t minDay = (todayDayIndex + 1 > days) ? (todayDayIndex + 1 - days) : 1;
  double best = 0.0;
  for (uint16_t i = 0; i < HCUK_RING_DAYS; ++i)
  {
    const DailyBestEntry &slot = ring.slots[i];
    if (slot.dayIndex >= minDay && slot.dayIndex <= todayDayIndex)
    {
      if ((double)slot.bestDiff > best)
        best = (double)slot.bestDiff;
    }
  }
  return best;
}

// Locked HashChaser stepped highlight rule (matching NerdQX & Nano 3S):
// All-Time is always highlighted; 24H from Day 1; each longer rolling window
// lights once history passes the previous window's boundary (>1d, >7d, >30d,
// >60d, >90d, >120d, >150d, >180d, >210d, >240d, >270d, >300d, >330d).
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
  s.w7d = hcukDailyRingMaxWindow(ring, todayDayIndex, 7);   if (s.w1d > s.w7d) s.w7d = s.w1d;
  s.w30d = hcukDailyRingMaxWindow(ring, todayDayIndex, 30); if (s.w7d > s.w30d) s.w30d = s.w7d;
  s.w60d = hcukDailyRingMaxWindow(ring, todayDayIndex, 60); if (s.w30d > s.w60d) s.w60d = s.w30d;
  s.w90d = hcukDailyRingMaxWindow(ring, todayDayIndex, 90); if (s.w60d > s.w90d) s.w90d = s.w60d;
  s.w120d = hcukDailyRingMaxWindow(ring, todayDayIndex, 120); if (s.w90d > s.w120d) s.w120d = s.w90d;
  s.w150d = hcukDailyRingMaxWindow(ring, todayDayIndex, 150); if (s.w120d > s.w150d) s.w150d = s.w120d;
  s.w180d = hcukDailyRingMaxWindow(ring, todayDayIndex, 180); if (s.w150d > s.w180d) s.w180d = s.w150d;
  s.w210d = hcukDailyRingMaxWindow(ring, todayDayIndex, 210); if (s.w180d > s.w210d) s.w210d = s.w180d;
  s.w240d = hcukDailyRingMaxWindow(ring, todayDayIndex, 240); if (s.w210d > s.w240d) s.w240d = s.w210d;
  s.w270d = hcukDailyRingMaxWindow(ring, todayDayIndex, 270); if (s.w240d > s.w270d) s.w270d = s.w240d;
  s.w300d = hcukDailyRingMaxWindow(ring, todayDayIndex, 300); if (s.w270d > s.w300d) s.w300d = s.w270d;
  s.w330d = hcukDailyRingMaxWindow(ring, todayDayIndex, 330); if (s.w300d > s.w330d) s.w330d = s.w300d;
  s.w365d = hcukDailyRingMaxWindow(ring, todayDayIndex, 365); if (s.w330d > s.w365d) s.w365d = s.w330d;

  s.lit1d = (s.historyDays >= 1);
  s.lit7d = (s.historyDays > 1);
  s.lit30d = (s.historyDays > 7);
  s.lit60d = (s.historyDays > 30);
  s.lit90d = (s.historyDays > 60);
  s.lit120d = (s.historyDays > 90);
  s.lit150d = (s.historyDays > 120);
  s.lit180d = (s.historyDays > 150);
  s.lit210d = (s.historyDays > 180);
  s.lit240d = (s.historyDays > 210);
  s.lit270d = (s.historyDays > 240);
  s.lit300d = (s.historyDays > 270);
  s.lit330d = (s.historyDays > 300);
  s.lit365d = (s.historyDays > 330);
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
