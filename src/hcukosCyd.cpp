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
#include <esp_timer.h>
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


// beta.6 forward declarations (helpers defined further down)
static bool hcukAuth(WebServer &s);
static bool hcukSameOrigin(WebServer &s);
static void sendJson(WebServer &s, int code, const String &json, bool cors = false);
static void appendJsonEscaped(String &dst, const char *src);

// ------------------------------------------------ beta.6: Auto Restart, pool presets, header logo --
// Auto Restart every N hours of uptime (0 = off, default). Stored in its own NVS namespace so the
// existing settings file layout is untouched. Best shares, the daily ring and stats are saved by the
// scheduled-reboot path before ESP.restart().
static const uint16_t HCUK_AUTORESTART_MAX_H = 5000;
static uint16_t s_autoRestartH = 0;
static bool s_autoRestartLoaded = false;

static uint16_t autoRestartHours()
{
  if (!s_autoRestartLoaded)
  {
    Preferences p;
    if (p.begin("hcuk_b6", true)) { s_autoRestartH = p.getUShort("arh", 0); p.end(); }
    if (s_autoRestartH > HCUK_AUTORESTART_MAX_H) s_autoRestartH = 0;
    s_autoRestartLoaded = true;
  }
  return s_autoRestartH;
}

static bool setAutoRestartHours(int h)
{
  if (h < 0 || h > HCUK_AUTORESTART_MAX_H) return false;
  Preferences p;
  if (!p.begin("hcuk_b6", false)) return false;
  const bool ok = p.putUShort("arh", (uint16_t)h) > 0 || h == 0;
  if (h == 0) p.putUShort("arh", 0);
  p.end();
  s_autoRestartH = (uint16_t)h;
  s_autoRestartLoaded = true;
  return ok;
}

static bool autoRestartDue(uint16_t hours, int64_t uptimeS)
{
  return hours > 0 && uptimeS >= (int64_t)hours * 3600;
}

// 8 pool presets (rc8 parity). JSON array in NVS. Pool details only: name, url, port. Never wallet / worker.
static const char *HCUK_PRESETS_DEFAULT =
    "[{\"name\":\"hcukPOOL BTC\",\"url\":\"192.168.50.124\",\"port\":4333},"
    "{\"name\":\"hcukPOOL BCH\",\"url\":\"192.168.50.124\",\"port\":4343},"
    "{\"name\":\"hcukPOOL DGB\",\"url\":\"192.168.50.124\",\"port\":4353},"
    "{\"name\":\"Rabid z0\",\"url\":\"z0.rabidmining.com\",\"port\":23333},"
    "{},{},{},{}]";

static String loadPresetsJson(bool &custom)
{
  String saved;
  Preferences p;
  if (p.begin("hcuk_b6", true)) { saved = p.getString("presets", ""); p.end(); }
  custom = false;
  if (saved.length() && saved[0] == '[')
  {
    DynamicJsonDocument chk(4096);
    if (!deserializeJson(chk, saved) && chk.is<JsonArray>() && chk.as<JsonArray>().size() == 8) custom = true;
  }
  return custom ? saved : String(HCUK_PRESETS_DEFAULT);
}

static void sendPresets(WebServer &s)
{
  bool custom = false;
  String arr = loadPresetsJson(custom);
  DynamicJsonDocument in(4096);
  deserializeJson(in, arr);
  String out = String("{\"custom\":") + (custom ? "true" : "false") + ",\"presets\":[";
  int i = 0;
  for (JsonObjectConst pp : in.as<JsonArrayConst>())
  {
    const char *url = pp["url"] | "";
    if (i++) out += ',';
    out += "{\"empty\":";
    out += url[0] ? "false" : "true";
    out += ",\"name\":\"";
    appendJsonEscaped(out, pp["name"] | "");
    out += "\",\"url\":\"";
    appendJsonEscaped(out, url);
    out += "\",\"port\":";
    out += String((int)(pp["port"] | 0));
    out += '}';
  }
  out += "]}";
  sendJson(s, 200, out);
}

static void handlePresetsGet(WebServer &s)
{
  if (!hcukAuth(s)) return;
  sendPresets(s);
}

static void handlePresetsPost(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { sendJson(s, 403, F("{\"ok\":false,\"message\":\"Forbidden\"}")); return; }
  DynamicJsonDocument d(6144);
  if (deserializeJson(d, s.arg("plain")) || !d.is<JsonObject>()) { sendJson(s, 400, F("{\"ok\":false,\"message\":\"Invalid JSON\"}")); return; }
  Preferences p;
  if (d["reset"] | false)
  {
    if (p.begin("hcuk_b6", false)) { p.remove("presets"); p.end(); }
    sendPresets(s);
    return;
  }
  JsonArrayConst in = d["presets"].as<JsonArrayConst>();
  if (in.isNull() || in.size() != 8) { sendJson(s, 400, F("{\"ok\":false,\"message\":\"presets must be a list of 8\"}")); return; }
  DynamicJsonDocument store(4096);
  JsonArray out = store.to<JsonArray>();
  for (JsonObjectConst pp : in)
  {
    JsonObject o = out.createNestedObject();
    const char *url = pp["url"] | "";
    if (!url[0]) continue;
    const int port = pp["port"] | 0;
    const char *nm = pp["name"] | "";
    if (port < 1 || port > 65535 || strlen(url) > 96 || strlen(nm) > 32) { sendJson(s, 400, F("{\"ok\":false,\"message\":\"invalid preset\"}")); return; }
    o["name"] = nm;
    o["url"] = url;
    o["port"] = port;
  }
  String txt;
  serializeJson(store, txt);
  if (txt.length() > 3000) { sendJson(s, 400, F("{\"ok\":false,\"message\":\"presets too large\"}")); return; }
  if (!p.begin("hcuk_b6", false)) { sendJson(s, 500, F("{\"ok\":false,\"message\":\"flash error\"}")); return; }
  p.putString("presets", txt);
  p.end();
  sendPresets(s);
}

// Custom web header logo (upload / hide / reset), stored in SPIFFS. Max 32 KB stored; the browser
// scales larger pictures (up to 256 KB picked) down before upload.
static const size_t HCUK_LOGO_MAX = 32 * 1024;
static const char *HCUK_LOGO_PATH = "/hdrlogo.bin";
static bool logoHidden()
{
  Preferences p;
  uint16_t v = 0;
  if (p.begin("hcuk_b6", true)) { v = p.getUShort("hdrhide", 0); p.end(); }
  return v != 0;
}
static bool logoPresent()
{
  if (!SPIFFS.begin(false)) return false;
  return SPIFFS.exists(HCUK_LOGO_PATH);
}
static String logoMimeStored()
{
  Preferences p;
  String m = "image/png";
  if (p.begin("hcuk_b6", true)) { m = p.getString("hdrmime", "image/png"); p.end(); }
  return m;
}

static void handleLogoInfo(WebServer &s)
{
  String out = String("{\"custom\":") + (logoPresent() ? "true" : "false") + ",\"hidden\":";
  out += logoHidden() ? "true" : "false";
  out += ",\"maxBytes\":";
  out += String((unsigned)HCUK_LOGO_MAX);
  out += '}';
  sendJson(s, 200, out);
}

static void handleLogoGet(WebServer &s)
{
  if (!logoPresent()) { s.send(404, "text/plain", "no custom logo"); return; }
  File f = SPIFFS.open(HCUK_LOGO_PATH, "r");
  if (!f) { s.send(404, "text/plain", "no custom logo"); return; }
  s.sendHeader("Cache-Control", "no-cache");
  s.streamFile(f, logoMimeStored());
  f.close();
}

static const char *HCUK_LOGO_TMP = "/hdrlogo.tmp";
static File s_logoFile;
static size_t s_logoWritten = 0;
static bool s_logoTooBig = false;
static bool s_logoWriteErr = false;
static uint8_t s_logoHead[12];
static size_t s_logoHeadLen = 0;

static const char *detectImageMime(const uint8_t *b, size_t n)
{
  if (n >= 8 && b[0] == 0x89 && b[1] == 'P' && b[2] == 'N' && b[3] == 'G') return "image/png";
  if (n >= 3 && b[0] == 0xFF && b[1] == 0xD8 && b[2] == 0xFF) return "image/jpeg";
  if (n >= 12 && !memcmp(b, "RIFF", 4) && !memcmp(b + 8, "WEBP", 4)) return "image/webp";
  if (n >= 6 && !memcmp(b, "GIF8", 4)) return "image/gif";
  return nullptr;
}

// Streamed straight to SPIFFS (no 32 KB heap buffer), so uploads never eat into the mining heap.
static void handleLogoUpload(WebServer &s)
{
  HTTPUpload &u = s.upload();
  if (u.status == UPLOAD_FILE_START)
  {
    s_logoWritten = 0;
    s_logoTooBig = false;
    s_logoWriteErr = false;
    s_logoHeadLen = 0;
    if (s_logoFile) s_logoFile.close();
    if (!SPIFFS.begin(true)) { s_logoWriteErr = true; return; }
    s_logoFile = SPIFFS.open(HCUK_LOGO_TMP, "w");
    if (!s_logoFile) s_logoWriteErr = true;
  }
  else if (u.status == UPLOAD_FILE_WRITE)
  {
    if (s_logoHeadLen < sizeof(s_logoHead))
    {
      const size_t n = std::min(sizeof(s_logoHead) - s_logoHeadLen, (size_t)u.currentSize);
      memcpy(s_logoHead + s_logoHeadLen, u.buf, n);
      s_logoHeadLen += n;
    }
    if (s_logoWritten + u.currentSize > HCUK_LOGO_MAX) { s_logoTooBig = true; return; }
    if (s_logoFile && !s_logoTooBig)
    {
      if (s_logoFile.write(u.buf, u.currentSize) != u.currentSize) s_logoWriteErr = true;
    }
    s_logoWritten += u.currentSize;
  }
  else if (u.status == UPLOAD_FILE_END || u.status == UPLOAD_FILE_ABORTED)
  {
    if (s_logoFile) s_logoFile.close();
  }
}

static void discardLogoTmp()
{
  if (s_logoFile) s_logoFile.close();
  if (SPIFFS.begin(false)) SPIFFS.remove(HCUK_LOGO_TMP);
}

static void handleLogoUploadDone(WebServer &s)
{
  if (s_logoFile) s_logoFile.close();
  if (!hcukAuth(s)) { discardLogoTmp(); return; }
  if (!hcukSameOrigin(s)) { discardLogoTmp(); sendJson(s, 403, F("{\"ok\":false,\"message\":\"Forbidden\"}")); return; }
  if (s_logoTooBig || s_logoWritten == 0)
  {
    discardLogoTmp();
    sendJson(s, 400, F("{\"ok\":false,\"message\":\"Logo must be an image up to 32 KB after scaling.\"}"));
    return;
  }
  const char *mime = detectImageMime(s_logoHead, s_logoHeadLen);
  if (!mime) { discardLogoTmp(); sendJson(s, 400, F("{\"ok\":false,\"message\":\"Not a PNG, JPEG, WebP or GIF image.\"}")); return; }
  if (s_logoWriteErr) { discardLogoTmp(); sendJson(s, 500, F("{\"ok\":false,\"message\":\"Logo write incomplete (storage full?)\"}")); return; }
  SPIFFS.remove(HCUK_LOGO_PATH);
  if (!SPIFFS.rename(HCUK_LOGO_TMP, HCUK_LOGO_PATH)) { discardLogoTmp(); sendJson(s, 500, F("{\"ok\":false,\"message\":\"Could not store logo\"}")); return; }
  Preferences p;
  if (p.begin("hcuk_b6", false)) { p.putString("hdrmime", mime); p.end(); }
  handleLogoInfo(s);
}

static void handleLogoReset(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { sendJson(s, 403, F("{\"ok\":false}")); return; }
  if (SPIFFS.begin(false)) SPIFFS.remove(HCUK_LOGO_PATH);
  handleLogoInfo(s);
}

static void handleLogoHide(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { sendJson(s, 403, F("{\"ok\":false}")); return; }
  const bool on = s.hasArg("on") ? s.arg("on").toInt() != 0 : true;
  Preferences p;
  if (p.begin("hcuk_b6", false)) { p.putUShort("hdrhide", on ? 1 : 0); p.end(); }
  handleLogoInfo(s);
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
static constexpr uint32_t BS_VER_V2 = 2;
static constexpr uint32_t BS_VER = 3;
static constexpr uint8_t BS_MAX_TOP_OLD = 10;
static constexpr uint8_t BS_MAX_TOP = 25; // CYD-03: Top 25 best shares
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
  TopShareEntry top[BS_MAX_TOP_OLD];
};

struct BestSharesStoreV2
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
  TopShareEntry top[BS_MAX_TOP_OLD];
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

// CYD-06: Thread-safe LCD alert state
static std::mutex s_lcdAlertMutex;
static HcukLcdAlert s_lcdAlert = {};

void hcukTriggerLcdAlert(bool isBlock, double diff, const char *pool)
{
  std::lock_guard<std::mutex> lock(s_lcdAlertMutex);
  s_lcdAlert.active = true;
  s_lcdAlert.isBlock = isBlock;
  s_lcdAlert.diff = diff;
  strlcpy(s_lcdAlert.pool, pool ? pool : "", sizeof(s_lcdAlert.pool));
}

bool hcukLcdAlertActive()
{
  std::lock_guard<std::mutex> lock(s_lcdAlertMutex);
  return s_lcdAlert.active;
}

bool hcukGetLcdAlert(HcukLcdAlert &out)
{
  std::lock_guard<std::mutex> lock(s_lcdAlertMutex);
  out = s_lcdAlert;
  return s_lcdAlert.active;
}

void hcukDismissLcdAlert()
{
  std::lock_guard<std::mutex> lock(s_lcdAlertMutex);
  s_lcdAlert.active = false;
}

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
    else if (len == sizeof(BestSharesStoreV2))
    {
      BestSharesStoreV2 v2 = {};
      if (p.getBytes("state", &v2, sizeof(v2)) == sizeof(v2) &&
          v2.magic == BS_MAGIC && v2.version == BS_VER_V2 && v2.count <= BS_MAX_TOP_OLD)
      {
        s_bs.allTimeBest = v2.allTimeBest;
        s_bs.best24h = v2.best24h;
        s_bs.best7d = v2.best7d;
        s_bs.win24hStart = v2.win24hStart;
        s_bs.win7dStart = v2.win7dStart;
        s_bs.win24hEpoch = v2.win24hEpoch;
        s_bs.win7dEpoch = v2.win7dEpoch;
        s_bs.count = v2.count;
        s_bs.allTimeBestHasEpoch = v2.allTimeBestHasEpoch;
        s_bs.allTimeBlocks = v2.allTimeBlocks;
        s_bs.allTimeBestTs = v2.allTimeBestTs;
        memcpy(s_bs.top, v2.top, sizeof(v2.top));
        s_bsDirty = true;
      }
    }
    else if (len == sizeof(BestSharesStoreV1))
    {
      BestSharesStoreV1 v1 = {};
      if (p.getBytes("state", &v1, sizeof(v1)) == sizeof(v1) &&
          v1.magic == BS_MAGIC && v1.version == BS_VER_V1 && v1.count <= BS_MAX_TOP_OLD)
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
  const double prevAtb = s_bs.allTimeBest;
  bool newAtb = false;
  if (diff > s_bs.allTimeBest)
  {
    s_bs.allTimeBest = diff;
    s_bs.allTimeBestTs = nowVal;
    s_bs.allTimeBestHasEpoch = isEp;
    changed = true;
    newAtb = (prevAtb > 0.0);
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
  if (Settings.lcdAlertEnabled && (isBlock || newAtb))
  {
    hcukTriggerLcdAlert(isBlock, diff, pool);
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

  // beta.6: Auto Restart every N hours of uptime (off by default). Uses the scheduled clean reboot,
  // which saves best shares, the daily ring and stats before ESP.restart().
  {
    static uint32_t s_arLastCheck = 0;
    if (nowMs - s_arLastCheck >= 30000UL)
    {
      s_arLastCheck = nowMs;
      const uint16_t arh = autoRestartHours();
      if (s_rebootAt == 0 && autoRestartDue(arh, esp_timer_get_time() / 1000000LL))
      {
        log_w("hcukOS Auto Restart: %u h of uptime reached; saving best shares and restarting", (unsigned)arh);
        scheduleReboot(500, true);
      }
    }
  }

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

static void sendJson(WebServer &s, int code, const String &json, bool cors)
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

static void appendJsonEscaped(String &dst, const char *src)
{
  if (!src) return;
  for (const char *p = src; *p; ++p)
  {
    if (*p == '"' || *p == '\\') { dst += '\\'; dst += *p; }
    else if ((unsigned char)*p >= 0x20) dst += *p;
  }
}

// CYD-02 + CYD-03 + CYD-08: Stream /api/best-shares directly in small chunks without
// allocating a 10+ KB DynamicJsonDocument + duplicate serialized String on the heap.
static void handleBestSharesGet(WebServer &s)
{
  s.sendHeader("Cache-Control", "no-store");
  s.sendHeader("Access-Control-Allow-Origin", "*");
  s.setContentLength(CONTENT_LENGTH_UNKNOWN);
  s.send(200, "application/json", "");

  BestSharesStore snap;
  RollingBestSummary r;
  double cur = 0, sessBest = 0, allBest = 0;
  uint32_t nowVal = 0, todayDay = 0, sessTs = 0, sessBlocks = 0;
  uint8_t isEp = 0, sessHasEp = 0;
  double d31Vals[31];
  uint32_t d31Days[31];
  int d31Count = 0;

  {
    std::lock_guard<std::mutex> lock(s_bsMutex);
    nowVal = nowTimeOrUptime(isEp);
    rollWindowsLocked(nowVal, isEp);
    cur = getBestDiff();
    sessBest = cur > s_sessionBest ? cur : s_sessionBest;
    allBest = cur > s_bs.allTimeBest ? cur : s_bs.allTimeBest;
    sessTs = s_sessionBestTs;
    sessHasEp = s_sessionBestHasEpoch;
    sessBlocks = s_sessionBlocks;
    snap = s_bs;
    todayDay = isEp ? (nowVal / 86400UL) : s_dailyRing.lastDayIndex;
    r = hcukDailyRingComputeRolling(s_dailyRing, todayDay, sessBest);
    if (todayDay >= 30)
    {
      d31Count = 31;
      for (int i = 30; i >= 0; --i)
      {
        const uint32_t dayIdx = todayDay - (uint32_t)i;
        double val = hcukDailyRingGetDay(s_dailyRing, dayIdx);
        if (i == 0 && sessBest > val) val = sessBest;
        d31Days[30 - i] = dayIdx;
        d31Vals[30 - i] = val;
      }
    }
  }

  char buf[512];
  snprintf(buf, sizeof(buf),
    "{\"clock_synced\":%s,\"now_epoch\":%lu,\"session_best\":%.6g,\"session_best_ts\":%lu,"
    "\"session_best_has_epoch\":%s,\"all_time_best\":%.6g,\"all_time_best_ts\":%lu,"
    "\"all_time_best_has_epoch\":%s,\"best_24h\":%.6g,\"best_7d\":%.6g,"
    "\"session_blocks\":%lu,\"all_time_blocks\":%lu,",
    isEp ? "true" : "false", (unsigned long)(isEp ? nowVal : 0), sessBest, (unsigned long)sessTs,
    sessHasEp ? "true" : "false", allBest, (unsigned long)snap.allTimeBestTs,
    snap.allTimeBestHasEpoch ? "true" : "false",
    cur > snap.best24h ? cur : snap.best24h,
    cur > snap.best7d ? cur : snap.best7d,
    (unsigned long)sessBlocks, (unsigned long)snap.allTimeBlocks);
  s.sendContent(buf);

  snprintf(buf, sizeof(buf),
    "\"rolling\":{\"history_days\":%lu,\"w1d\":%.6g,\"w7d\":%.6g,\"w30d\":%.6g,\"w60d\":%.6g,"
    "\"w90d\":%.6g,\"w120d\":%.6g,\"w150d\":%.6g,\"w180d\":%.6g,\"w210d\":%.6g,"
    "\"w240d\":%.6g,\"w270d\":%.6g,\"w300d\":%.6g,\"w330d\":%.6g,\"w365d\":%.6g},",
    (unsigned long)r.historyDays,
    r.w1d, r.w7d, r.w30d, r.w60d, r.w90d, r.w120d, r.w150d,
    r.w180d, r.w210d, r.w240d, r.w270d, r.w300d, r.w330d, r.w365d);
  s.sendContent(buf);

  snprintf(buf, sizeof(buf),
    "\"lit\":{\"w1d\":%s,\"w7d\":%s,\"w30d\":%s,\"w60d\":%s,\"w90d\":%s,"
    "\"w120d\":%s,\"w150d\":%s,\"w180d\":%s,\"w210d\":%s,\"w240d\":%s,"
    "\"w270d\":%s,\"w300d\":%s,\"w330d\":%s,\"w365d\":%s},\"daily31\":[",
    r.lit1d?"true":"false", r.lit7d?"true":"false", r.lit30d?"true":"false", r.lit60d?"true":"false",
    r.lit90d?"true":"false", r.lit120d?"true":"false", r.lit150d?"true":"false", r.lit180d?"true":"false",
    r.lit210d?"true":"false", r.lit240d?"true":"false", r.lit270d?"true":"false", r.lit300d?"true":"false",
    r.lit330d?"true":"false", r.lit365d?"true":"false");
  s.sendContent(buf);

  for (int i = 0; i < d31Count; ++i)
  {
    char iso[12];
    hcukDayIndexToIsoDate(d31Days[i], iso, sizeof(iso));
    snprintf(buf, sizeof(buf), "%s{\"date\":\"%s\",\"diff\":%.6g}", i ? "," : "", iso, d31Vals[i]);
    s.sendContent(buf);
  }
  s.sendContent("],\"top\":[");

  for (uint8_t i = 0; i < snap.count && i < BS_MAX_TOP; ++i)
  {
    String item;
    item.reserve(160);
    if (i) item += ',';
    snprintf(buf, sizeof(buf), "{\"diff\":%.6g,\"ts\":%lu,\"uptime_s\":%lu,\"pool\":\"",
      snap.top[i].diff, (unsigned long)snap.top[i].ts, (unsigned long)snap.top[i].uptime_s);
    item += buf;
    appendJsonEscaped(item, snap.top[i].pool);
    snprintf(buf, sizeof(buf), "\",\"backup\":%s,\"block\":%s,\"has_epoch\":%s}",
      snap.top[i].isBackup ? "true" : "false",
      snap.top[i].isBlock ? "true" : "false",
      snap.top[i].hasEpoch ? "true" : "false");
    item += buf;
    s.sendContent(item);
  }
  s.sendContent("]}");
  s.sendContent("");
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
  d["led_screen_dim"] = c.ledScreenDim;
  d["lcd_alert"] = c.lcdAlertEnabled;
  d["tft_refresh_sec"] = c.TftRefreshSec;
  d["low_overhead"] = c.lowOverheadMining;
  d["github_repo"] = HCUKOS_GITHUB_REPO;
  d["stratum_ua"] = HCUKOS_STRATUM_UA;
  d["sv2_supported"] = false;
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  d["sv2_note"] = "ESP32-S3 has internal SRAM headroom for a future SV2 Noise client, but this NerdMiner SV1 codebase does not yet include an SV2 client.";
#else
  d["sv2_note"] = "Classic ESP32 fails the mandatory RAM gate for SV2 Noise/X25519 alongside WiFi + Web UI + TFT (SV1 only).";
#endif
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
  d["auto_restart_hours"] = autoRestartHours(); // beta.6 (0 = off)
  d["auto_restart_max"] = HCUK_AUTORESTART_MAX_H;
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
  if (d.containsKey("led_screen_dim")) next.ledScreenDim = d["led_screen_dim"].as<bool>();
  if (d.containsKey("lcd_alert")) next.lcdAlertEnabled = d["lcd_alert"].as<bool>();
  if (d.containsKey("tft_refresh_sec")) next.TftRefreshSec = constrain(d["tft_refresh_sec"].as<int>(), 1, 5);
  if (d.containsKey("low_overhead")) next.lowOverheadMining = d["low_overhead"].as<bool>();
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
  if (d.containsKey("auto_restart_hours"))
  {
    const int h = d["auto_restart_hours"].as<int>();
    if (h < 0 || h > HCUK_AUTORESTART_MAX_H) { sendJson(s, 400, F("{\"ok\":false,\"message\":\"Auto Restart hours must be 0 (off) to 5000.\"}")); return; }
    if (!setAutoRestartHours(h)) { sendJson(s, 500, F("{\"ok\":false,\"message\":\"Could not save Auto Restart.\"}")); return; }
  }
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
  // beta.6: Auto Restart, pool presets and header-logo hide flag travel with the backup
  d["auto_restart_hours"] = autoRestartHours();
  {
    bool custom = false;
    String pj = loadPresetsJson(custom);
    if (custom) d["hc_presets"] = serialized(pj);
  }
  d["header_logo_hidden"] = logoHidden();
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
  if (d.containsKey("auto_restart_hours"))
  {
    const int h = d["auto_restart_hours"].as<int>();
    if (h >= 0 && h <= HCUK_AUTORESTART_MAX_H) setAutoRestartHours(h);
  }
  if (d["hc_presets"].is<JsonArrayConst>() && d["hc_presets"].as<JsonArrayConst>().size() == 8)
  {
    String pj;
    serializeJson(d["hc_presets"], pj);
    Preferences p;
    if (pj.length() <= 3000 && p.begin("hcuk_b6", false)) { p.putString("presets", pj); p.end(); }
  }
  if (d.containsKey("header_logo_hidden"))
  {
    Preferences p;
    if (p.begin("hcuk_b6", false)) { p.putUShort("hdrhide", d["header_logo_hidden"].as<bool>() ? 1 : 0); p.end(); }
  }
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
#if defined(CONFIG_IDF_TARGET_ESP32S3)
      if (u.currentSize > 14 && (u.buf[12] != 0x09 || u.buf[13] != 0x00))
      {
        s_otaErr = "This image is not built for the ESP32-S3.";
        Update.abort();
        return;
      }
#else
      if (u.currentSize > 14 && (u.buf[12] != 0x00 || u.buf[13] != 0x00))
      {
        s_otaErr = "This image is not built for the classic ESP32.";
        Update.abort();
        return;
      }
#endif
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

// CYD-04: Lightweight mDNS HTTP service discovery (0 extra heap/socket churn)
static void handleSwarmMdns(WebServer &s)
{
  s.sendHeader("Cache-Control", "no-store");
  s.sendHeader("Access-Control-Allow-Origin", "*");
  int n = MDNS.queryService("http", "tcp");
  String out;
  out.reserve(512);
  out = "{\"miners\":[";
  int emitted = 0;
  for (int i = 0; i < n && emitted < 16; ++i)
  {
    IPAddress ip = MDNS.IP(i);
    if (ip[0] == 0) continue;
    String ipStr = ip.toString();
    String host = MDNS.hostname(i);
    if (emitted++) out += ',';
    out += "{\"ip\":\"";
    out += ipStr;
    out += "\",\"label\":\"";
    appendJsonEscaped(out, host.c_str());
    out += "\"}";
  }
  out += "]}";
  s.send(200, "application/json", out);
}

// CYD-06: Preview & dismiss LCD alert from System UI
static void handleLcdAlertPreview(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { sendJson(s, 403, F("{\"ok\":false,\"message\":\"Forbidden\"}")); return; }
  bool isBlk = s.hasArg("block") && s.arg("block") == "1";
  double diff = hcukAllTimeBest() > 0 ? hcukAllTimeBest() : 1234.56;
  hcukTriggerLcdAlert(isBlk, diff, activePoolAddress().c_str());
  sendJson(s, 200, F("{\"ok\":true}"));
}

static void handleLcdAlertDismiss(WebServer &s)
{
  if (!hcukAuth(s)) return;
  if (!hcukSameOrigin(s)) { sendJson(s, 403, F("{\"ok\":false,\"message\":\"Forbidden\"}")); return; }
  hcukDismissLcdAlert();
  sendJson(s, 200, F("{\"ok\":true}"));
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
  server.on("/api/swarm-mdns", HTTP_GET, [&server]() { handleSwarmMdns(server); });
  server.on("/api/lcd-alert-preview", HTTP_POST, [&server]() { handleLcdAlertPreview(server); });
  server.on("/api/lcd-alert-dismiss", HTTP_POST, [&server]() { handleLcdAlertDismiss(server); });
  server.on("/api/presets", HTTP_GET, [&server]() { handlePresetsGet(server); });
  server.on("/api/presets", HTTP_POST, [&server]() { handlePresetsPost(server); });
  server.on("/api/logo", HTTP_GET, [&server]() { handleLogoInfo(server); });
  server.on("/api/logo/header", HTTP_GET, [&server]() { handleLogoGet(server); });
  server.on("/api/logo/header", HTTP_POST, [&server]() { handleLogoUploadDone(server); }, [&server]() { handleLogoUpload(server); });
  server.on("/api/logo/header/reset", HTTP_POST, [&server]() { handleLogoReset(server); });
  server.on("/api/logo/header/hide", HTTP_POST, [&server]() { handleLogoHide(server); });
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
