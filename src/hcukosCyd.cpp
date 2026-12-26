// hcukOS CYD v0.1.0-beta.3: Tabit-style Set B Web GUI, Best Shares NVS + 365-day SPIFFS ring,
// NTP timestamps, live TFT invert, onboard LED toggle, CYD Quiet Hours, Unified Device Name/mDNS,
// JSON config API, settings backup/restore and dual-OTA web updates.
// Upstream: HenrysCat/NerdMiner-Modded & BitMaker-hub/NerdMiner_v2 (MIT license preserved).
// Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
#include "hcukosCyd.h"
#include "hcukosWebUi.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <SPIFFS.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <time.h>
#include <mutex>
#include "drivers/storage/storage.h"
#include "drivers/storage/nvMemory.h"
#include "wManager.h"
#include "mining.h"
#include "monitor.h"
#include "mqttPublisher.h"
#include "currency.h"

extern TSettings Settings;
extern nvMemory nvMem;

volatile bool g_hcukAccentDirty = false;
volatile bool g_hcukInvertDirty = false;

// Scheduled clean reboot (so HTTP JSON responses finish sending first)
static uint32_t s_rebootAt = 0;
static bool s_rebootSaveStats = true;

static void scheduleReboot(uint32_t delayMs, bool doSaveStats = true)
{
  s_rebootSaveStats = doSaveStats;
  s_rebootAt = millis() + delayMs;
  if (s_rebootAt == 0) s_rebootAt = 1;
}

// -------------------------------------------------- Unified Hostname / mDNS --

static bool s_mdnsStarted = false;

void hcukApplyHostname()
{
  char host[40];
  {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    hcukSanitizeHostname(Settings.DeviceName.c_str(), host, sizeof(host));
  }
  WiFi.setHostname(host);
  if (WiFi.status() == WL_CONNECTED)
  {
    if (s_mdnsStarted)
      MDNS.end();
    if (MDNS.begin(host))
    {
      MDNS.addService("http", "tcp", 80);
      s_mdnsStarted = true;
      Serial.printf("[HCUKOS] mDNS hostname: http://%s.local/\n", host);
    }
  }
}

// ------------------------------------------------------------ Best Shares --

static constexpr uint32_t BS_MAGIC = 0x48434232UL; // "HCB2"
static constexpr uint32_t BS_VER_V1 = 1;
static constexpr uint32_t BS_VER = 2;
static constexpr uint8_t BS_MAX_TOP = 10;
static const char *DAILY_RING_PATH = "/hcuk_daily_best.bin";
static const char *DAILY_RING_TMP = "/hcuk_daily_best.tmp";

struct TopShareEntry
{
  double diff;
  uint32_t ts;
  uint32_t uptime_s;
  char pool[32];
  uint8_t isBackup;
  uint8_t isBlock;
  uint8_t hasEpoch;
  uint8_t pad;
};

struct BestSharesStoreV1
{
  uint32_t magic;
  uint32_t version;
  double allTimeBest;
  double best24h;
  double best7d;
  uint32_t win24hStart;
  uint32_t win7dStart;
  uint8_t win24hEpoch;
  uint8_t win7dEpoch;
  uint8_t count;
  uint8_t pad;
  uint32_t allTimeBlocks;
  TopShareEntry top[BS_MAX_TOP];
};

struct BestSharesStore
{
  uint32_t magic;
  uint32_t version;
  double allTimeBest;
  double best24h;
  double best7d;
  uint32_t win24hStart;
  uint32_t win7dStart;
  uint8_t win24hEpoch;
  uint8_t win7dEpoch;
  uint8_t count;
  uint8_t allTimeBestHasEpoch;
  uint32_t allTimeBlocks;
  uint32_t allTimeBestTs;
  TopShareEntry top[BS_MAX_TOP];
};

static std::mutex s_bsMutex;
static BestSharesStore s_bs = {};
static DailyRingStore s_dailyRing = {};
static double s_sessionBest = 0.0;
static uint32_t s_sessionBestTs = 0;
static uint8_t s_sessionBestHasEpoch = 0;
static uint32_t s_sessionBlocks = 0;
static bool s_bsDirty = false;
static bool s_bsForceFlush = false;
static uint32_t s_bsLastFlush = 0;
static bool s_dailyDirty = false;
static bool s_dailyForceFlush = false;
static uint32_t s_dailyLastFlush = 0;
static uint32_t s_bsLastSync = 0;

static uint32_t nowTimeOrUptime(uint8_t &isEpoch)
{
  time_t now = time(nullptr);
  if (now > 1700000000L)
  {
    isEpoch = 1;
    return (uint32_t)now;
  }
  time_t utc = 0;
  if (getUtcTime(utc, false) && utc > 1700000000L)
  {
    isEpoch = 1;
    return (uint32_t)utc;
  }
  isEpoch = 0;
  return (uint32_t)(esp_timer_get_time() / 1000000ULL);
}

static void rollWindowsLocked(uint32_t nowVal, uint8_t isEpoch)
{
  if (s_bs.win24hStart == 0 || s_bs.win24hEpoch != isEpoch ||
      (nowVal >= s_bs.win24hStart && nowVal - s_bs.win24hStart >= 86400UL))
  {
    s_bs.best24h = 0.0;
    s_bs.win24hStart = nowVal;
    s_bs.win24hEpoch = isEpoch;
  }
  if (s_bs.win7dStart == 0 || s_bs.win7dEpoch != isEpoch ||
      (nowVal >= s_bs.win7dStart && nowVal - s_bs.win7dStart >= 604800UL))
  {
    s_bs.best7d = 0.0;
    s_bs.win7dStart = nowVal;
    s_bs.win7dEpoch = isEpoch;
  }
}

static void loadDailyRingLocked()
{
  hcukDailyRingInit(s_dailyRing);
  if (!SPIFFS.begin(false))
    return;
  if (SPIFFS.exists(DAILY_RING_PATH))
  {
    File f = SPIFFS.open(DAILY_RING_PATH, "r");
    if (f)
    {
      DailyRingStore tmp;
      if (f.size() == sizeof(DailyRingStore) &&
          f.read((uint8_t *)&tmp, sizeof(tmp)) == sizeof(tmp) &&
          hcukDailyRingValid(tmp))
      {
        s_dailyRing = tmp;
      }
      f.close();
    }
  }
}

static void flushDailyRingLocked()
{
  if (!SPIFFS.begin(false))
    return;
  File f = SPIFFS.open(DAILY_RING_TMP, "w");
  if (f)
  {
    const size_t n = f.write((const uint8_t *)&s_dailyRing, sizeof(s_dailyRing));
    f.close();
    if (n == sizeof(s_dailyRing))
    {
      SPIFFS.remove(DAILY_RING_PATH);
      SPIFFS.rename(DAILY_RING_TMP, DAILY_RING_PATH);
    }
    else
    {
      SPIFFS.remove(DAILY_RING_TMP);
    }
  }
  s_dailyDirty = false;
  s_dailyForceFlush = false;
  s_dailyLastFlush = millis();
}

void hcukBestSharesInit()
{
  std::lock_guard<std::mutex> lock(s_bsMutex);
  memset(&s_bs, 0, sizeof(s_bs));
  s_bs.magic = BS_MAGIC;
  s_bs.version = BS_VER;
  Preferences p;
  if (p.begin("hcuk_bs", true))
  {
    const size_t len = p.getBytesLength("state");
    if (len == sizeof(BestSharesStore))
    {
      BestSharesStore tmp = {};
      if (p.getBytes("state", &tmp, sizeof(tmp)) == sizeof(tmp) &&
          tmp.magic == BS_MAGIC && tmp.version == BS_VER && tmp.count <= BS_MAX_TOP)
      {
        s_bs = tmp;
      }
    }
    else if (len == sizeof(BestSharesStoreV1))
    {
      BestSharesStoreV1 v1 = {};
      if (p.getBytes("state", &v1, sizeof(v1)) == sizeof(v1) &&
          v1.magic == BS_MAGIC && v1.version == BS_VER_V1 && v1.count <= BS_MAX_TOP)
      {
        s_bs.allTimeBest = v1.allTimeBest;
        s_bs.best24h = v1.best24h;
        s_bs.best7d = v1.best7d;
        s_bs.win24hStart = v1.win24hStart;
        s_bs.win7dStart = v1.win7dStart;
        s_bs.win24hEpoch = v1.win24hEpoch;
        s_bs.win7dEpoch = v1.win7dEpoch;
        s_bs.count = v1.count;
        s_bs.allTimeBlocks = v1.allTimeBlocks;
        memcpy(s_bs.top, v1.top, sizeof(v1.top));
        if (s_bs.count > 0)
        {
          s_bs.allTimeBestTs = s_bs.top[0].ts;
          s_bs.allTimeBestHasEpoch = s_bs.top[0].hasEpoch;
        }
        s_bsDirty = true;
      }
    }
    p.end();
  }
  loadDailyRingLocked();
  uint8_t isEp = 0;
  uint32_t nowVal = nowTimeOrUptime(isEp);
  rollWindowsLocked(nowVal, isEp);
}

static void flushBestSharesLocked()
{
  Preferences p;
  if (p.begin("hcuk_bs", false))
  {
    p.putBytes("state", &s_bs, sizeof(s_bs));
    p.end();
  }
  s_bsDirty = false;
  s_bsForceFlush = false;
  s_bsLastFlush = millis();
}

void hcukRecordBestShare(double diff, bool isBlock, const char *pool, bool isBackup)
{
  if (!(diff > 0.0) && !isBlock)
    return;
  std::lock_guard<std::mutex> lock(s_bsMutex);
  uint8_t isEp = 0;
  const uint32_t nowVal = nowTimeOrUptime(isEp);
  const uint32_t upS = (uint32_t)(esp_timer_get_time() / 1000000ULL);
  rollWindowsLocked(nowVal, isEp);

  bool changed = false;
  if (diff > s_sessionBest)
  {
    s_sessionBest = diff;
    s_sessionBestTs = nowVal;
    s_sessionBestHasEpoch = isEp;
  }
  if (diff > s_bs.allTimeBest)
  {
    s_bs.allTimeBest = diff;
    s_bs.allTimeBestTs = nowVal;
    s_bs.allTimeBestHasEpoch = isEp;
    changed = true;
  }
  if (diff > s_bs.best24h)
  {
    s_bs.best24h = diff;
    changed = true;
  }
  if (diff > s_bs.best7d)
  {
    s_bs.best7d = diff;
    changed = true;
  }
  if (isBlock)
  {
    s_sessionBlocks++;
    s_bs.allTimeBlocks++;
    changed = true;
    s_bsForceFlush = true;
  }

  // Update 365-day UTC daily best ring (RAM only here; Core 0 flushes SPIFFS)
  if (isEp && diff > 0.0)
  {
    const uint32_t dayIdx = nowVal / 86400UL;
    if (hcukDailyRingRecord(s_dailyRing, dayIdx, diff))
    {
      s_dailyDirty = true;
      if (isBlock) s_dailyForceFlush = true;
    }
  }

  // Insert into sorted top-10 list if worthy
  if (diff > 0.0 && (s_bs.count < BS_MAX_TOP || diff > s_bs.top[BS_MAX_TOP - 1].diff))
  {
    TopShareEntry e = {};
    e.diff = diff;
    e.ts = nowVal;
    e.uptime_s = upS;
    if (pool)
      strlcpy(e.pool, pool, sizeof(e.pool));
    e.isBackup = isBackup ? 1 : 0;
    e.isBlock = isBlock ? 1 : 0;
    e.hasEpoch = isEp;

    uint8_t pos = s_bs.count < BS_MAX_TOP ? s_bs.count : (BS_MAX_TOP - 1);
    while (pos > 0 && diff > s_bs.top[pos - 1].diff)
    {
      if (pos < BS_MAX_TOP)
        s_bs.top[pos] = s_bs.top[pos - 1];
      pos--;
    }
    s_bs.top[pos] = e;
    if (s_bs.count < BS_MAX_TOP)
      s_bs.count++;
    changed = true;
  }

  if (changed)
    s_bsDirty = true;
}

void hcukBestSharesTick()
{
  const uint32_t nowMs = millis();

  // Execute any scheduled clean reboot after HTTP response has flushed
  if (s_rebootAt != 0 && (int32_t)(nowMs - s_rebootAt) >= 0)
  {
    s_rebootAt = 0;
    {
      std::lock_guard<std::mutex> lock(s_bsMutex);
      if (s_bsDirty) flushBestSharesLocked();
      if (s_dailyDirty) flushDailyRingLocked();
    }
    if (s_rebootSaveStats) saveStat();
    delay(150);
    ESP.restart();
  }

  // Poll best_diff every 2s so any share raising best_diff is captured with zero
  // extra work inside the Core 1 mining hot loop.
  if (nowMs - s_bsLastSync >= 2000UL)
  {
    s_bsLastSync = nowMs;
    const double cur = getBestDiff();
    if (cur > 0.0)
    {
      bool needRecord = false;
      {
        std::lock_guard<std::mutex> lock(s_bsMutex);
        if (cur > s_sessionBest + 1e-9)
          needRecord = true;
        else
        {
          // If NTP just synced after boot, seed today's UTC day in the 365-day ring
          uint8_t isEp = 0;
          const uint32_t nowVal = nowTimeOrUptime(isEp);
          if (isEp && s_sessionBest > 0.0)
          {
            if (hcukDailyRingRecord(s_dailyRing, nowVal / 86400UL, s_sessionBest))
              s_dailyDirty = true;
          }
        }
      }
      if (needRecord)
      {
        String pool;
        {
          std::lock_guard<std::mutex> lock(g_settingsMutex);
          pool = activePoolAddress();
        }
        hcukRecordBestShare(cur, false, pool.c_str(), onBackupPool());
      }
    }
  }

  if (s_bsDirty && (s_bsForceFlush || (nowMs - s_bsLastFlush >= 30000UL)))
  {
    std::lock_guard<std::mutex> lock(s_bsMutex);
    if (s_bsDirty) flushBestSharesLocked();
  }

  // Core 0 only: flush 365-day daily ring to SPIFFS only when today's best rises
  if (s_dailyDirty && (s_dailyForceFlush || (nowMs - s_dailyLastFlush >= 30000UL)))
  {
    std::lock_guard<std::mutex> lock(s_bsMutex);
    if (s_dailyDirty) flushDailyRingLocked();
  }
}

double hcukSessionBest()
{
  std::lock_guard<std::mutex> lock(s_bsMutex);
  const double cur = getBestDiff();
  return cur > s_sessionBest ? cur : s_sessionBest;
}

double hcukAllTimeBest()
{
  std::lock_guard<std::mutex> lock(s_bsMutex);
  const double cur = getBestDiff();
  return cur > s_bs.allTimeBest ? cur : s_bs.allTimeBest;
}

uint32_t hcukAllTimeBlocks()
{
  std::lock_guard<std::mutex> lock(s_bsMutex);
  return s_bs.allTimeBlocks;
}

// -------------------------------------------------------------------- auth --

static bool hcukAuth(WebServer &s)
{
  if (!s.authenticate("admin", Settings.WebPassword.c_str()))
  {
    s.requestAuthentication();
    return false;
  }
  return true;
}

static bool hcukSameOrigin(WebServer &s)
{
  const String self = "http://" + s.hostHeader();
  const String origin = s.header("Origin");
  if (origin.length())
    return origin.equalsIgnoreCase(self);
  const String referer = s.header("Referer");
  if (referer.length())
    return referer.equalsIgnoreCase(self) || referer.startsWith(self + "/");
  return true;
}

static void sendJson(WebServer &s, int code, const String &json, bool cors = false)
{
  if (cors) s.sendHeader("Access-Control-Allow-Origin", "*");
  s.sendHeader("Cache-Control", "no-store");
  s.send(code, "application/json", json);
}

// ------------------------------------------------------------------ UI --

static void handleUi(WebServer &s)
{
  noteWebMonitorOpened();
  s.sendHeader("Content-Encoding", "gzip");
  s.sendHeader("Cache-Control", "no-cache");
  s.send_P(200, "text/html; charset=utf-8", (PGM_P)HCUKOS_UI_GZ, HCUKOS_UI_GZ_LEN);
}

// ------------------------------------------------------- Best Shares API --

static void handleBestSharesGet(WebServer &s)
{
  DynamicJsonDocument d(6144);
  {
    std::lock_guard<std::mutex> lock(s_bsMutex);
    uint8_t isEp = 0;
    uint32_t nowVal = nowTimeOrUptime(isEp);
    rollWindowsLocked(nowVal, isEp);
    const double cur = getBestDiff();
    const double sessBest = cur > s_sessionBest ? cur : s_sessionBest;
    const double allBest = cur > s_bs.allTimeBest ? cur : s_bs.allTimeBest;

    d["clock_synced"] = (isEp != 0);
    d["now_epoch"] = isEp ? nowVal : 0;
    d["session_best"] = sessBest;
    d["session_best_ts"] = s_sessionBestTs;
    d["session_best_has_epoch"] = (s_sessionBestHasEpoch != 0);
    d["all_time_best"] = allBest;
    d["all_time_best_ts"] = s_bs.allTimeBestTs;
    d["all_time_best_has_epoch"] = (s_bs.allTimeBestHasEpoch != 0);
    d["best_24h"] = cur > s_bs.best24h ? cur : s_bs.best24h;
    d["best_7d"] = cur > s_bs.best7d ? cur : s_bs.best7d;
    d["session_blocks"] = s_sessionBlocks;
    d["all_time_blocks"] = s_bs.allTimeBlocks;

    const uint32_t todayDay = isEp ? (nowVal / 86400UL) : s_dailyRing.lastDayIndex;
    const RollingBestSummary r = hcukDailyRingComputeRolling(s_dailyRing, todayDay, sessBest);
    JsonObject roll = d.createNestedObject("rolling");
    roll["history_days"] = r.historyDays;
    roll["w1d"] = r.w1d;
    roll["w7d"] = r.w7d;
    roll["w30d"] = r.w30d;
    roll["w60d"] = r.w60d;
    roll["w90d"] = r.w90d;
    roll["w180d"] = r.w180d;
    roll["w365d"] = r.w365d;

    JsonObject lit = d.createNestedObject("lit");
    lit["w1d"] = r.lit1d;
    lit["w7d"] = r.lit7d;
    lit["w30d"] = r.lit30d;
    lit["w60d"] = r.lit60d;
    lit["w90d"] = r.lit90d;
    lit["w180d"] = r.lit180d;
    lit["w365d"] = r.lit365d;

    JsonArray d31 = d.createNestedArray("daily31");
    if (todayDay >= 30)
    {
      for (int i = 30; i >= 0; --i)
      {
        const uint32_t dayIdx = todayDay - (uint32_t)i;
        char iso[12];
        hcukDayIndexToIsoDate(dayIdx, iso, sizeof(iso));
        double val = hcukDailyRingGetDay(s_dailyRing, dayIdx);
        if (i == 0 && sessBest > val) val = sessBest;
        JsonObject o = d31.createNestedObject();
        o["date"] = iso;
        o["diff"] = val;
      }
    }

    JsonArray arr = d.createNestedArray("top");
    for (uint8_t i = 0; i < s_bs.count && i < BS_MAX_TOP; i++)
    {
      JsonObject o = arr.createNestedObject();
      o["diff"] = s_bs.top[i].diff;
      o["ts"] = s_bs.top[i].ts;
      o["uptime_s"] = s_bs.top[i].uptime_s;
      o["pool"] = s_bs.top[i].pool;
      o["backup"] = s_bs.top[i].isBackup != 0;
      o["block"] = s_bs.top[i].isBlock != 0;
      o["has_epoch"] = s_bs.top[i].hasEpoch != 0;
    }
  }
  String out;
  serializeJson(d, out);
  sendJson(s, 200, out, true);
}

static void handleBestSharesReset(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { sendJson(s, 403, F("{\"ok\":false,\"message\":\"Forbidden\"}")); return; }
  {
    std::lock_guard<std::mutex> lock(s_bsMutex);
    memset(&s_bs, 0, sizeof(s_bs));
    s_bs.magic = BS_MAGIC;
    s_bs.version = BS_VER;
    s_sessionBest = 0.0;
    s_sessionBestTs = 0;
    s_sessionBestHasEpoch = 0;
    s_sessionBlocks = 0;
    hcukDailyRingInit(s_dailyRing);
    flushBestSharesLocked();
    flushDailyRingLocked();
  }
  resetBestDiff();
  sendJson(s, 200, F("{\"ok\":true}"));
}

// ------------------------------------------------------------ Config API --

static void handleConfigGet(WebServer &s)
{
  if (!hcukAuth(s)) return;
  TSettings c;
  {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    c = Settings;
  }
  readPoolSettings(c);

  DynamicJsonDocument d(3072);
  d["board"] = HCUKOS_BOARD_NAME;
  d["board_id"] = HCUKOS_BOARD_ID;
  d["version"] = HCUKOS_CYD_VERSION;
#ifdef NO_DISPLAY
  d["headless"] = true;
#else
  d["headless"] = false;
#endif
  d["device_name"] = c.DeviceName;
  {
    char host[40];
    hcukSanitizeHostname(c.DeviceName.c_str(), host, sizeof(host));
    d["hostname"] = host;
  }
  d["custom_pool_url"] = c.CustomPoolUrl;
  d["default_password"] = (c.WebPassword == DEFAULT_WEBPASSWORD);
  d["hide_def_pw_banner"] = c.hideDefaultPwBanner;
  d["pool_url"] = c.PoolAddress;
  d["pool_port"] = c.PoolPort;
  d["pool_pass"] = c.PoolPassword;
  d["wallet"] = c.BtcWallet;
  d["backup_enabled"] = c.BackupEnabled;
  d["backup_url"] = c.BackupPoolAddress;
  d["backup_port"] = c.BackupPoolPort;
  d["backup_pass"] = c.BackupPoolPassword;
  d["backup_wallet"] = c.BackupWallet;
  d["failback_min"] = c.FailbackMin;
  d["suggest_diff"] = c.SuggestDiff;
  d["web_theme"] = c.WebTheme;
  d["tft_accent"] = hcukTftAccent();
  d["brightness"] = c.Brightness;
  d["screen_timeout"] = c.ScreenTimeout;
  d["invert_colors"] = c.invertColors;
  d["flip_display"] = c.flipDisplay;
  d["night_dim"] = c.nightDim;
  d["night_brightness"] = c.NightBrightness;
  d["night_fade"] = c.NightFade;
  d["quiet_hours"] = c.quietHours;
  d["quiet_start"] = c.QuietStartMin;
  d["quiet_end"] = c.QuietEndMin;
  d["quiet_mode"] = c.QuietMode;
  d["quiet_brightness"] = c.QuietBrightness;
  d["status_led"] = c.statusLed;
  d["led_mode"] = c.ledMode;
  d["led_screen_off"] = c.ledScreenOff;
#ifdef NO_DISPLAY
  d["led_enabled"] = c.statusLed;
#elif defined(HAS_RGB_LED)
  d["led_enabled"] = (c.ledMode != LED_MODE_OFF);
#else
  d["led_enabled"] = true;
#endif
  d["timezone"] = c.Timezone;
  d["currency"] = c.Currency;
  d["save_stats"] = c.saveStats;
  const esp_partition_t *slot = esp_ota_get_next_update_partition(nullptr);
  d["has_ota"] = (slot != nullptr);
  d["ota_slot_kb"] = slot ? (uint32_t)(slot->size / 1024) : 0;

  String out;
  serializeJson(d, out);
  sendJson(s, 200, out);
}

static void handleConfigPost(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { sendJson(s, 403, F("{\"ok\":false,\"message\":\"Forbidden\"}")); return; }

  const String body = s.arg("plain");
  DynamicJsonDocument d(4096);
  if (deserializeJson(d, body) || !d.is<JsonObject>())
  {
    sendJson(s, 400, F("{\"ok\":false,\"message\":\"Invalid JSON\"}"));
    return;
  }

  TSettings next;
  {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    next = Settings;
  }
  readPoolSettings(next);
  const bool invBefore = next.invertColors;
  const bool flipBefore = next.flipDisplay;
  const String devBefore = next.DeviceName;

  if (d.containsKey("device_name")) { next.DeviceName = d["device_name"].as<String>(); next.DeviceName.trim(); if (next.DeviceName.length() > 32) next.DeviceName = next.DeviceName.substring(0, 32); }
  if (d.containsKey("custom_pool_url")) { next.CustomPoolUrl = d["custom_pool_url"].as<String>(); next.CustomPoolUrl.trim(); if (next.CustomPoolUrl.length() > 160) next.CustomPoolUrl = next.CustomPoolUrl.substring(0, 160); }
  if (d.containsKey("hide_def_pw_banner")) next.hideDefaultPwBanner = d["hide_def_pw_banner"].as<bool>();
  if (d.containsKey("pool_url")) { next.PoolAddress = d["pool_url"].as<String>(); next.PoolAddress.trim(); }
  if (d.containsKey("pool_port")) next.PoolPort = constrain(d["pool_port"].as<int>(), 1, 65535);
  if (const char *v = d["pool_pass"].as<const char *>()) strlcpy(next.PoolPassword, v, sizeof(next.PoolPassword));
  if (const char *v = d["wallet"].as<const char *>()) strlcpy(next.BtcWallet, v, sizeof(next.BtcWallet));
  if (d.containsKey("backup_enabled")) next.BackupEnabled = d["backup_enabled"].as<bool>();
  if (d.containsKey("backup_url")) { next.BackupPoolAddress = d["backup_url"].as<String>(); next.BackupPoolAddress.trim(); }
  if (d.containsKey("backup_port")) next.BackupPoolPort = constrain(d["backup_port"].as<int>(), 0, 65535);
  if (const char *v = d["backup_pass"].as<const char *>()) strlcpy(next.BackupPoolPassword, v, sizeof(next.BackupPoolPassword));
  if (const char *v = d["backup_wallet"].as<const char *>()) strlcpy(next.BackupWallet, v, sizeof(next.BackupWallet));
  if (d.containsKey("failback_min")) next.FailbackMin = constrain(d["failback_min"].as<int>(), 1, 1440);
  if (d.containsKey("suggest_diff"))
  {
    double v = d["suggest_diff"].as<double>();
    if (v >= 0.00001 && v <= 1000000.0) next.SuggestDiff = v;
  }
  if (d.containsKey("web_theme")) next.WebTheme = constrain(d["web_theme"].as<int>(), 0, 2);
  if (d.containsKey("tft_accent")) hcukSetTftAccent(constrain(d["tft_accent"].as<int>(), 0, 5));
  if (d.containsKey("brightness")) next.Brightness = constrain(d["brightness"].as<int>(), 0, 255);
  if (d.containsKey("screen_timeout")) next.ScreenTimeout = constrain(d["screen_timeout"].as<int>(), 0, 1440);
  if (d.containsKey("invert_colors")) next.invertColors = d["invert_colors"].as<bool>();
  if (d.containsKey("flip_display")) next.flipDisplay = d["flip_display"].as<bool>();
  if (d.containsKey("night_dim")) next.nightDim = d["night_dim"].as<bool>();
  if (d.containsKey("night_brightness")) next.NightBrightness = constrain(d["night_brightness"].as<int>(), 1, 255);
  if (d.containsKey("night_fade")) next.NightFade = constrain(d["night_fade"].as<int>(), 1, 240);
  if (d.containsKey("quiet_hours")) next.quietHours = d["quiet_hours"].as<bool>();
  if (d.containsKey("quiet_start")) next.QuietStartMin = constrain(d["quiet_start"].as<int>(), 0, 1439);
  if (d.containsKey("quiet_end")) next.QuietEndMin = constrain(d["quiet_end"].as<int>(), 0, 1439);
  if (d.containsKey("quiet_mode")) next.QuietMode = constrain(d["quiet_mode"].as<int>(), 0, 1);
  if (d.containsKey("quiet_brightness")) next.QuietBrightness = constrain(d["quiet_brightness"].as<int>(), 1, 255);
  if (d.containsKey("status_led")) next.statusLed = d["status_led"].as<bool>();
  if (d.containsKey("led_mode")) next.ledMode = constrain(d["led_mode"].as<int>(), LED_MODE_OFF, LED_MODE_STEADY);
  if (d.containsKey("led_screen_off")) next.ledScreenOff = d["led_screen_off"].as<bool>();
  if (d.containsKey("led_enabled"))
  {
    const bool en = d["led_enabled"].as<bool>();
    next.statusLed = en;
    if (!en) next.ledMode = LED_MODE_OFF;
    else if (next.ledMode == LED_MODE_OFF) next.ledMode = LED_MODE_STATUS;
  }
  if (d.containsKey("timezone")) next.Timezone = constrain(d["timezone"].as<int>(), -12, 14);
  if (const char *v = d["currency"].as<const char *>()) next.Currency = currencyFor(v).code;
  if (d.containsKey("save_stats")) next.saveStats = d["save_stats"].as<bool>();
  if (const char *v = d["web_password"].as<const char *>())
  {
    if (*v && strlen(v) <= 63) next.WebPassword = v;
  }

  if (next.PoolAddress.isEmpty())
  {
    sendJson(s, 400, F("{\"ok\":false,\"message\":\"Primary pool URL cannot be empty.\"}"));
    return;
  }
  if (!nvMem.saveConfig(&next))
  {
    sendJson(s, 500, F("{\"ok\":false,\"message\":\"Could not write settings to flash.\"}"));
    return;
  }

  // Only flipDisplay requires a reboot; invertColors applies live on Core 0 without stalling mining!
  const bool restart = (next.flipDisplay != flipBefore);
  if (!restart)
  {
    requestPoolChange(next);
    mqttSettingsChanged();
    requestCurrencyChange(currencyFor(next.Currency).code);
    {
      std::lock_guard<std::mutex> lock(g_settingsMutex);
      Settings.DeviceName = next.DeviceName;
      Settings.CustomPoolUrl = next.CustomPoolUrl;
      Settings.hideDefaultPwBanner = next.hideDefaultPwBanner;
      Settings.WebPassword = next.WebPassword;
      Settings.WebTheme = next.WebTheme;
      Settings.Timezone = next.Timezone;
      Settings.saveStats = next.saveStats;
      Settings.invertColors = next.invertColors;
      Settings.Brightness = next.Brightness;
      Settings.ScreenTimeout = next.ScreenTimeout;
      Settings.nightDim = next.nightDim;
      Settings.NightBrightness = next.NightBrightness;
      Settings.NightFade = next.NightFade;
      Settings.quietHours = next.quietHours;
      Settings.QuietStartMin = next.QuietStartMin;
      Settings.QuietEndMin = next.QuietEndMin;
      Settings.QuietMode = next.QuietMode;
      Settings.QuietBrightness = next.QuietBrightness;
      Settings.statusLed = next.statusLed;
      Settings.ledMode = next.ledMode;
      Settings.ledScreenOff = next.ledScreenOff;
      Settings.FailbackMin = next.FailbackMin;
      Settings.BackupEnabled = next.BackupEnabled;
    }
    if (next.invertColors != invBefore)
      g_hcukInvertDirty = true;
    if (next.DeviceName != devBefore)
      hcukApplyHostname();
  }
  else
  {
    scheduleReboot(800, true);
  }

  sendJson(s, 200, restart ? F("{\"ok\":true,\"restart\":true,\"message\":\"Saved! Restarting for display rotation...\"}")
                           : F("{\"ok\":true,\"restart\":false,\"message\":\"Settings saved & applied live!\"}"));
}

// ---------------------------------------------------------- backup/restore --

static void handleBackup(WebServer &s)
{
  if (!hcukAuth(s)) return;
  TSettings c;
  {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    c = Settings;
  }
  readPoolSettings(c);
  DynamicJsonDocument d(4096);
  d["hcukos_backup"] = 2;
  d["version"] = HCUKOS_CYD_VERSION;
  d["board_id"] = HCUKOS_BOARD_ID;
  d[JSON_SPIFFS_KEY_DEVICENAME] = c.DeviceName;
  d[JSON_SPIFFS_KEY_CUSTOMPOOLURL] = c.CustomPoolUrl;
  d[JSON_SPIFFS_KEY_HIDEDEFPWBANNER] = c.hideDefaultPwBanner;
  d[JSON_SPIFFS_KEY_POOLURL] = c.PoolAddress;
  d[JSON_SPIFFS_KEY_POOLPORT] = c.PoolPort;
  d[JSON_SPIFFS_KEY_POOLPASS] = c.PoolPassword;
  d[JSON_SPIFFS_KEY_WALLETID] = c.BtcWallet;
  d[JSON_SPIFFS_KEY_BACKUPENABLED] = c.BackupEnabled;
  d[JSON_SPIFFS_KEY_BACKUPPOOLURL] = c.BackupPoolAddress;
  d[JSON_SPIFFS_KEY_BACKUPPOOLPORT] = c.BackupPoolPort;
  d[JSON_SPIFFS_KEY_BACKUPPOOLPASS] = c.BackupPoolPassword;
  d[JSON_SPIFFS_KEY_BACKUPWALLET] = c.BackupWallet;
  d[JSON_SPIFFS_KEY_SUGGESTDIFF] = c.SuggestDiff;
  d[JSON_SPIFFS_KEY_FAILBACKMIN] = c.FailbackMin;
  d[JSON_SPIFFS_KEY_WEBTHEME] = c.WebTheme;
  d[JSON_SPIFFS_KEY_TIMEZONE] = c.Timezone;
  d[JSON_SPIFFS_KEY_STATS2NV] = c.saveStats;
  d[JSON_SPIFFS_KEY_INVCOLOR] = c.invertColors;
  d[JSON_SPIFFS_KEY_BRIGHTNESS] = c.Brightness;
  d[JSON_SPIFFS_KEY_FLIPDISPLAY] = c.flipDisplay;
  d[JSON_SPIFFS_KEY_CURRENCY] = c.Currency;
  d[JSON_SPIFFS_KEY_SCREENTIMEOUT] = c.ScreenTimeout;
  d[JSON_SPIFFS_KEY_NIGHTDIM] = c.nightDim;
  d[JSON_SPIFFS_KEY_NIGHTBRIGHTNESS] = c.NightBrightness;
  d[JSON_SPIFFS_KEY_NIGHTFADE] = c.NightFade;
  d[JSON_SPIFFS_KEY_QUIETHOURS] = c.quietHours;
  d[JSON_SPIFFS_KEY_QUIETSTART] = c.QuietStartMin;
  d[JSON_SPIFFS_KEY_QUIETEND] = c.QuietEndMin;
  d[JSON_SPIFFS_KEY_QUIETMODE] = c.QuietMode;
  d[JSON_SPIFFS_KEY_QUIETBRIGHTNESS] = c.QuietBrightness;
  d[JSON_SPIFFS_KEY_LATITUDE] = c.Latitude;
  d[JSON_SPIFFS_KEY_LONGITUDE] = c.Longitude;
  d[JSON_SPIFFS_KEY_STATUSLED] = c.statusLed;
  d[JSON_SPIFFS_KEY_LEDMODE] = c.ledMode;
  d[JSON_SPIFFS_KEY_LEDCOLOR] = c.ledColor;
  d[JSON_SPIFFS_KEY_LEDBRIGHTNESS] = c.ledBrightness;
  d[JSON_SPIFFS_KEY_LEDSCREENOFF] = c.ledScreenOff;
  d[JSON_SPIFFS_KEY_WEBPASSWORD] = c.WebPassword;
  d[JSON_SPIFFS_KEY_MQTTENABLED] = c.MqttEnabled;
  d[JSON_SPIFFS_KEY_MQTTHOST] = c.MqttHost;
  d[JSON_SPIFFS_KEY_MQTTPORT] = c.MqttPort;
  d[JSON_SPIFFS_KEY_MQTTUSER] = c.MqttUser;
  d[JSON_SPIFFS_KEY_MQTTPASS] = c.MqttPass;
  d[JSON_SPIFFS_KEY_MQTTTOPIC] = c.MqttTopic;
  String out;
  serializeJsonPretty(d, out);
  s.sendHeader("Content-Disposition", "attachment; filename=\"hcukos-cyd-settings.json\"");
  s.sendHeader("Cache-Control", "no-store");
  s.send(200, "application/json", out);
}

static String s_restoreBuf;
static bool s_restoreTooBig = false;
#define RESTORE_MAX 8192

static String applyBackupJson(const String &body, bool &restart)
{
  DynamicJsonDocument d(8192);
  if (deserializeJson(d, body) || !d.is<JsonObject>())
    return "That file is not valid settings JSON. Nothing was changed.";
  if (!d.containsKey(JSON_SPIFFS_KEY_POOLURL) && !d.containsKey(JSON_SPIFFS_KEY_BACKUPPOOLURL) && !d.containsKey("hcukos_backup"))
    return "That JSON does not look like an hcukOS / NerdMiner settings backup. Nothing was changed.";
  TSettings next;
  {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    next = Settings;
  }
  readPoolSettings(next);
  const bool invBefore = next.invertColors, flipBefore = next.flipDisplay;
  const String devBefore = next.DeviceName;
  if (d.containsKey(JSON_SPIFFS_KEY_DEVICENAME)) { next.DeviceName = d[JSON_SPIFFS_KEY_DEVICENAME].as<String>(); next.DeviceName.trim(); if (next.DeviceName.length() > 32) next.DeviceName = next.DeviceName.substring(0, 32); }
  if (d.containsKey(JSON_SPIFFS_KEY_CUSTOMPOOLURL)) { next.CustomPoolUrl = d[JSON_SPIFFS_KEY_CUSTOMPOOLURL].as<String>(); next.CustomPoolUrl.trim(); if (next.CustomPoolUrl.length() > 160) next.CustomPoolUrl = next.CustomPoolUrl.substring(0, 160); }
  if (d.containsKey(JSON_SPIFFS_KEY_HIDEDEFPWBANNER)) next.hideDefaultPwBanner = d[JSON_SPIFFS_KEY_HIDEDEFPWBANNER].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_POOLURL)) { next.PoolAddress = d[JSON_SPIFFS_KEY_POOLURL].as<String>(); next.PoolAddress.trim(); }
  if (d.containsKey(JSON_SPIFFS_KEY_POOLPORT)) next.PoolPort = constrain(d[JSON_SPIFFS_KEY_POOLPORT].as<int>(), 1, 65535);
  if (const char *v = d[JSON_SPIFFS_KEY_POOLPASS].as<const char *>()) strlcpy(next.PoolPassword, v, sizeof(next.PoolPassword));
  if (const char *v = d[JSON_SPIFFS_KEY_WALLETID].as<const char *>()) strlcpy(next.BtcWallet, v, sizeof(next.BtcWallet));
  if (d.containsKey(JSON_SPIFFS_KEY_BACKUPENABLED)) next.BackupEnabled = d[JSON_SPIFFS_KEY_BACKUPENABLED].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_BACKUPPOOLURL)) { next.BackupPoolAddress = d[JSON_SPIFFS_KEY_BACKUPPOOLURL].as<String>(); next.BackupPoolAddress.trim(); }
  if (d.containsKey(JSON_SPIFFS_KEY_BACKUPPOOLPORT)) next.BackupPoolPort = constrain(d[JSON_SPIFFS_KEY_BACKUPPOOLPORT].as<int>(), 0, 65535);
  if (const char *v = d[JSON_SPIFFS_KEY_BACKUPPOOLPASS].as<const char *>()) strlcpy(next.BackupPoolPassword, v, sizeof(next.BackupPoolPassword));
  if (const char *v = d[JSON_SPIFFS_KEY_BACKUPWALLET].as<const char *>()) strlcpy(next.BackupWallet, v, sizeof(next.BackupWallet));
  if (d.containsKey(JSON_SPIFFS_KEY_SUGGESTDIFF)) {
    double v = d[JSON_SPIFFS_KEY_SUGGESTDIFF].as<double>();
    if (v >= 0.00001 && v <= 1000000.0) next.SuggestDiff = v;
  }
  if (d.containsKey(JSON_SPIFFS_KEY_FAILBACKMIN)) next.FailbackMin = constrain(d[JSON_SPIFFS_KEY_FAILBACKMIN].as<int>(), 1, 1440);
  if (d.containsKey(JSON_SPIFFS_KEY_WEBTHEME)) next.WebTheme = constrain(d[JSON_SPIFFS_KEY_WEBTHEME].as<int>(), 0, 2);
  if (d.containsKey(JSON_SPIFFS_KEY_TIMEZONE)) next.Timezone = constrain(d[JSON_SPIFFS_KEY_TIMEZONE].as<int>(), -12, 14);
  if (d.containsKey(JSON_SPIFFS_KEY_STATS2NV)) next.saveStats = d[JSON_SPIFFS_KEY_STATS2NV].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_INVCOLOR)) next.invertColors = d[JSON_SPIFFS_KEY_INVCOLOR].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_BRIGHTNESS)) next.Brightness = constrain(d[JSON_SPIFFS_KEY_BRIGHTNESS].as<int>(), 0, 255);
  if (d.containsKey(JSON_SPIFFS_KEY_FLIPDISPLAY)) next.flipDisplay = d[JSON_SPIFFS_KEY_FLIPDISPLAY].as<bool>();
  if (const char *v = d[JSON_SPIFFS_KEY_CURRENCY].as<const char *>()) next.Currency = v;
  if (d.containsKey(JSON_SPIFFS_KEY_SCREENTIMEOUT)) next.ScreenTimeout = constrain(d[JSON_SPIFFS_KEY_SCREENTIMEOUT].as<int>(), 0, 1440);
  if (d.containsKey(JSON_SPIFFS_KEY_NIGHTDIM)) next.nightDim = d[JSON_SPIFFS_KEY_NIGHTDIM].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_NIGHTBRIGHTNESS)) next.NightBrightness = constrain(d[JSON_SPIFFS_KEY_NIGHTBRIGHTNESS].as<int>(), 1, 255);
  if (d.containsKey(JSON_SPIFFS_KEY_NIGHTFADE)) next.NightFade = constrain(d[JSON_SPIFFS_KEY_NIGHTFADE].as<int>(), 1, 240);
  if (d.containsKey(JSON_SPIFFS_KEY_QUIETHOURS)) next.quietHours = d[JSON_SPIFFS_KEY_QUIETHOURS].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_QUIETSTART)) next.QuietStartMin = constrain(d[JSON_SPIFFS_KEY_QUIETSTART].as<int>(), 0, 1439);
  if (d.containsKey(JSON_SPIFFS_KEY_QUIETEND)) next.QuietEndMin = constrain(d[JSON_SPIFFS_KEY_QUIETEND].as<int>(), 0, 1439);
  if (d.containsKey(JSON_SPIFFS_KEY_QUIETMODE)) next.QuietMode = constrain(d[JSON_SPIFFS_KEY_QUIETMODE].as<int>(), 0, 1);
  if (d.containsKey(JSON_SPIFFS_KEY_QUIETBRIGHTNESS)) next.QuietBrightness = constrain(d[JSON_SPIFFS_KEY_QUIETBRIGHTNESS].as<int>(), 1, 255);
  if (d.containsKey(JSON_SPIFFS_KEY_LATITUDE)) next.Latitude = constrain(d[JSON_SPIFFS_KEY_LATITUDE].as<float>(), -90.0f, 90.0f);
  if (d.containsKey(JSON_SPIFFS_KEY_LONGITUDE)) next.Longitude = constrain(d[JSON_SPIFFS_KEY_LONGITUDE].as<float>(), -180.0f, 180.0f);
  if (d.containsKey(JSON_SPIFFS_KEY_STATUSLED)) next.statusLed = d[JSON_SPIFFS_KEY_STATUSLED].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_LEDMODE)) next.ledMode = constrain(d[JSON_SPIFFS_KEY_LEDMODE].as<int>(), LED_MODE_OFF, LED_MODE_STEADY);
  if (d.containsKey(JSON_SPIFFS_KEY_LEDCOLOR)) next.ledColor = d[JSON_SPIFFS_KEY_LEDCOLOR].as<uint32_t>() & 0xFFFFFF;
  if (d.containsKey(JSON_SPIFFS_KEY_LEDBRIGHTNESS)) next.ledBrightness = constrain(d[JSON_SPIFFS_KEY_LEDBRIGHTNESS].as<int>(), 1, 255);
  if (d.containsKey(JSON_SPIFFS_KEY_LEDSCREENOFF)) next.ledScreenOff = d[JSON_SPIFFS_KEY_LEDSCREENOFF].as<bool>();
  if (const char *v = d[JSON_SPIFFS_KEY_WEBPASSWORD].as<const char *>()) {
    if (*v && strlen(v) <= 63) next.WebPassword = v;
  }
  if (d.containsKey(JSON_SPIFFS_KEY_MQTTENABLED)) next.MqttEnabled = d[JSON_SPIFFS_KEY_MQTTENABLED].as<bool>();
  if (const char *v = d[JSON_SPIFFS_KEY_MQTTHOST].as<const char *>()) next.MqttHost = String(v).substring(0, 64);
  if (d.containsKey(JSON_SPIFFS_KEY_MQTTPORT)) next.MqttPort = constrain(d[JSON_SPIFFS_KEY_MQTTPORT].as<int>(), 1, 65535);
  if (const char *v = d[JSON_SPIFFS_KEY_MQTTUSER].as<const char *>()) next.MqttUser = String(v).substring(0, 64);
  if (const char *v = d[JSON_SPIFFS_KEY_MQTTPASS].as<const char *>()) next.MqttPass = String(v).substring(0, 64);
  if (const char *v = d[JSON_SPIFFS_KEY_MQTTTOPIC].as<const char *>()) next.MqttTopic = String(v).substring(0, 64);
  if (next.PoolAddress.isEmpty())
    return "The backup has an empty primary pool URL. Nothing was changed.";
  if (!nvMem.saveConfig(&next))
    return "Could not write the settings to flash. Nothing was changed.";
  restart = (next.flipDisplay != flipBefore);
  if (!restart)
  {
    requestPoolChange(next);
    mqttSettingsChanged();
    requestCurrencyChange(currencyFor(next.Currency).code);
    {
      std::lock_guard<std::mutex> lock(g_settingsMutex);
      Settings.DeviceName = next.DeviceName;
      Settings.CustomPoolUrl = next.CustomPoolUrl;
      Settings.hideDefaultPwBanner = next.hideDefaultPwBanner;
      Settings.WebPassword = next.WebPassword;
      Settings.WebTheme = next.WebTheme;
      Settings.Timezone = next.Timezone;
      Settings.saveStats = next.saveStats;
      Settings.invertColors = next.invertColors;
      Settings.Brightness = next.Brightness;
      Settings.ScreenTimeout = next.ScreenTimeout;
      Settings.nightDim = next.nightDim;
      Settings.NightBrightness = next.NightBrightness;
      Settings.NightFade = next.NightFade;
      Settings.quietHours = next.quietHours;
      Settings.QuietStartMin = next.QuietStartMin;
      Settings.QuietEndMin = next.QuietEndMin;
      Settings.QuietMode = next.QuietMode;
      Settings.QuietBrightness = next.QuietBrightness;
      Settings.Latitude = next.Latitude;
      Settings.Longitude = next.Longitude;
      Settings.statusLed = next.statusLed;
      Settings.ledMode = next.ledMode;
      Settings.ledColor = next.ledColor;
      Settings.ledBrightness = next.ledBrightness;
      Settings.ledScreenOff = next.ledScreenOff;
      Settings.FailbackMin = next.FailbackMin;
      Settings.BackupEnabled = next.BackupEnabled;
      Settings.MqttEnabled = next.MqttEnabled;
      Settings.MqttHost = next.MqttHost;
      Settings.MqttPort = next.MqttPort;
      Settings.MqttUser = next.MqttUser;
      Settings.MqttPass = next.MqttPass;
      Settings.MqttTopic = next.MqttTopic;
    }
    if (next.invertColors != invBefore)
      g_hcukInvertDirty = true;
    if (next.DeviceName != devBefore)
      hcukApplyHostname();
  }
  return "";
}

static void handleRestoreUpload(WebServer &s)
{
  HTTPUpload &u = s.upload();
  if (u.status == UPLOAD_FILE_START)
  {
    s_restoreBuf = "";
    s_restoreTooBig = false;
  }
  else if (u.status == UPLOAD_FILE_WRITE)
  {
    if (s_restoreBuf.length() + u.currentSize > RESTORE_MAX)
      s_restoreTooBig = true;
    else
      s_restoreBuf.concat((const char *)u.buf, u.currentSize);
  }
}

static void handleRestoreDone(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { s.send(403, "text/plain", "Forbidden"); return; }
  if (s_restoreTooBig) { s_restoreBuf = ""; s.send(400, "text/plain", "Backup file too large."); return; }
  bool restart = false;
  const String err = applyBackupJson(s_restoreBuf, restart);
  s_restoreBuf = "";
  if (err.length()) { s.send(400, "text/plain", err); return; }
  if (restart) scheduleReboot(800, true);
  s.send(200, "text/plain", restart ? "Restored; restarting..." : "Restored and applied live.");
}

// ------------------------------------------------------------ power & OTA --

static void handleReboot(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { sendJson(s, 403, F("{\"ok\":false}")); return; }
  scheduleReboot(600, true);
  sendJson(s, 200, F("{\"ok\":true}"));
}

static void handleFactoryReset(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { sendJson(s, 403, F("{\"ok\":false}")); return; }
  nvMem.deleteConfig();
  {
    std::lock_guard<std::mutex> lock(s_bsMutex);
    memset(&s_bs, 0, sizeof(s_bs));
    s_bs.magic = BS_MAGIC;
    s_bs.version = BS_VER;
    hcukDailyRingInit(s_dailyRing);
    flushBestSharesLocked();
    if (SPIFFS.begin(false))
    {
      SPIFFS.remove(DAILY_RING_PATH);
      SPIFFS.remove(DAILY_RING_TMP);
    }
  }
  scheduleReboot(600, false);
  sendJson(s, 200, F("{\"ok\":true}"));
}

static bool s_otaAuthed = false;
static bool s_otaOk = false;
static String s_otaErr;

static void handleUpdateDone(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!s_otaOk)
  {
    s.send(400, "text/plain", s_otaErr.length() ? s_otaErr : "Update failed.");
    return;
  }
  s.sendHeader("Connection", "close");
  s.send(200, "text/plain", "Update written. Restarting into the new firmware...");
  scheduleReboot(600, true);
}

static void handleUpdateUpload(WebServer &s)
{
  HTTPUpload &u = s.upload();
  if (u.status == UPLOAD_FILE_START)
  {
    s_otaOk = false;
    s_otaErr = "";
    s_otaAuthed = s.authenticate("admin", Settings.WebPassword.c_str()) && hcukSameOrigin(s);
    if (!s_otaAuthed) { s_otaErr = "Not authorised."; return; }
    const esp_partition_t *slot = esp_ota_get_next_update_partition(nullptr);
    if (!slot) { s_otaErr = "No second firmware slot on this flash layout."; return; }
    Serial.printf("[HCUKOS] OTA start: %s\n", u.filename.c_str());
    if (!Update.begin(slot->size, U_FLASH))
      s_otaErr = String("Cannot start update: ") + Update.errorString();
  }
  else if (u.status == UPLOAD_FILE_WRITE)
  {
    if (!s_otaAuthed || s_otaErr.length()) return;
    if (u.totalSize == 0)
    {
      if (u.currentSize < 16 || u.buf[0] != 0xE9)
      {
        s_otaErr = "Not an ESP32 app image (choose the *-app-update.bin file, not the factory image).";
        Update.abort();
        return;
      }
      if (u.currentSize > 14 && (u.buf[12] != 0x00 || u.buf[13] != 0x00))
      {
        s_otaErr = "This image is not built for the ESP32.";
        Update.abort();
        return;
      }
    }
    if (Update.write(u.buf, u.currentSize) != u.currentSize)
      s_otaErr = String("Write failed: ") + Update.errorString();
  }
  else if (u.status == UPLOAD_FILE_END)
  {
    if (!s_otaAuthed || s_otaErr.length()) return;
    s_otaOk = Update.end(true);
    if (!s_otaOk) s_otaErr = String("Update failed: ") + Update.errorString();
    Serial.printf("[HCUKOS] OTA end: %s (%u bytes)\n", s_otaOk ? "ok" : "failed", (unsigned)u.totalSize);
  }
  else if (u.status == UPLOAD_FILE_ABORTED)
  {
    Update.abort();
    s_otaErr = "Upload aborted.";
  }
}

void hcukRegisterRoutes(WebServer &server)
{
  server.on("/", HTTP_GET, [&server]() { handleUi(server); });
  server.on("/settings", HTTP_GET, [&server]() {
    server.sendHeader("Location", "/#pools");
    server.send(302, "text/plain", "");
  });
  server.on("/api/best-shares", HTTP_GET, [&server]() { handleBestSharesGet(server); });
  server.on("/api/best-shares/reset", HTTP_POST, [&server]() { handleBestSharesReset(server); });
  server.on("/api/config", HTTP_GET, [&server]() { handleConfigGet(server); });
  server.on("/api/config", HTTP_POST, [&server]() { handleConfigPost(server); });
  server.on("/api/backup", HTTP_GET, [&server]() { handleBackup(server); });
  server.on("/api/restore", HTTP_POST, [&server]() { handleRestoreDone(server); }, [&server]() { handleRestoreUpload(server); });
  server.on("/api/reboot", HTTP_POST, [&server]() { handleReboot(server); });
  server.on("/api/factory-reset", HTTP_POST, [&server]() { handleFactoryReset(server); });
  server.on("/update", HTTP_POST, [&server]() { handleUpdateDone(server); }, [&server]() { handleUpdateUpload(server); });
}

// ------------------------------------------------------------- TFT accent --

int hcukTftAccent()
{
#if defined(ESP32_2432S028R) || defined(ESP32_2432S028_2USB)
  Preferences p;
  if (!p.begin("cyd_ui", true))
    return 0;
  int a = p.getUChar("accent", 0) % 6;
  p.end();
  return a;
#else
  return 0;
#endif
}

void hcukSetTftAccent(int idx)
{
#if defined(ESP32_2432S028R) || defined(ESP32_2432S028_2USB)
  Preferences p;
  if (p.begin("cyd_ui", false))
  {
    p.putUChar("accent", (uint8_t)(idx % 6));
    p.end();
    g_hcukAccentDirty = true;
  }
#else
  (void)idx;
#endif
}
