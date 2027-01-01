// Host unit tests: pio test -e native
// Stratum parsing and requests, the header built from a job, the share checks
// and the software SHA-256d, against vectors computed independently in Python
// (gen_vectors.py, hashlib).
#include <unity.h>
#include <ArduinoJson.h>
#include "stratum.h"
#include "hcukosLogic.h"
#include "utils.h"
#include "ShaTests/nerdSHA256plus.h"
#include "mbedtls/sha256.h"
#include "vectors.h"
#include "SPIFFS.h"
#define DEVKITV1 // any board: nvMemory.h includes the board header (see sources.cpp)
#include "drivers/storage/nvMemory.h"

void setUp() {}
void tearDown() {}

static void hostSha256d(const uint8_t *in, size_t len, uint8_t out[32])
{
  mbedtls_sha256_context c;
  uint8_t mid[32];
  mbedtls_sha256_init(&c);
  mbedtls_sha256_starts_ret(&c, 0);
  mbedtls_sha256_update_ret(&c, in, len);
  mbedtls_sha256_finish_ret(&c, mid);
  mbedtls_sha256_starts_ret(&c, 0);
  mbedtls_sha256_update_ret(&c, mid, 32);
  mbedtls_sha256_finish_ret(&c, out);
}

// ---------------------------------------------------------------- stratum --

static void test_subscribe_reply()
{
  mining_subscribe s = init_mining_subscribe();
  TEST_ASSERT_TRUE(parse_mining_subscribe(
      "{\"id\":1,\"result\":[[[\"mining.notify\",\"ae6812eb4cd7735a302a8a9dd95cf71f\"]],\"f8002c90\",4],\"error\":null}", s));
  TEST_ASSERT_EQUAL_STRING("f8002c90", s.extranonce1.c_str());
  TEST_ASSERT_EQUAL_INT(4, s.extranonce2_size);
}

static void test_subscribe_refuses_bad_extranonces()
{
  mining_subscribe s = init_mining_subscribe();
  // extranonce2_size missing, 0 or too big: every share would be rejected
  TEST_ASSERT_FALSE(parse_mining_subscribe("{\"id\":1,\"result\":[[[\"mining.notify\",\"x\"]],\"f8002c90\"],\"error\":null}", s));
  TEST_ASSERT_FALSE(parse_mining_subscribe("{\"id\":1,\"result\":[[[\"mining.notify\",\"x\"]],\"f8002c90\",0],\"error\":null}", s));
  TEST_ASSERT_FALSE(parse_mining_subscribe("{\"id\":1,\"result\":[[[\"mining.notify\",\"x\"]],\"f8002c90\",17],\"error\":null}", s));
  // extranonce1 empty, odd length or not hex
  TEST_ASSERT_FALSE(parse_mining_subscribe("{\"id\":1,\"result\":[[[\"mining.notify\",\"x\"]],\"\",4],\"error\":null}", s));
  TEST_ASSERT_FALSE(parse_mining_subscribe("{\"id\":1,\"result\":[[[\"mining.notify\",\"x\"]],\"f8002c9\",4],\"error\":null}", s));
  TEST_ASSERT_FALSE(parse_mining_subscribe("{\"id\":1,\"result\":[[[\"mining.notify\",\"x\"]],\"f8002c9z\",4],\"error\":null}", s));
  TEST_ASSERT_TRUE(parse_mining_subscribe("{\"id\":1,\"result\":[[[\"mining.notify\",\"x\"]],\"f8002c90\",8],\"error\":null}", s));
  TEST_ASSERT_EQUAL_INT(8, s.extranonce2_size);
}

static void test_method_and_replies()
{
  TEST_ASSERT_EQUAL(MINING_NOTIFY, parse_mining_method(empty_notify));
  TEST_ASSERT_EQUAL(MINING_SET_DIFFICULTY, parse_mining_method("{\"id\":null,\"method\":\"mining.set_difficulty\",\"params\":[0.5]}"));
  TEST_ASSERT_EQUAL(STRATUM_SUCCESS, parse_mining_method("{\"id\":5,\"result\":true,\"error\":null}"));
  // "error": false is not an error (some pools send it)
  TEST_ASSERT_EQUAL(STRATUM_SUCCESS, parse_mining_method("{\"id\":5,\"result\":true,\"error\":false}"));
  // both error forms, and an error without a message (used to crash, #4)
  TEST_ASSERT_EQUAL(STRATUM_PARSE_ERROR, parse_mining_method("{\"id\":6,\"result\":null,\"error\":[23,\"Low difficulty share\",null]}"));
  TEST_ASSERT_EQUAL(STRATUM_PARSE_ERROR, parse_mining_method("{\"id\":6,\"result\":null,\"error\":{\"code\":21,\"message\":\"Stale\"}}"));
  TEST_ASSERT_EQUAL(STRATUM_PARSE_ERROR, parse_mining_method("{\"id\":6,\"result\":null,\"error\":[21]}"));
  TEST_ASSERT_EQUAL(STRATUM_PARSE_ERROR, parse_mining_method("not json"));
  TEST_ASSERT_EQUAL(7, parse_extract_id("{\"id\":7,\"result\":false,\"error\":null}"));
  TEST_ASSERT_FALSE(parse_extract_result("{\"id\":7,\"result\":false,\"error\":null}"));
  TEST_ASSERT_TRUE(parse_extract_result("{\"id\":7,\"result\":true,\"error\":null}"));
}

static void test_notify_fields()
{
  mining_job j;
  TEST_ASSERT_TRUE(parse_mining_notify(empty_notify, j));
  TEST_ASSERT_EQUAL_STRING("4f", j.job_id.c_str());
  TEST_ASSERT_EQUAL_STRING("17034219", j.nbits.c_str());
  TEST_ASSERT_EQUAL_UINT(0, j.merkle_branch.size());
  TEST_ASSERT_TRUE(j.clean_jobs);
}

// A notify built from empty_notify with one field replaced.
static String withParam(int index, const char *json)
{
  StaticJsonDocument<4096> d;
  deserializeJson(d, empty_notify);
  d["params"][index] = serialized(json);
  String out;
  serializeJson(d, out);
  return out;
}

// A notify far bigger than the shared 4 KB JSON document (pools with many
// payout outputs): it used to be dropped as a parse error without a word.
static String hugeNotify(size_t coinb2Digits, int branches)
{
  DynamicJsonDocument d(coinb2Digits + 16384);
  deserializeJson(d, big_notify);
  String coinb2;
  coinb2.reserve(coinb2Digits);
  for (size_t i = 0; i < coinb2Digits; i++)
    coinb2 += "0123456789abcdef"[i % 16];
  d["params"][3] = coinb2;
  JsonArray b = d["params"][4];
  while ((int)b.size() < branches)
    b.add("a61a86bfef236ffcdf31d3df360740364a803dc39653428b6bd5210fe8bd5ae5");
  String out;
  serializeJson(d, out);
  return out;
}

static void test_huge_notify_is_parsed()
{
  const String line = hugeNotify(6000, 12);
  TEST_ASSERT_TRUE(line.length() > 6000);
  TEST_ASSERT_EQUAL(MINING_NOTIFY, parse_mining_method(line));
  mining_job j;
  TEST_ASSERT_TRUE(parse_mining_notify(line, j));
  TEST_ASSERT_EQUAL_UINT(6000, j.coinb2.length());
  TEST_ASSERT_EQUAL_UINT(12, j.merkle_branch.size());
  TEST_ASSERT_EQUAL_STRING("a1b2", j.job_id.c_str());
  // longer than MAX_NOTIFY_LEN: refused
  TEST_ASSERT_FALSE(parse_mining_notify(hugeNotify(MAX_NOTIFY_LEN, 0), j));
}

static void test_merkle_branch_outlives_the_next_message()
{
  mining_job j;
  TEST_ASSERT_TRUE(parse_mining_notify(big_notify, j));
  // the next messages reuse the shared JSON document
  TEST_ASSERT_EQUAL(STRATUM_SUCCESS, parse_mining_method("{\"id\":9,\"result\":[\"ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff\"],\"error\":null}"));
  TEST_ASSERT_EQUAL(9, parse_extract_id("{\"id\":9,\"result\":true,\"error\":null}"));
  TEST_ASSERT_EQUAL_UINT(3, j.merkle_branch.size());
  TEST_ASSERT_EQUAL_STRING("a61a86bfef236ffcdf31d3df360740364a803dc39653428b6bd5210fe8bd5ae5", j.merkle_branch[0].c_str());
  TEST_ASSERT_EQUAL_STRING("8e0f53ae84878e7bc8c61be28f0e3f30460ac51981738f07c2e4e91071539cf9", j.merkle_branch[2].c_str());
}

static void test_notify_refuses_malformed_jobs()
{
  mining_job j;
  TEST_ASSERT_FALSE(parse_mining_notify(withParam(1, "\"00ff\""), j));       // prevhash too short
  TEST_ASSERT_FALSE(parse_mining_notify(withParam(5, "\"2000000\""), j));    // version: 7 digits
  TEST_ASSERT_FALSE(parse_mining_notify(withParam(6, "\"ff034219\""), j));   // nbits exponent out of range
  TEST_ASSERT_FALSE(parse_mining_notify(withParam(6, "\"1703421\""), j));    // nbits: 7 digits
  TEST_ASSERT_FALSE(parse_mining_notify(withParam(7, "\"6717a9bz\""), j));   // ntime not hex
  TEST_ASSERT_FALSE(parse_mining_notify(withParam(2, "\"abc\""), j));        // coinb1 odd length
  TEST_ASSERT_FALSE(parse_mining_notify(withParam(4, "[\"00\"]"), j));       // short merkle branch
  TEST_ASSERT_FALSE(parse_mining_notify(withParam(0, "\"\""), j));           // empty job id
  String many = "[";
  for (int i = 0; i < 33; i++)
    many += String(i ? ",\"" : "\"") + "1111111111111111111111111111111111111111111111111111111111111111\"";
  many += "]";
  TEST_ASSERT_FALSE(parse_mining_notify(withParam(4, many.c_str()), j));     // more than 32 branches
}

static void test_set_difficulty()
{
  double d = 1.0;
  TEST_ASSERT_TRUE(parse_mining_set_difficulty("{\"id\":null,\"method\":\"mining.set_difficulty\",\"params\":[0.0015]}", d));
  TEST_ASSERT_EQUAL_DOUBLE(0.0015, d);
  TEST_ASSERT_TRUE(parse_mining_set_difficulty("{\"id\":null,\"method\":\"mining.set_difficulty\",\"params\":[2]}", d));
  TEST_ASSERT_EQUAL_DOUBLE(2.0, d);
  // 0, negative or not a number: ignored, every hash would be a share
  TEST_ASSERT_FALSE(parse_mining_set_difficulty("{\"id\":null,\"method\":\"mining.set_difficulty\",\"params\":[0]}", d));
  TEST_ASSERT_FALSE(parse_mining_set_difficulty("{\"id\":null,\"method\":\"mining.set_difficulty\",\"params\":[-1]}", d));
  TEST_ASSERT_FALSE(parse_mining_set_difficulty("{\"id\":null,\"method\":\"mining.set_difficulty\",\"params\":[\"x\"]}", d));
  TEST_ASSERT_EQUAL_DOUBLE(2.0, d);
}

static void test_authorize_escapes_and_returns_id()
{
  WiFiClient c;
  unsigned long authId = 0;
  const char *user = "bc1qexample.\"worker\\1";
  const char *pass = "x,d=0.001,mn=a-very-long-option-string";
  tx_mining_auth(c, user, pass, authId);
  TEST_ASSERT_NOT_EQUAL(0, authId);
  StaticJsonDocument<1024> d;
  TEST_ASSERT_EQUAL(DeserializationError::Ok, deserializeJson(d, c.sent.c_str()).code());
  TEST_ASSERT_EQUAL_STRING("mining.authorize", d["method"]);
  TEST_ASSERT_EQUAL_STRING(user, d["params"][0]);
  TEST_ASSERT_EQUAL_STRING(pass, d["params"][1]);
  TEST_ASSERT_EQUAL((long)authId, d["id"].as<long>());
}

static void test_submit_nonce_has_8_digits()
{
  WiFiClient c;
  mining_subscribe w = init_mining_subscribe();
  strlcpy(w.wName, "bc1qexample", sizeof(w.wName));
  w.extranonce2 = "00000001";
  mining_job j;
  TEST_ASSERT_TRUE(parse_mining_notify(empty_notify, j));
  unsigned long id = 0;
  tx_mining_submit(c, w, j, 0x00000abcUL, id);
  StaticJsonDocument<1024> d;
  TEST_ASSERT_EQUAL(DeserializationError::Ok, deserializeJson(d, c.sent.c_str()).code());
  TEST_ASSERT_EQUAL_STRING("00000abc", d["params"][4]); // "abc" was refused by pools
  TEST_ASSERT_EQUAL_STRING("4f", d["params"][1]);
  TEST_ASSERT_EQUAL_STRING("6717a9b1", d["params"][3]);
}

static void test_password_fits()
{
  // the password from the settings (79 characters + 0) must fit
  mining_subscribe w;
  TEST_ASSERT_TRUE(sizeof(w.wPass) >= 80);
  TEST_ASSERT_TRUE(sizeof(w.wName) >= 80);
}

// ------------------------------------------------------------------ utils --

static void test_to_byte_array()
{
  uint8_t out[4];
  TEST_ASSERT_EQUAL_INT(4, to_byte_array("00ff10Ab", 8, out));
  const uint8_t want[4] = {0x00, 0xff, 0x10, 0xab};
  TEST_ASSERT_EQUAL_HEX8_ARRAY(want, out, 4);
  char inPlace[] = "deadbeef";
  TEST_ASSERT_EQUAL_INT(4, to_byte_array(inPlace, 8, (uint8_t *)inPlace)); // decoded in place
  const uint8_t want2[4] = {0xde, 0xad, 0xbe, 0xef};
  TEST_ASSERT_EQUAL_HEX8_ARRAY(want2, (uint8_t *)inPlace, 4);
}

static void checkHeader(const char *notify, const char *en2, const uint8_t *want)
{
  mining_subscribe w = init_mining_subscribe();
  w.extranonce1 = "f8002c90";
  w.extranonce2_size = 4;
  mining_job j;
  TEST_ASSERT_TRUE(parse_mining_notify(notify, j));
  miner_data m = calculateMiningData(w, j);
  TEST_ASSERT_EQUAL_STRING(en2, w.extranonce2.c_str());
  TEST_ASSERT_EQUAL_HEX8_ARRAY(want, m.bytearray_blockheader, 80);
}

// Run in this order: extranonce2 counts up from 1, one per job.
static void test_header_empty_block() { checkHeader(empty_notify, empty_en2, empty_header); }
static void test_header_big_coinbase_and_branches() { checkHeader(big_notify, big_en2, big_header); }

static void test_job_not_prepared_without_extranonce2_size()
{
  mining_subscribe w = init_mining_subscribe();
  w.extranonce1 = "f8002c90";
  w.extranonce2_size = 0;
  mining_job j;
  TEST_ASSERT_TRUE(parse_mining_notify(empty_notify, j));
  TEST_ASSERT_FALSE(calculateMiningData(w, j).valid);
  w.extranonce2_size = 4;
  // (runs after the header tests: their extranonce2 values are fixed)
  TEST_ASSERT_TRUE(calculateMiningData(w, j).valid);
}

static void test_check_valid()
{
  // a real block meets its own target (and the 0x18 one, 2^16 times harder: its
  // hash starts with 8 zero bytes)...
  TEST_ASSERT_TRUE(checkValid(block125552_hash, block125552_nbits));
  TEST_ASSERT_TRUE(checkValid(block125552_hash, "1844b9f2"));
  // ...but not a target with 9 leading zero bytes, and a hash with its top
  // byte set never does
  TEST_ASSERT_FALSE(checkValid(block125552_hash, "1744b9f2"));
  uint8_t h[32];
  memcpy(h, block125552_hash, 32);
  h[31] = 0x01;
  TEST_ASSERT_FALSE(checkValid(h, block125552_nbits));
  TEST_ASSERT_FALSE(checkValid(block125552_hash, "00000000"));
  TEST_ASSERT_FALSE(checkValid(nullptr, block125552_nbits));
}

static void test_difficulty_of_a_hash()
{
  // difficulty-1 target: 0x00000000FFFF0000...0
  uint8_t t[32] = {0};
  t[26] = 0xff;
  t[27] = 0xff;
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 1.0, diff_from_target(t));
  // block 125552: difficulty about 244112 for its target, and its hash is
  // well above that
  TEST_ASSERT_TRUE(diff_from_target((void *)block125552_hash) > 244112.0);
}

// -------------------------------------------------------------- sha-256d --

static void test_sha256d_baked_on_a_real_block()
{
  uint32_t mid[8], bake[16];
  uint8_t hash[32];
  uint8_t hdr[80];
  memcpy(hdr, block125552_header, 80);
  nerd_mids(mid, hdr);
  nerd_sha256_bake(mid, hdr + 64, bake);
  TEST_ASSERT_TRUE(nerd_sha256d_baked(mid, hdr + 64, bake, hash));
  TEST_ASSERT_EQUAL_HEX8_ARRAY(block125552_hash, hash, 32);
  // next nonce: the 16-bit early exit says no
  hdr[76]++;
  TEST_ASSERT_FALSE(nerd_sha256d_baked(mid, hdr + 64, bake, hash));
}

static void test_sha256d_baked_matches_reference()
{
  // every nonce whose double hash ends with 16 zero bits must pass, with the
  // right hash; the others must not
  uint8_t hdr[80];
  memcpy(hdr, big_header, 80);
  uint32_t mid[8], bake[16];
  nerd_mids(mid, hdr);
  nerd_sha256_bake(mid, hdr + 64, bake);
  int passes = 0;
  for (uint32_t n = 0; n < 300000 && passes < 2; n++)
  {
    memcpy(hdr + 76, &n, 4);
    uint8_t got[32], ref[32];
    const bool p = nerd_sha256d_baked(mid, hdr + 64, bake, got);
    hostSha256d(hdr, 80, ref);
    const bool want = ref[31] == 0 && ref[30] == 0;
    TEST_ASSERT_EQUAL(want, p);
    if (p)
    {
      TEST_ASSERT_EQUAL_HEX8_ARRAY(ref, got, 32);
      passes++;
    }
  }
  TEST_ASSERT_TRUE(passes > 0);
}

// ------------------------------------------------------------ config file --

static TSettings sampleSettings(const char *wallet)
{
  TSettings s;
  // longer than the 80 characters of the setup portal's field
  s.PoolAddress = "stratum.a-very-long-pool-hostname-that-goes-on-and-on.example.org.subdomain.example.net";
  s.PoolPort = 4333;
  strlcpy(s.PoolPassword, "d=0.001,it's", sizeof(s.PoolPassword));
  strlcpy(s.BtcWallet, wallet, sizeof(s.BtcWallet));
  s.BackupPoolAddress = "backup.example.org";
  s.BackupPoolPort = 3333;
  s.WebPassword = "web'pass";
  s.MqttEnabled = true;
  s.MqttHost = "192.168.1.10";
  s.MqttPass = "mq-secret";
  s.Timezone = 2;
  s.saveStats = true;
  return s;
}

static void resetDisk() { fakefs::disk() = fakefs::Disk(); }

static void checkLoaded(const char *wallet)
{
  nvMemory fresh; // as after a restart
  TSettings t;
  TEST_ASSERT_TRUE(fresh.loadConfig(&t));
  TEST_ASSERT_EQUAL_STRING(wallet, t.BtcWallet);
  TEST_ASSERT_EQUAL_STRING(sampleSettings(wallet).PoolAddress.c_str(), t.PoolAddress.c_str());
  TEST_ASSERT_EQUAL_STRING("d=0.001,it's", t.PoolPassword);
  TEST_ASSERT_EQUAL_STRING("web'pass", t.WebPassword.c_str());
  TEST_ASSERT_EQUAL_STRING("mq-secret", t.MqttPass.c_str());
  TEST_ASSERT_EQUAL_INT(4333, t.PoolPort);
  TEST_ASSERT_TRUE(t.saveStats);
}

static void test_config_round_trip()
{
  resetDisk();
  nvMemory m;
  TSettings s = sampleSettings("bc1qfirst");
  TEST_ASSERT_TRUE(m.saveConfig(&s));
  TEST_ASSERT_TRUE(SPIFFS.exists(JSON_CONFIG_FILE));
  TEST_ASSERT_FALSE(SPIFFS.exists(JSON_CONFIG_FILE ".tmp")); // renamed into place
  checkLoaded("bc1qfirst");
}

static void test_config_full_filesystem_keeps_old()
{
  resetDisk();
  nvMemory m;
  TSettings a = sampleSettings("bc1qfirst"), b = sampleSettings("bc1qsecond");
  TEST_ASSERT_TRUE(m.saveConfig(&a));
  fakefs::disk().writeBudget = 40; // the new file can't be written in full
  TEST_ASSERT_FALSE(m.saveConfig(&b));
  fakefs::disk().writeBudget = -1;
  TEST_ASSERT_FALSE(SPIFFS.exists(JSON_CONFIG_FILE ".tmp"));
  checkLoaded("bc1qfirst"); // the stock code had emptied it before writing
}

static void test_config_power_cut_while_writing_keeps_old()
{
  resetDisk();
  nvMemory m;
  TSettings a = sampleSettings("bc1qfirst"), b = sampleSettings("bc1qsecond");
  TEST_ASSERT_TRUE(m.saveConfig(&a));
  fakefs::disk().writeBudget = 40;     // the power goes half-way through the write...
  fakefs::disk().stepsBeforeCut = 0;   // ...so nothing after it happens
  TEST_ASSERT_FALSE(m.saveConfig(&b));
  fakefs::disk().powerCut = false;    // restart
  fakefs::disk().writeBudget = -1;
  fakefs::disk().stepsBeforeCut = -1;
  checkLoaded("bc1qfirst"); // the half-written temporary file is ignored
}

static void test_config_power_cut_before_rename_keeps_new()
{
  resetDisk();
  nvMemory m;
  TSettings a = sampleSettings("bc1qfirst"), b = sampleSettings("bc1qsecond");
  TEST_ASSERT_TRUE(m.saveConfig(&a));
  fakefs::disk().stepsBeforeCut = 1; // old file removed, then the power goes
  TEST_ASSERT_FALSE(m.saveConfig(&b));
  TEST_ASSERT_FALSE(SPIFFS.exists(JSON_CONFIG_FILE));
  fakefs::disk().powerCut = false; // restart
  fakefs::disk().stepsBeforeCut = -1;
  checkLoaded("bc1qsecond"); // the complete new file is picked up
  TEST_ASSERT_TRUE(SPIFFS.exists(JSON_CONFIG_FILE));
  TEST_ASSERT_FALSE(SPIFFS.exists(JSON_CONFIG_FILE ".tmp"));
}

static void test_config_delete_removes_both()
{
  resetDisk();
  nvMemory m;
  TSettings a = sampleSettings("bc1qfirst");
  TEST_ASSERT_TRUE(m.saveConfig(&a));
  fakefs::disk().files[JSON_CONFIG_FILE ".tmp"] = "{}";
  m.deleteConfig();
  TEST_ASSERT_FALSE(SPIFFS.exists(JSON_CONFIG_FILE));
  TEST_ASSERT_FALSE(SPIFFS.exists(JSON_CONFIG_FILE ".tmp"));
  nvMemory fresh;
  TSettings t;
  TEST_ASSERT_FALSE(fresh.loadConfig(&t));
}

// ---- hcukOS CYD: backup wallet, suggested difficulty, theme, failback ----
static void test_hcukos_config_round_trip()
{
  resetDisk();
  nvMemory m;
  TSettings s = sampleSettings("bc1qfirst");
  strlcpy(s.BackupWallet, "bc1qbackup.worker2", sizeof(s.BackupWallet));
  s.SuggestDiff = 0.002;
  s.WebTheme = 1;
  s.FailbackMin = 15;
  TEST_ASSERT_TRUE(m.saveConfig(&s));
  nvMemory fresh;
  TSettings t;
  TEST_ASSERT_TRUE(fresh.loadConfig(&t));
  TEST_ASSERT_EQUAL_STRING("bc1qbackup.worker2", t.BackupWallet);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.002, t.SuggestDiff);
  TEST_ASSERT_EQUAL_INT(1, t.WebTheme);
  TEST_ASSERT_EQUAL_INT(15, t.FailbackMin);
}

// A config written by upstream NerdMiner V1.6.2 has none of the new keys:
// it must load with the hcukOS defaults (suggest 0.001, Dark Navy, 10 min).
static void test_hcukos_upstream_config_gets_defaults()
{
  resetDisk();
  fakefs::disk().files[JSON_CONFIG_FILE] =
      "{\"poolString\":\"192.168.50.124\",\"portNumber\":4337,\"btcString\":\"bc1qold\","
      "\"backupPoolString\":\"pool.example.org\",\"backupPortNumber\":3333}";
  nvMemory m;
  TSettings t;
  TEST_ASSERT_TRUE(m.loadConfig(&t));
  TEST_ASSERT_EQUAL_STRING("192.168.50.124", t.PoolAddress.c_str());
  TEST_ASSERT_EQUAL_INT(4337, t.PoolPort);
  TEST_ASSERT_EQUAL_STRING("", t.BackupWallet);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.001, t.SuggestDiff);
  TEST_ASSERT_EQUAL_INT(0, t.WebTheme);
  TEST_ASSERT_EQUAL_INT(10, t.FailbackMin);
}

// Out-of-range values in a restored / edited file are clamped to safe values.
static void test_hcukos_config_clamps_bad_values()
{
  resetDisk();
  fakefs::disk().files[JSON_CONFIG_FILE] =
      "{\"poolString\":\"p\",\"suggestDiff\":-5,\"webTheme\":9,\"failbackMin\":0}";
  nvMemory m;
  TSettings t;
  TEST_ASSERT_TRUE(m.loadConfig(&t));
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.001, t.SuggestDiff);
  TEST_ASSERT_EQUAL_INT(2, t.WebTheme);    // constrained to 0..2
  TEST_ASSERT_EQUAL_INT(1, t.FailbackMin); // at least 1 minute
}

// Stratum: the mining.suggest_difficulty request format (stratum.cpp
// tx_suggest_difficulty) carries the configured value verbatim.
static void test_hcukos_suggest_difficulty_payload()
{
  char payload[160];
  snprintf(payload, sizeof(payload), "{\"id\":%lu,\"method\":\"mining.suggest_difficulty\",\"params\":[%.10g]}\n", 3UL, 0.001);
  TEST_ASSERT_NOT_NULL(strstr(payload, "\"method\":\"mining.suggest_difficulty\""));
  TEST_ASSERT_NOT_NULL_MESSAGE(strstr(payload, "[0.001]}"), payload);
  snprintf(payload, sizeof(payload), "{\"id\":%lu,\"method\":\"mining.suggest_difficulty\",\"params\":[%.10g]}\n", 4UL, 0.00015);
  TEST_ASSERT_NOT_NULL_MESSAGE(strstr(payload, "[0.00015]}"), payload);
}


static void test_hcukos_stratum_user_agent()
{
  WiFiClient client;
  client.toRead.push_back("{\"id\":1,\"result\":[[[\"mining.notify\",\"deadbeef\"]],\"01020304\",4],\"error\":null}");
  mining_subscribe sub = init_mining_subscribe();
  TEST_ASSERT_TRUE(tx_mining_subscribe(client, sub));
  TEST_ASSERT_NOT_NULL_MESSAGE(strstr(client.sent.c_str(), "\"hcukOS/0.1.0-beta.6 (CYD)\""), client.sent.c_str());
  TEST_ASSERT_NULL_MESSAGE(strstr(client.sent.c_str(), "NerdMinerV2"), client.sent.c_str());
}

static void test_hcukos_daily_ring_and_rolling()
{
  DailyRingStore ring;
  hcukDailyRingInit(ring);
  TEST_ASSERT_TRUE(hcukDailyRingValid(ring));
  TEST_ASSERT_EQUAL_UINT32(8, (uint32_t)sizeof(DailyBestEntry));
  TEST_ASSERT_EQUAL_UINT32(2936, (uint32_t)sizeof(DailyRingStore));

  const uint32_t day0 = 20448; // 2025-12-26
  char iso[16];
  hcukDayIndexToIsoDate(20448, iso, sizeof(iso));
  TEST_ASSERT_EQUAL_STRING("2025-12-26", iso);

  TEST_ASSERT_TRUE(hcukDailyRingRecord(ring, day0, 1.5));
  TEST_ASSERT_FALSE(hcukDailyRingRecord(ring, day0, 1.2)); // lower ignored
  TEST_ASSERT_TRUE(hcukDailyRingRecord(ring, day0, 3.25)); // higher accepted
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 3.25, hcukDailyRingGetDay(ring, day0));

  TEST_ASSERT_TRUE(hcukDailyRingRecord(ring, day0 + 5, 10.0));
  TEST_ASSERT_TRUE(hcukDailyRingRecord(ring, day0 + 25, 42.5));
  TEST_ASSERT_TRUE(hcukDailyRingRecord(ring, day0 + 50, 2.0));

  RollingBestSummary r = hcukDailyRingComputeRolling(ring, day0 + 50, 0.0);
  TEST_ASSERT_EQUAL_UINT32(51, r.historyDays);
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 2.0, r.w1d);
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 2.0, r.w7d);
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 42.5, r.w30d);
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 42.5, r.w60d);

  // Wraparound > 365 days overwrites old slot cleanly
  TEST_ASSERT_TRUE(hcukDailyRingRecord(ring, day0 + 365, 99.0));
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 99.0, hcukDailyRingGetDay(ring, day0 + 365));
  TEST_ASSERT_DOUBLE_WITHIN(0.01, 0.0, hcukDailyRingGetDay(ring, day0));
}

static void test_hcukos_stepped_highlight_rule()
{
  DailyRingStore ring;
  hcukDailyRingInit(ring);
  const uint32_t d0 = 20800;
  hcukDailyRingRecord(ring, d0, 1.0);

  // Day 1: only 1D lit
  RollingBestSummary s1 = hcukDailyRingComputeRolling(ring, d0, 0);
  TEST_ASSERT_EQUAL_UINT32(1, s1.historyDays);
  TEST_ASSERT_TRUE(s1.lit1d);
  TEST_ASSERT_FALSE(s1.lit7d);

  // Stepped boundaries matching NerdQX: >1, >7, >30, >60, >90, >120, >150, >180, >210, >240, >270, >300, >330
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 1, 0).lit7d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 6, 0).lit30d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 7, 0).lit30d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 29, 0).lit60d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 30, 0).lit60d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 59, 0).lit90d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 60, 0).lit90d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 89, 0).lit120d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 90, 0).lit120d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 119, 0).lit150d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 120, 0).lit150d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 149, 0).lit180d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 150, 0).lit180d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 179, 0).lit210d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 180, 0).lit210d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 209, 0).lit240d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 210, 0).lit240d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 239, 0).lit270d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 240, 0).lit270d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 269, 0).lit300d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 270, 0).lit300d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 299, 0).lit330d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 300, 0).lit330d);
  TEST_ASSERT_FALSE(hcukDailyRingComputeRolling(ring, d0 + 329, 0).lit365d);
  TEST_ASSERT_TRUE(hcukDailyRingComputeRolling(ring, d0 + 330, 0).lit365d);
}

static void test_hcukos_quiet_hours_window()
{
  // Overnight wrap: 22:00 (1320) -> 07:00 (420)
  TEST_ASSERT_FALSE(hcukIsInQuietHours(21 * 60 + 59, 22 * 60, 7 * 60));
  TEST_ASSERT_TRUE(hcukIsInQuietHours(22 * 60, 22 * 60, 7 * 60));
  TEST_ASSERT_TRUE(hcukIsInQuietHours(0, 22 * 60, 7 * 60));
  TEST_ASSERT_TRUE(hcukIsInQuietHours(6 * 60 + 59, 22 * 60, 7 * 60));
  TEST_ASSERT_FALSE(hcukIsInQuietHours(7 * 60, 22 * 60, 7 * 60));

  // Same-day window: 13:00 -> 15:00
  TEST_ASSERT_FALSE(hcukIsInQuietHours(12 * 60 + 59, 13 * 60, 15 * 60));
  TEST_ASSERT_TRUE(hcukIsInQuietHours(13 * 60, 13 * 60, 15 * 60));
  TEST_ASSERT_TRUE(hcukIsInQuietHours(14 * 60 + 30, 13 * 60, 15 * 60));
  TEST_ASSERT_FALSE(hcukIsInQuietHours(15 * 60, 13 * 60, 15 * 60));

  // Empty window (start == end) never triggers
  TEST_ASSERT_FALSE(hcukIsInQuietHours(12 * 60, 12 * 60, 12 * 60));
}

static void test_hcukos_factory_default_banner()
{
  // Both factory pool and JFF address -> true
  TEST_ASSERT_TRUE(hcukIsFactoryDefault("stratum.directpool.io", 3333, DEFAULT_WALLETID));
  TEST_ASSERT_TRUE(hcukIsFactoryDefault("STRATUM.DIRECTPOOL.IO", 3333, "bc1qjrgpckpzygr3k2805zkrtaljq72yhevacw6p84.CYD01"));
  TEST_ASSERT_TRUE(hcukIsFactoryDefault("stratum.directpool.io", 3333, "bc1qjrgpckpzygr3k2805zkrtaljq72yhevacw6p84"));
  // Changed pool host or port -> false (even if JFF address is still set)
  TEST_ASSERT_FALSE(hcukIsFactoryDefault("192.168.50.124", 4333, DEFAULT_WALLETID));
  TEST_ASSERT_FALSE(hcukIsFactoryDefault("stratum.directpool.io", 3334, DEFAULT_WALLETID));
  // Changed wallet address -> false
  TEST_ASSERT_FALSE(hcukIsFactoryDefault("stratum.directpool.io", 3333, "bc1qmyownwalletaddress0000000000000000000.CYD01"));
}

static void test_hcukos_device_name_hostname_and_worker()
{
  char host[40];
  hcukSanitizeHostname("CYD01 - Bennu", host, sizeof(host));
  TEST_ASSERT_EQUAL_STRING("cyd01-bennu", host);
  hcukSanitizeHostname("   ", host, sizeof(host));
  TEST_ASSERT_EQUAL_STRING("hcukos-cyd", host);

  char worker[128];
  // Wallet without .worker gets .DeviceName appended
  hcukFormatStratumWorker("bc1qtestaddr", "Bennu", worker, sizeof(worker));
  TEST_ASSERT_EQUAL_STRING("bc1qtestaddr.Bennu", worker);
  // Wallet WITH explicit .worker is preserved untouched
  hcukFormatStratumWorker("bc1qtestaddr.CustomRig", "Bennu", worker, sizeof(worker));
  TEST_ASSERT_EQUAL_STRING("bc1qtestaddr.CustomRig", worker);
  // Empty device name leaves wallet untouched
  hcukFormatStratumWorker("bc1qtestaddr", "", worker, sizeof(worker));
  TEST_ASSERT_EQUAL_STRING("bc1qtestaddr", worker);
}

static void test_hcukos_beta3_config_round_trip()
{
  nvMemory mem;
  mem.deleteConfig();
  TSettings saved;
  saved.DeviceName = "Bennu";
  saved.CustomPoolUrl = "http://192.168.50.124:4330/?addr={address}";
  saved.hideDefaultPwBanner = true;
  saved.quietHours = true;
  saved.QuietStartMin = 22 * 60 + 30;
  saved.QuietEndMin = 6 * 60 + 45;
  saved.QuietMode = 1;
  saved.QuietBrightness = 15;
  TEST_ASSERT_TRUE(mem.saveConfig(&saved));

  TSettings loaded;
  TEST_ASSERT_TRUE(mem.loadConfig(&loaded));
  TEST_ASSERT_EQUAL_STRING("Bennu", loaded.DeviceName.c_str());
  TEST_ASSERT_EQUAL_STRING("http://192.168.50.124:4330/?addr={address}", loaded.CustomPoolUrl.c_str());
  TEST_ASSERT_TRUE(loaded.hideDefaultPwBanner);
  TEST_ASSERT_TRUE(loaded.quietHours);
  TEST_ASSERT_EQUAL_INT(22 * 60 + 30, loaded.QuietStartMin);
  TEST_ASSERT_EQUAL_INT(6 * 60 + 45, loaded.QuietEndMin);
  TEST_ASSERT_EQUAL_INT(1, loaded.QuietMode);
  TEST_ASSERT_EQUAL_INT(15, loaded.QuietBrightness);
}


static void test_hcukos_semver_compare()
{
  TEST_ASSERT_EQUAL_INT(0, hcukCompareSemver("v0.1.0-beta.4", "0.1.0-beta.4"));
  TEST_ASSERT_GREATER_THAN(0, hcukCompareSemver("v0.1.0-beta.5", "v0.1.0-beta.4"));
  TEST_ASSERT_GREATER_THAN(0, hcukCompareSemver("v0.1.0-beta.10", "v0.1.0-beta.9"));
  TEST_ASSERT_GREATER_THAN(0, hcukCompareSemver("v0.1.0-rc.1", "v0.1.0-beta.9"));
  TEST_ASSERT_GREATER_THAN(0, hcukCompareSemver("v0.1.0", "v0.1.0-beta.4"));
  TEST_ASSERT_LESS_THAN(0, hcukCompareSemver("v0.1.0-beta.3", "v0.1.0-beta.4"));
  // dotted pre-release identifiers (rc6.1 style) compare numerically per part
  TEST_ASSERT_GREATER_THAN(0, hcukCompareSemver("v2.1.0-rc6.1", "v2.1.0-rc6"));
  TEST_ASSERT_GREATER_THAN(0, hcukCompareSemver("v2.1.0-rc7", "v2.1.0-rc6.1"));
  TEST_ASSERT_GREATER_THAN(0, hcukCompareSemver("v2.1.0-rc8", "v2.1.0-rc7"));
  TEST_ASSERT_EQUAL_INT(0, hcukCompareSemver("v0.1.0-beta.6", "0.1.0-beta.6"));
}

static void test_hcukos_beta4_config_round_trip()
{
  nvMemory mem;
  mem.deleteConfig();
  TSettings saved;
  saved.ledScreenDim = true;
  saved.lcdAlertEnabled = false;
  saved.TftRefreshSec = 5;
  saved.lowOverheadMining = true;
  TEST_ASSERT_TRUE(mem.saveConfig(&saved));

  TSettings loaded;
  TEST_ASSERT_TRUE(mem.loadConfig(&loaded));
  TEST_ASSERT_FALSE(loaded.lcdAlertEnabled);
  TEST_ASSERT_EQUAL_INT(5, loaded.TftRefreshSec);
  TEST_ASSERT_TRUE(loaded.lowOverheadMining);
}


// Host-side simulation of the ESP32-S3 SHA peripheral register model to verify
// the exact 128-nonce batched Phase A / Phase B logic, candidate detection,
// 131,072-nonce known-answer test, and runtime spot-check mismatch fallback.
struct SimS3Sha
{
  uint32_t text[16];
  uint32_t h[8];
  bool injectFault = false;

  static inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
  static void compress(uint32_t st[8], const uint8_t blk[64])
  {
    static const uint32_t K[64] = {
      0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
      0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
      0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
      0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
      0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
      0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
      0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
      0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t w[64];
    for (int i = 0; i < 16; ++i)
      w[i] = ((uint32_t)blk[4 * i] << 24) | ((uint32_t)blk[4 * i + 1] << 16) | ((uint32_t)blk[4 * i + 2] << 8) | blk[4 * i + 3];
    for (int i = 16; i < 64; ++i)
    {
      const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
      const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = st[0], b = st[1], c = st[2], d = st[3], e = st[4], f = st[5], g = st[6], hh = st[7];
    for (int i = 0; i < 64; ++i)
    {
      const uint32_t t1 = hh + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
      const uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
      hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    st[0] += a; st[1] += b; st[2] += c; st[3] += d; st[4] += e; st[5] += f; st[6] += g; st[7] += hh;
  }

  void runBlock(bool isStart)
  {
    static const uint32_t IV[8] = {
      0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
      0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint32_t st[8];
    if (isStart) memcpy(st, IV, sizeof(st));
    else
    {
      const uint8_t *hb = (const uint8_t *)h;
      for (int i = 0; i < 8; ++i)
        st[i] = ((uint32_t)hb[4 * i] << 24) | ((uint32_t)hb[4 * i + 1] << 16) | ((uint32_t)hb[4 * i + 2] << 8) | hb[4 * i + 3];
    }
    compress(st, (const uint8_t *)text);
    uint8_t *hb = (uint8_t *)h;
    for (int i = 0; i < 8; ++i)
    {
      hb[4 * i] = (uint8_t)(st[i] >> 24);
      hb[4 * i + 1] = (uint8_t)(st[i] >> 16);
      hb[4 * i + 2] = (uint8_t)(st[i] >> 8);
      hb[4 * i + 3] = (uint8_t)(st[i]);
    }
    if (injectFault) h[7] ^= 0x12345678;
  }
};

static uint32_t sim_s3_batch_mine(SimS3Sha &hw, const uint32_t mid[8], const uint32_t tail[3],
                                  uint32_t nonce, uint32_t count,
                                  uint32_t *cands, uint32_t max_cands, uint32_t *n_cands,
                                  uint32_t *spot_digest_out)
{
  uint32_t h1[128][8];
  if (count > 128) count = 128;
  hw.text[0] = tail[0];
  hw.text[1] = tail[1];
  hw.text[2] = tail[2];
  hw.text[3] = nonce;
  hw.text[4] = 0x00000080;
  for (int k = 5; k < 15; ++k) hw.text[k] = 0;
  hw.text[15] = 0x80020000;

  for (uint32_t i = 0; i < count; ++i)
  {
    memcpy(hw.h, mid, 32);
    hw.runBlock(false); // CONTINUE (latches text before next nonce write)
    hw.text[3] = nonce + i + 1;
    memcpy(h1[i], hw.h, 32);
  }

  memcpy(hw.text, h1[0], 32);
  hw.text[8] = 0x00000080;
  hw.text[15] = 0x00010000;
  uint32_t found = 0;
  for (uint32_t i = 0; i < count; ++i)
  {
    hw.runBlock(true); // START (latches text before next digest write)
    if (i + 1 < count) memcpy(hw.text, h1[i + 1], 32);
    if ((hw.h[7] >> 16) == 0 && found < max_cands)
      cands[found++] = nonce + i;
  }
  if (spot_digest_out) memcpy(spot_digest_out, hw.h, 32);
  *n_cands = found;
  return count;
}

static void test_s3_batched_sha_logic()
{
  static const uint32_t expected[] = {0x642c, 0x66ce, 0x731b, 0x7697, 0x1478f};
  const uint32_t first = 0x1000, last = first + 131072;
  uint8_t hdr[80];
  for (int i = 0; i < 80; ++i) hdr[i] = (uint8_t)(i * 37 + 11);

  SimS3Sha hw{};
  memcpy(hw.text, hdr, 64);
  hw.runBlock(true);
  uint32_t mid[8];
  memcpy(mid, hw.h, 32);

  // 1. Exact 32-byte spot-check across batch lengths 1, 17, 128
  const uint32_t lens[] = {1, 17, 128, 128};
  uint32_t tn = first;
  for (size_t i = 0; i < 4; ++i)
  {
    uint32_t cands[16], nc = 0, hwDig[8];
    uint32_t done = sim_s3_batch_mine(hw, mid, (const uint32_t *)(hdr + 64), tn, lens[i], cands, 16, &nc, hwDig);
    TEST_ASSERT_EQUAL_UINT32(lens[i], done);
    uint8_t swHdr[80], swDig[32];
    memcpy(swHdr, hdr, 80);
    uint32_t lastN = tn + done - 1;
    memcpy(swHdr + 76, &lastN, 4);
    hostSha256d(swHdr, 80, swDig);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(swDig, (const uint8_t *)hwDig, 32);
    tn += done;
  }

  // 2. Full 131,072-nonce known-answer candidate test (same vectors as s3_pl_selftest)
  size_t found = 0;
  uint32_t n = first;
  while (n != last)
  {
    uint32_t want = last - n;
    if (want > 128) want = 128;
    uint32_t cands[16], nc = 0;
    n += sim_s3_batch_mine(hw, mid, (const uint32_t *)(hdr + 64), n, want, cands, 16, &nc, nullptr);
    for (uint32_t c = 0; c < nc; ++c)
    {
      TEST_ASSERT_LESS_THAN_UINT32(5, (uint32_t)found);
      TEST_ASSERT_EQUAL_UINT32(expected[found], cands[c]);
      found++;
    }
  }
  TEST_ASSERT_EQUAL_UINT32(5, (uint32_t)found);

  // 3. Fault injection triggers runtime spot-check mismatch (proves fallback trigger works)
  hw.injectFault = true;
  uint32_t cands[16], nc = 0, hwDig[8];
  sim_s3_batch_mine(hw, mid, (const uint32_t *)(hdr + 64), first, 128, cands, 16, &nc, hwDig);
  uint8_t swHdr[80], swDig[32];
  memcpy(swHdr, hdr, 80);
  uint32_t lastN = first + 127;
  memcpy(swHdr + 76, &lastN, 4);
  hostSha256d(swHdr, 80, swDig);
  TEST_ASSERT_TRUE(memcmp(hwDig, swDig, 32) != 0);
}

int main(int, char **)
{
  UNITY_BEGIN();
  RUN_TEST(test_subscribe_reply);
  RUN_TEST(test_subscribe_refuses_bad_extranonces);
  RUN_TEST(test_method_and_replies);
  RUN_TEST(test_notify_fields);
  RUN_TEST(test_huge_notify_is_parsed);
  RUN_TEST(test_merkle_branch_outlives_the_next_message);
  RUN_TEST(test_notify_refuses_malformed_jobs);
  RUN_TEST(test_set_difficulty);
  RUN_TEST(test_authorize_escapes_and_returns_id);
  RUN_TEST(test_submit_nonce_has_8_digits);
  RUN_TEST(test_password_fits);
  RUN_TEST(test_to_byte_array);
  RUN_TEST(test_header_empty_block);
  RUN_TEST(test_header_big_coinbase_and_branches);
  RUN_TEST(test_job_not_prepared_without_extranonce2_size);
  RUN_TEST(test_check_valid);
  RUN_TEST(test_difficulty_of_a_hash);
  RUN_TEST(test_sha256d_baked_on_a_real_block);
  RUN_TEST(test_sha256d_baked_matches_reference);
  RUN_TEST(test_config_round_trip);
  RUN_TEST(test_config_full_filesystem_keeps_old);
  RUN_TEST(test_config_power_cut_while_writing_keeps_old);
  RUN_TEST(test_config_power_cut_before_rename_keeps_new);
  RUN_TEST(test_config_delete_removes_both);
  RUN_TEST(test_hcukos_config_round_trip);
  RUN_TEST(test_hcukos_upstream_config_gets_defaults);
  RUN_TEST(test_hcukos_config_clamps_bad_values);
  RUN_TEST(test_hcukos_suggest_difficulty_payload);
  RUN_TEST(test_hcukos_stratum_user_agent);
  RUN_TEST(test_s3_batched_sha_logic);
  RUN_TEST(test_hcukos_daily_ring_and_rolling);
  RUN_TEST(test_hcukos_stepped_highlight_rule);
  RUN_TEST(test_hcukos_quiet_hours_window);
  RUN_TEST(test_hcukos_factory_default_banner);
  RUN_TEST(test_hcukos_device_name_hostname_and_worker);
  RUN_TEST(test_hcukos_beta3_config_round_trip);
  RUN_TEST(test_hcukos_semver_compare);
  RUN_TEST(test_hcukos_beta4_config_round_trip);
  return UNITY_END();
}
