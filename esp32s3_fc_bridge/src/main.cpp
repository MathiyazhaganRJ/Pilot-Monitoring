/**
 * First Officer (Pilot Monitoring) — ESP32-S3 N8R8 / N16R8 Firmware
 *
 * Combines:
 *  1. Full 4-Dial LXNAV + Voice + Crosswind + Outdoor Light Mode HUD (http://192.168.4.1/)
 *  2. High-Speed Wireless FC Log Download & Param Bridge (TCP 5760, UDP 14550, http://192.168.4.1/bridge)
 *
 * Dual MAVLink Input (works automatically with either wiring):
 *  - FC UART1 (GPIO 17 TX -> FC RX, GPIO 18 RX <- FC TX) @ 921600 baud (Log Bridge & Direct FC HUD)
 *  - DevKit USB-UART COM (115200 baud) forwarded from Mission Planner (Ctrl+F -> Mavlink -> COM)
 */

#include <Arduino.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <math.h>

#include "hud_html.h"

// -------- Hardware Pins (Safe for ESP32-S3 N8R8 / N16R8 Octal PSRAM) --------
static constexpr int FC_TX_PIN = 17;
static constexpr int FC_RX_PIN = 18;
static constexpr uint32_t DEFAULT_FC_BAUD = 921600;

// -------- Wi-Fi AP Configuration --------
static const char* AP_SSID = "FirstOfficer-ESP";
static const char* AP_PASS = "12345678";
static constexpr uint16_t MAV_TCP_PORT = 5760;
static constexpr uint16_t MAV_UDP_PORT = 14550;

HardwareSerial fcSerial(1);
Preferences prefs;
WebServer http(80);
WiFiServer tcpServer(MAV_TCP_PORT);
WiFiClient tcpClient;
WiFiUDP udp;

IPAddress udpRemoteIP;
uint16_t udpRemotePort = 0;

uint32_t fcBaud = DEFAULT_FC_BAUD;
bool autoSleepArmed = false;
bool wifiActive = true;
bool fcBaudLocked = false;
uint8_t autoBaudIdx = 0;
uint32_t lastBaudTryMs = 0;
static constexpr uint32_t AUTO_BAUDS[] = {921600, 115200, 57600, 460800, 230400, 1500000};
static constexpr uint8_t NUM_AUTO_BAUDS = sizeof(AUTO_BAUDS) / sizeof(AUTO_BAUDS[0]);

// -------- Link & Throughput Stats --------
uint32_t lastFcHbMs = 0;
uint32_t lastFcUartRxMs = 0;
uint32_t lastUsbRxMs = 0;
uint32_t lastMavRxMs = 0;
uint32_t lastAttRxMs = 0;
uint32_t lastStreamReqMs = 0;
uint64_t fcRawRxBytes = 0;
uint64_t totalRxBytes = 0;
uint64_t totalTxBytes = 0;
uint32_t rateWindowStartMs = 0;
uint32_t rateRxWindow = 0;
uint32_t rateTxWindow = 0;
float rxKBps = 0.0f;
float txKBps = 0.0f;

// -------- Live Flight Telemetry State (matches first_officer.py /api/telem) --------
struct TelemState {
  float airspeed = 0.0f;
  float groundspeed = 0.0f;
  float altRel = 0.0f;
  float altMsl = 0.0f;
  float climb = 0.0f;
  int throttle = 0;
  float heading = 0.0f;
  float yawspeedDps = 0.0f;
  float pitchDeg = 0.0f;
  float rollDeg = 0.0f;
  float windDir = 0.0f;
  float windSpd = 0.0f;
  bool windValid = false;
  float battV = 0.0f;
  float battA = 0.0f;
  float battMah = 0.0f;
  int battRem = -1;
  float whTotal = 0.0f;
  float whKmInst = 0.0f;
  float mahKmInst = 0.0f;
  float tripKm = 0.0f;
  double lat = 0.0;
  double lon = 0.0;
  double homeLat = 0.0;
  double homeLon = 0.0;
  uint8_t gpsFix = 0;
  uint8_t gpsSats = 0;
  float hdop = 0.0f;
  float airTimeS = 0.0f;
  bool armed = false;
  uint8_t sysId = 1;
  uint8_t compId = 1;
  char mode[20] = "UNKNOWN";
  char statustext[56] = "";
  uint32_t statusSeq = 0;
  int statusSev = 6;
  bool mahFromFc = false;
  bool whFromFc = false;
  uint32_t lastBootMs = 0;
  bool hasBootMs = false;
  uint32_t lastBootWallMs = 0;
  uint32_t lastIntegMs = 0;
  bool hasGps = false;
  double lastLat = 0.0;
  double lastLon = 0.0;
} telem;

// -------- Safe Little-Endian MAVLink Wire Readers (v2 zero-truncation safe) --------
static inline uint8_t rdU8(const uint8_t* p, uint8_t len, uint8_t off) {
  return (off < len) ? p[off] : 0;
}
static inline int8_t rdI8(const uint8_t* p, uint8_t len, uint8_t off) {
  return (int8_t)rdU8(p, len, off);
}
static inline uint16_t rdU16(const uint8_t* p, uint8_t len, uint8_t off) {
  return (uint16_t)rdU8(p, len, off) | ((uint16_t)rdU8(p, len, off + 1) << 8);
}
static inline int16_t rdI16(const uint8_t* p, uint8_t len, uint8_t off) {
  return (int16_t)rdU16(p, len, off);
}
static inline uint32_t rdU32(const uint8_t* p, uint8_t len, uint8_t off) {
  return (uint32_t)rdU8(p, len, off) |
         ((uint32_t)rdU8(p, len, off + 1) << 8) |
         ((uint32_t)rdU8(p, len, off + 2) << 16) |
         ((uint32_t)rdU8(p, len, off + 3) << 24);
}
static inline int32_t rdI32(const uint8_t* p, uint8_t len, uint8_t off) {
  return (int32_t)rdU32(p, len, off);
}
static inline float rdF32(const uint8_t* p, uint8_t len, uint8_t off) {
  uint32_t raw = rdU32(p, len, off);
  float val = 0.0f;
  memcpy(&val, &raw, sizeof(val));
  return isfinite(val) ? val : 0.0f;
}

static inline float wrap360(float deg) {
  float r = fmodf(deg, 360.0f);
  return (r < 0.0f) ? (r + 360.0f) : r;
}

static const char* arducopterPlaneModeName(uint32_t customMode, uint8_t vehType) {
  if (vehType == 2 || vehType == 3 || vehType == 4 || vehType == 13 || vehType == 14) {
    // Copter subset fallback
    switch (customMode) {
      case 0: return "STABILIZE";
      case 2: return "ALT_HOLD";
      case 3: return "AUTO";
      case 4: return "GUIDED";
      case 5: return "LOITER";
      case 6: return "RTL";
      case 9: return "LAND";
      default: return "COPTER";
    }
  }
  switch (customMode) {
    case 0: return "MANUAL";
    case 1: return "CIRCLE";
    case 2: return "STABILIZE";
    case 3: return "TRAINING";
    case 4: return "ACRO";
    case 5: return "FBWA";
    case 6: return "FBWB";
    case 7: return "CRUISE";
    case 8: return "AUTOTUNE";
    case 10: return "AUTO";
    case 11: return "RTL";
    case 12: return "LOITER";
    case 13: return "TAKEOFF";
    case 14: return "AVOID_ADSB";
    case 15: return "GUIDED";
    case 16: return "INITIALISING";
    case 17: return "QSTABILIZE";
    case 18: return "QHOVER";
    case 19: return "QLOITER";
    case 20: return "QLAND";
    case 21: return "QRTL";
    case 22: return "QAUTOTUNE";
    case 23: return "QACRO";
    case 24: return "THERMAL";
    case 25: return "LOITERALTQLAND";
    case 26: return "AUTOLAND";
    default: return "PLANE";
  }
}

static double haversineKm(double lat1, double lon1, double lat2, double lon2) {
  const double d2r = M_PI / 180.0;
  double p1 = lat1 * d2r, p2 = lat2 * d2r;
  double dp = (lat2 - lat1) * d2r;
  double dl = (lon2 - lon1) * d2r;
  double a = sin(dp * 0.5) * sin(dp * 0.5) + cos(p1) * cos(p2) * sin(dl * 0.5) * sin(dl * 0.5);
  return 2.0 * 6371.0 * atan2(sqrt(a), sqrt(fmax(0.0, 1.0 - a)));
}

static void integrateTelemetryDt(float dt) {
  if (dt <= 0.0f) return;
  bool airborne = telem.armed && (telem.altRel > 2.0f || telem.groundspeed > 3.0f || telem.airspeed > 4.0f);
  if (airborne) {
    telem.airTimeS += dt;
    if (!telem.hasGps) {
      telem.tripKm += (telem.groundspeed * dt) / 1000.0f;
    }
  }
  float powerW = fmaxf(0.0f, telem.battV * telem.battA);
  if (!telem.mahFromFc && telem.battA > 0.0f) {
    telem.battMah += (telem.battA * dt) / 3.6f;
  }
  if (!telem.whFromFc && powerW > 0.0f) {
    telem.whTotal += (powerW * dt) / 3600.0f;
  }
  if (telem.groundspeed > 2.0f) {
    float speedKmh = telem.groundspeed * 3.6f;
    telem.whKmInst = (powerW > 0.0f) ? (powerW / speedKmh) : 0.0f;
    telem.mahKmInst = (telem.battA > 0.0f) ? ((telem.battA * 1000.0f) / speedKmh) : 0.0f;
  } else {
    telem.whKmInst = 0.0f;
    telem.mahKmInst = 0.0f;
  }
}

static void handleMavFrame(uint32_t msgid, const uint8_t* pl, uint8_t len, uint8_t sysid, uint8_t compid) {
  uint32_t now = millis();
  lastMavRxMs = now;

  // Single-clock integration from FC time_boot_ms when present
  bool hasBootField = (msgid == 30 || msgid == 33) && (len >= 4);
  float dt = 0.0f;
  if (hasBootField) {
    uint32_t bootMs = rdU32(pl, len, 0);
    if (bootMs > 0) {
      if (telem.hasBootMs && bootMs > telem.lastBootMs) {
        dt = fminf(1.0f, (bootMs - telem.lastBootMs) / 1000.0f);
        telem.lastBootMs = bootMs;
      } else if (!telem.hasBootMs || (telem.lastBootMs > bootMs && (telem.lastBootMs - bootMs) > 5000)) {
        telem.lastBootMs = bootMs;
        telem.hasBootMs = true;
      }
      telem.lastBootWallMs = now;
      telem.lastIntegMs = now;
    }
  } else if (now - telem.lastBootWallMs > 1000) {
    if (telem.lastIntegMs == 0) telem.lastIntegMs = now;
    dt = fminf(1.0f, (now - telem.lastIntegMs) / 1000.0f);
    telem.lastIntegMs = now;
  }
  integrateTelemetryDt(dt);

  switch (msgid) {
    case 0: {  // HEARTBEAT
      uint8_t vehType = rdU8(pl, len, 4);
      if (vehType != 6) {  // Ignore MAV_TYPE_GCS
        lastFcHbMs = now;
        telem.sysId = sysid;
        telem.compId = compid;
        telem.armed = (rdU8(pl, len, 6) & 0x80) != 0;
        uint32_t cmode = rdU32(pl, len, 0);
        snprintf(telem.mode, sizeof(telem.mode), "%s", arducopterPlaneModeName(cmode, vehType));
      }
      break;
    }
    case 1: {  // SYS_STATUS
      uint16_t mv = rdU16(pl, len, 14);
      int16_t cA = rdI16(pl, len, 16);
      int8_t rem = rdI8(pl, len, 30);
      if (mv != 65535) telem.battV = mv / 1000.0f;
      if (cA >= 0) telem.battA = cA / 100.0f;
      if (rem >= 0) telem.battRem = rem;
      break;
    }
    case 24: {  // GPS_RAW_INT
      double rlat = rdI32(pl, len, 8) / 1e7;
      double rlon = rdI32(pl, len, 12) / 1e7;
      uint16_t eph = rdU16(pl, len, 20);
      telem.gpsFix = rdU8(pl, len, 28);
      uint8_t sats = rdU8(pl, len, 29);
      telem.gpsSats = (sats == 255) ? 0 : sats;
      if (eph != 65535) telem.hdop = eph / 100.0f;
      if (telem.gpsFix >= 2 && (fabs(rlat) > 0.01 || fabs(rlon) > 0.01)) {
        if (telem.lat == 0.0 && telem.lon == 0.0) {
          telem.lat = rlat;
          telem.lon = rlon;
        }
        if (telem.homeLat == 0.0 && telem.homeLon == 0.0 && telem.gpsFix >= 3) {
          telem.homeLat = rlat;
          telem.homeLon = rlon;
        }
      }
      break;
    }
    case 30: {  // ATTITUDE
      const float r2d = 57.2957795f;
      telem.rollDeg = rdF32(pl, len, 4) * r2d;
      telem.pitchDeg = rdF32(pl, len, 8) * r2d;
      telem.heading = wrap360(rdF32(pl, len, 12) * r2d);
      telem.yawspeedDps = rdF32(pl, len, 24) * r2d;
      lastAttRxMs = now;
      break;
    }
    case 33: {  // GLOBAL_POSITION_INT
      double lat = rdI32(pl, len, 4) / 1e7;
      double lon = rdI32(pl, len, 8) / 1e7;
      telem.altRel = rdI32(pl, len, 16) / 1000.0f;
      if (fabs(lat) > 0.01 || fabs(lon) > 0.01) {
        telem.lat = lat;
        telem.lon = lon;
        if (telem.homeLat == 0.0 && telem.homeLon == 0.0) {
          telem.homeLat = lat;
          telem.homeLon = lon;
        }
        if (telem.hasGps && telem.armed && (telem.groundspeed > 1.5f || telem.airspeed > 4.0f)) {
          double dkm = haversineKm(telem.lastLat, telem.lastLon, lat, lon);
          if (dkm > 0.0 && dkm < 0.5) telem.tripKm += (float)dkm;
        }
        telem.lastLat = lat;
        telem.lastLon = lon;
        telem.hasGps = true;
      }
      break;
    }
    case 242: {  // HOME_POSITION
      double hlat = rdI32(pl, len, 0) / 1e7;
      double hlon = rdI32(pl, len, 4) / 1e7;
      if (fabs(hlat) > 0.01 || fabs(hlon) > 0.01) {
        telem.homeLat = hlat;
        telem.homeLon = hlon;
      }
      break;
    }
    case 74: {  // VFR_HUD
      telem.airspeed = rdF32(pl, len, 0);
      telem.groundspeed = rdF32(pl, len, 4);
      telem.altMsl = rdF32(pl, len, 8);
      telem.climb = rdF32(pl, len, 12);
      if (now - lastAttRxMs > 1000) {
        telem.heading = wrap360((float)rdI16(pl, len, 16));
        telem.yawspeedDps = 0.0f;
      }
      telem.throttle = rdU16(pl, len, 18);
      break;
    }
    case 147: {  // BATTERY_STATUS
      int32_t mah = rdI32(pl, len, 0);
      int32_t ej = rdI32(pl, len, 4);
      int16_t cA = rdI16(pl, len, 30);
      int8_t rem = rdI8(pl, len, 35);
      if (cA >= 0) telem.battA = cA / 100.0f;
      if (mah >= 0) {
        telem.battMah = (float)mah;
        telem.mahFromFc = true;
      }
      if (ej >= 0) {
        telem.whTotal = (float)ej / 36.0f;
        telem.whFromFc = true;
      }
      if (rem >= 0) telem.battRem = rem;
      break;
    }
    case 168: {  // WIND
      telem.windDir = wrap360(rdF32(pl, len, 0));
      telem.windSpd = rdF32(pl, len, 4);
      telem.windValid = true;
      break;
    }
    case 253: {  // STATUSTEXT
      telem.statusSev = rdU8(pl, len, 0);
      int txtLen = min((int)len - 1, 50);
      if (txtLen > 0) {
        memcpy(telem.statustext, pl + 1, txtLen);
        telem.statustext[txtLen] = '\0';
        for (int i = txtLen - 1; i >= 0 && (telem.statustext[i] == '\0' || telem.statustext[i] == ' '); i--) {
          telem.statustext[i] = '\0';
        }
        telem.statusSeq++;
      }
      break;
    }
  }
}

// -------- MAVLink X.25 CRC & CRC_EXTRA Lookup (prevents random garbage on baud mismatch / noise) --------
static uint16_t mavCrcAccumulate(uint8_t b, uint16_t crc) {
  uint8_t tmp = b ^ (uint8_t)(crc & 0xFF);
  tmp ^= (uint8_t)(tmp << 4);
  return (crc >> 8) ^ ((uint16_t)tmp << 8) ^ ((uint16_t)tmp << 3) ^ ((uint16_t)tmp >> 4);
}

static int16_t mavCrcExtra(uint32_t msgid) {
  switch (msgid) {
    case 0:   return 50;   // HEARTBEAT
    case 1:   return 124;  // SYS_STATUS
    case 24:  return 24;   // GPS_RAW_INT
    case 30:  return 39;   // ATTITUDE
    case 33:  return 104;  // GLOBAL_POSITION_INT
    case 74:  return 20;   // VFR_HUD
    case 147: return 154;  // BATTERY_STATUS
    case 168: return 1;    // WIND
    case 242: return 104;  // HOME_POSITION
    case 253: return 83;   // STATUSTEXT
    default:  return -1;
  }
}

// -------- Non-intrusive MAVLink v1/v2 Frame Sniffer (X.25 CRC Verified) --------
enum ParseState { WAIT_STX, V1_LEN, V1_BODY, V2_LEN, V2_HDR, V2_BODY };
struct Sniffer {
  ParseState state = WAIT_STX;
  uint8_t buf[280];
  uint16_t idx = 0;
  uint16_t need = 0;
  uint8_t msgLen = 0;
  uint8_t incompat = 0;
  uint32_t validPkts = 0;
  uint32_t crcErrs = 0;
  uint32_t lastValidMs = 0;

  void reset() { state = WAIT_STX; idx = 0; need = 0; }

  bool verifyAndDispatch(uint32_t msgid, uint8_t hdrBytes, uint8_t sysid, uint8_t compid) {
    int16_t extra = mavCrcExtra(msgid);
    if (extra < 0) return false;
    uint16_t crc = 0xFFFF;
    crc = mavCrcAccumulate(msgLen, crc);
    uint16_t bodyEnd = (uint16_t)hdrBytes + (uint16_t)msgLen;
    for (uint16_t i = 0; i < bodyEnd; i++) {
      crc = mavCrcAccumulate(buf[i], crc);
    }
    crc = mavCrcAccumulate((uint8_t)extra, crc);
    uint8_t ckA = buf[bodyEnd];
    uint8_t ckB = buf[bodyEnd + 1];
    if (ckA != (uint8_t)(crc & 0xFF) || ckB != (uint8_t)(crc >> 8)) {
      crcErrs++;
      return false;
    }
    validPkts++;
    lastValidMs = millis();
    handleMavFrame(msgid, buf + hdrBytes, msgLen, sysid, compid);
    return true;
  }

  bool feed(uint8_t b) {
    switch (state) {
      case WAIT_STX:
        if (b == 0xFE) state = V1_LEN;
        else if (b == 0xFD) state = V2_LEN;
        break;
      case V1_LEN:
        msgLen = b;
        idx = 0;
        need = (uint16_t)msgLen + 6;
        state = (need > sizeof(buf)) ? WAIT_STX : V1_BODY;
        break;
      case V1_BODY:
        buf[idx++] = b;
        if (idx >= need) {
          bool ok = verifyAndDispatch(buf[3], 4, buf[1], buf[2]);
          state = WAIT_STX;
          return ok;
        }
        break;
      case V2_LEN:
        msgLen = b;
        idx = 0;
        state = V2_HDR;
        break;
      case V2_HDR:
        buf[idx++] = b;
        if (idx >= 8) {
          incompat = buf[0];
          uint16_t sigLen = (incompat & 0x01) ? 13 : 0;
          need = 8 + (uint16_t)msgLen + 2 + sigLen;
          state = (need > sizeof(buf)) ? WAIT_STX : V2_BODY;
        }
        break;
      case V2_BODY:
        buf[idx++] = b;
        if (idx >= need) {
          uint32_t msgid = (uint32_t)buf[5] | ((uint32_t)buf[6] << 8) | ((uint32_t)buf[7] << 16);
          bool ok = verifyAndDispatch(msgid, 8, buf[3], buf[4]);
          state = WAIT_STX;
          return ok;
        }
        break;
    }
    return false;
  }
} fcSniff, usbSniff;

static inline float sfin(float v) { return isfinite(v) ? v : 0.0f; }

// -------- Send MAVLink v1 REQUEST_DATA_STREAM (#66, CRC_EXTRA=148) --------

static void sendRequestDataStream(uint8_t streamId, uint16_t rateHz) {
  static uint8_t txSeq = 0;
  uint8_t pkt[14];
  pkt[0] = 0xFE;
  pkt[1] = 6;       // payload len
  pkt[2] = txSeq++;
  pkt[3] = 255;     // GCS sysid
  pkt[4] = 190;     // Mission Planner compid
  pkt[5] = 66;      // REQUEST_DATA_STREAM
  // Wire-sorted payload (@0: req_message_rate u16, @2: target_sys, @3: target_comp, @4: req_stream_id, @5: start_stop)
  pkt[6] = (uint8_t)(rateHz & 0xFF);
  pkt[7] = (uint8_t)(rateHz >> 8);
  pkt[8] = telem.sysId;
  pkt[9] = telem.compId;
  pkt[10] = streamId;
  pkt[11] = 1;
  uint16_t crc = 0xFFFF;
  for (int i = 1; i < 12; i++) crc = mavCrcAccumulate(pkt[i], crc);
  crc = mavCrcAccumulate(148, crc);  // CRC_EXTRA = 148
  pkt[12] = (uint8_t)(crc & 0xFF);
  pkt[13] = (uint8_t)(crc >> 8);
  fcSerial.write(pkt, sizeof(pkt));
}

static void writeWs2812(rmt_obj_t* rmt, uint8_t r, uint8_t g, uint8_t b) {
  if (!rmt) return;
  rmt_data_t data[24];
  uint8_t color[3] = {g, r, b};  // WS2812 GRB byte order
  int idx = 0;
  for (int col = 0; col < 3; col++) {
    for (int bit = 7; bit >= 0; bit--) {
      bool hi = (color[col] & (1 << bit)) != 0;
      data[idx].level0 = 1;
      data[idx].duration0 = hi ? 8 : 4;
      data[idx].level1 = 0;
      data[idx].duration1 = hi ? 4 : 8;
      idx++;
    }
  }
  rmtWrite(rmt, data, 24);
}

// Drive both GPIO 48 (DevKitC-1 v1.0) and GPIO 38 (DevKitC-1 v1.1);
// built-in neopixelWrite() caches a single static handle so calling it for two pins fails.
static void setLed(uint8_t r, uint8_t g, uint8_t b) {
  static rmt_obj_t* rmt48 = nullptr;
  static rmt_obj_t* rmt38 = nullptr;
  static bool inited = false;
  if (!inited) {
    inited = true;
    rmt48 = rmtInit(48, RMT_TX_MODE, RMT_MEM_64);
    if (rmt48) rmtSetTick(rmt48, 100);
    rmt38 = rmtInit(38, RMT_TX_MODE, RMT_MEM_64);
    if (rmt38) rmtSetTick(rmt38, 100);
  }
  writeWs2812(rmt48, r, g, b);
  writeWs2812(rmt38, r, g, b);
}

static void startWifi() {
  if (wifiActive && WiFi.getMode() == WIFI_AP) return;
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  WiFi.softAP(AP_SSID, AP_PASS, 6, 0, 4);
  tcpServer.begin();
  tcpServer.setNoDelay(true);
  udp.begin(MAV_UDP_PORT);
  http.begin();
  wifiActive = true;
}

static void stopWifi() {
  if (!wifiActive) return;
  if (tcpClient) tcpClient.stop();
  tcpServer.stop();
  udp.stop();
  http.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiActive = false;
}

static const char BRIDGE_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>First Officer — ESP32-S3 FC Log Bridge</title>
<style>
  :root { --bg:#0c0e12; --card:#151921; --bd:rgba(255,255,255,0.14); --fg:#fff; --dim:#9aa0a6; --cy:#00e5ff; --gr:#30d158; --yl:#ffcc00; --rd:#ff3b30; --bl:#0078d4; }
  * { box-sizing:border-box; margin:0; padding:0; }
  body { background:var(--bg); color:var(--fg); font-family:system-ui,-apple-system,sans-serif; padding:14px; max-width:680px; margin:0 auto; }
  .hdr { display:flex; justify-content:space-between; align-items:center; margin-bottom:14px; flex-wrap:wrap; gap:8px; }
  .brand { font-family:ui-monospace,Consolas,monospace; font-weight:800; font-size:15px; }
  .badge { border:1px solid var(--cy); color:var(--cy); padding:2px 8px; border-radius:5px; font-size:11px; margin-left:6px; text-decoration:none; }
  .card { background:var(--card); border:1px solid var(--bd); border-radius:12px; padding:14px; margin-bottom:12px; }
  .grid { display:grid; grid-template-columns:repeat(auto-fit,minmax(135px,1fr)); gap:10px; }
  .lbl { font-size:11px; color:var(--dim); text-transform:uppercase; font-family:ui-monospace,Consolas,monospace; }
  .val { font-size:22px; font-weight:800; margin-top:4px; font-family:ui-monospace,Consolas,monospace; }
  h3 { font-size:13px; color:var(--cy); margin-bottom:8px; text-transform:uppercase; letter-spacing:.05em; }
  li { font-size:13.5px; color:#d0d7de; line-height:1.5; }
  ol { padding-left:18px; }
  code { background:rgba(255,255,255,0.09); padding:1px 6px; border-radius:4px; font-family:ui-monospace,Consolas,monospace; color:var(--cy); }
  .row { display:flex; gap:10px; align-items:center; flex-wrap:wrap; margin-top:8px; }
  select, button { background:#0c0e12; color:#fff; border:1px solid var(--bd); padding:8px 12px; border-radius:8px; font-size:13px; font-weight:700; }
  button { background:var(--bl); border:none; cursor:pointer; }
  label { display:flex; align-items:center; gap:8px; font-size:13px; cursor:pointer; }
</style>
</head>
<body>
  <div class="hdr">
    <div><span class="brand">FIRST OFFICER</span><a class="badge" href="/">&larr; 4-Dial HUD</a></div>
    <div id="fc-pill" style="font-family:monospace;font-weight:700;color:var(--yl)">WAITING FC...</div>
  </div>

  <div class="card grid">
    <div><div class="lbl">Downlink Speed</div><div id="rx-spd" class="val">0.0 KB/s</div></div>
    <div><div class="lbl">Total Log/RX</div><div id="rx-tot" class="val">0 KB</div></div>
    <div><div class="lbl">TCP 5760</div><div id="tcp-st" class="val" style="font-size:16px">READY</div></div>
    <div><div class="lbl">FC Armed</div><div id="arm-st" class="val" style="font-size:16px">--</div></div>
  </div>

  <div class="card">
    <h3>Mission Planner Wireless Log Download</h3>
    <ol>
      <li>In Mission Planner top-right selector, pick <code>TCP</code> -> click <b>Connect</b>.</li>
      <li>Host: <code>192.168.4.1</code> &nbsp; Port: <code>5760</code> (or <code>UDP 14550</code>).</li>
      <li>Download logs via <b>Ctrl+F -> MAVFtp</b> or <b>DataFlash Logs -> Download DataFlash Log via Mavlink</b>.</li>
    </ol>
  </div>

  <div class="card">
    <h3>FC UART Settings (GPIO17 TX / GPIO18 RX)</h3>
    <div id="uart-diag" style="font-family:monospace;font-size:12px;margin-bottom:10px;color:var(--yl)">Waiting for FC UART telemetry...</div>
    <div class="row">
      <label>UART Baud (auto-probes if mismatched):
        <select id="baudSel">
          <option value="57600">57600 (SERIALx_BAUD=57)</option>
          <option value="115200">115200 (SERIALx_BAUD=115)</option>
          <option value="230400">230400 (SERIALx_BAUD=230)</option>
          <option value="460800">460800 (SERIALx_BAUD=460)</option>
          <option value="921600">921600 (SERIALx_BAUD=921)</option>
          <option value="1500000">1500000 (SERIALx_BAUD=1500)</option>
        </select>
      </label>
    </div>
    <div class="row" style="margin-top:12px;">
      <label><input id="sleepChk" type="checkbox"> Turn Wi-Fi OFF when FC is Armed (flight safety)</label>
    </div>
    <div class="row" style="margin-top:12px;">
      <button onclick="saveCfg()">Save & Apply</button>
      <span id="save-msg" style="font-size:12px;color:var(--gr)"></span>
    </div>
  </div>

<script>
async function poll() {
  try {
    const r = await fetch('/api/status', {cache:'no-store'});
    const d = await r.json();
    const fcEl = document.getElementById('fc-pill');
    fcEl.textContent = d.fc_ok ? 'FC LINK OK' : 'WAITING FC HEARTBEAT';
    fcEl.style.color = d.fc_ok ? 'var(--gr)' : 'var(--yl)';
    const diagEl = document.getElementById('uart-diag');
    if (d.fc_locked) {
      diagEl.textContent = `LOCKED MAVLINK @ ${d.baud} baud | ${d.fc_pkts} valid pkts | ${d.crc_errs} CRC err`;
      diagEl.style.color = 'var(--gr)';
    } else if (d.fc_raw > 0) {
      diagEl.textContent = `PROBING BAUD ${d.baud}... (${d.fc_raw} raw B, ${d.crc_errs} bad pkts — check TX/RX swap, GND, or SERIALx_PROTOCOL=2)`;
      diagEl.style.color = 'var(--yl)';
    } else {
      diagEl.textContent = `0 bytes on GPIO18 RX @ ${d.baud} baud — Wire FC TX->GPIO18, FC RX->GPIO17, GND->GND`;
      diagEl.style.color = 'var(--dim)';
    }
    document.getElementById('rx-spd').textContent = d.rx_kbps.toFixed(1) + ' KB/s';
    document.getElementById('rx-tot').textContent = (d.rx_bytes / 1024).toFixed(0) + ' KB';
    document.getElementById('tcp-st').textContent = d.tcp_ok ? 'MP LINKED' : 'LISTENING';
    document.getElementById('tcp-st').style.color = d.tcp_ok ? 'var(--cy)' : 'var(--fg)';
    document.getElementById('arm-st').textContent = d.armed ? 'ARMED' : 'DISARMED';
    document.getElementById('arm-st').style.color = d.armed ? 'var(--rd)' : 'var(--gr)';
    if (document.activeElement !== document.getElementById('baudSel')) {
      document.getElementById('baudSel').value = String(d.baud);
    }
    if (!window._init) {
      window._init = true;
      document.getElementById('sleepChk').checked = !!d.sleep_armed;
    }
  } catch (e) {}
}
async function saveCfg() {
  const baud = document.getElementById('baudSel').value;
  const sleep = document.getElementById('sleepChk').checked ? 1 : 0;
  await fetch(`/api/config?baud=${baud}&sleep=${sleep}`, {method:'POST'});
  document.getElementById('save-msg').textContent = 'Saved! Baud updated.';
  setTimeout(() => document.getElementById('save-msg').textContent = '', 3000);
}
setInterval(poll, 400);
poll();
</script>
</body>
</html>)rawliteral";

static void jsonEscapeCopy(const char* src, char* dst, size_t dstSize) {
  size_t j = 0;
  for (size_t i = 0; src[i] != '\0' && j + 2 < dstSize; i++) {
    char c = src[i];
    if (c == '"' || c == '\\') {
      dst[j++] = '\\';
      dst[j++] = c;
    } else if ((uint8_t)c >= 0x20) {
      dst[j++] = c;
    }
  }
  dst[j] = '\0';
}

static void setupHttp() {
  http.on("/", HTTP_GET, []() {
    http.send_P(200, "text/html; charset=utf-8", HUD_HTML);
  });
  http.on("/bridge", HTTP_GET, []() {
    http.send_P(200, "text/html; charset=utf-8", BRIDGE_HTML);
  });

  http.on("/api/telem", HTTP_GET, []() {
    bool connected = (lastMavRxMs != 0) && ((millis() - lastMavRxMs) < 3000);
    char escStatus[112];
    jsonEscapeCopy(telem.statustext, escStatus, sizeof(escStatus));
    char json[820];
    snprintf(json, sizeof(json),
             "{\"connected\":%s,\"airspeed\":%.2f,\"groundspeed\":%.2f,\"alt_rel\":%.2f,\"alt_msl\":%.2f,"
             "\"climb\":%.2f,\"throttle\":%d,\"heading\":%.2f,\"yawspeed_dps\":%.2f,\"pitch_deg\":%.2f,"
             "\"roll_deg\":%.2f,\"wind_dir\":%.1f,\"wind_spd\":%.2f,\"wind_valid\":%s,\"batt_v\":%.2f,"
             "\"batt_a\":%.2f,\"batt_mah\":%.1f,\"batt_rem\":%d,\"wh_total\":%.2f,\"wh_km_inst\":%.2f,"
             "\"mah_km_inst\":%.1f,\"trip_km\":%.3f,\"lat\":%.7f,\"lon\":%.7f,\"home_lat\":%.7f,\"home_lon\":%.7f,"
             "\"gps_fix\":%u,\"gps_sats\":%u,\"hdop\":%.2f,\"air_time_s\":%.1f,\"armed\":%s,\"mode\":\"%s\","
             "\"statustext\":\"%s\",\"status_seq\":%lu,\"status_sev\":%d}",
             connected ? "true" : "false",
             sfin(telem.airspeed), sfin(telem.groundspeed), sfin(telem.altRel), sfin(telem.altMsl),
             sfin(telem.climb), telem.throttle, sfin(telem.heading), sfin(telem.yawspeedDps), sfin(telem.pitchDeg),
             sfin(telem.rollDeg), sfin(telem.windDir), sfin(telem.windSpd), telem.windValid ? "true" : "false", sfin(telem.battV),
             sfin(telem.battA), sfin(telem.battMah), telem.battRem, sfin(telem.whTotal), sfin(telem.whKmInst),
             sfin(telem.mahKmInst), sfin(telem.tripKm),
             isfinite(telem.lat) ? telem.lat : 0.0, isfinite(telem.lon) ? telem.lon : 0.0,
             isfinite(telem.homeLat) ? telem.homeLat : 0.0, isfinite(telem.homeLon) ? telem.homeLon : 0.0,
             (unsigned)telem.gpsFix, (unsigned)telem.gpsSats, sfin(telem.hdop),
             sfin(telem.airTimeS), telem.armed ? "true" : "false", telem.mode,
             escStatus, (unsigned long)telem.statusSeq, telem.statusSev);
    http.sendHeader("Cache-Control", "no-store");
    http.send(200, "application/json", json);
  });

  http.on("/api/reset_trip", HTTP_POST, []() {
    telem.battMah = 0.0f;
    telem.whTotal = 0.0f;
    telem.whKmInst = 0.0f;
    telem.mahKmInst = 0.0f;
    telem.tripKm = 0.0f;
    telem.airTimeS = 0.0f;
    telem.mahFromFc = false;
    telem.whFromFc = false;
    http.send(200, "application/json", "{\"ok\":true}");
  });

  http.on("/api/status", HTTP_GET, []() {
    bool fcOk = (lastFcHbMs != 0) && ((millis() - lastFcHbMs) < 3500);
    bool tcpOk = tcpClient && tcpClient.connected();
    char json[320];
    snprintf(json, sizeof(json),
             "{\"fc_ok\":%s,\"fc_locked\":%s,\"armed\":%s,\"tcp_ok\":%s,\"baud\":%lu,\"sleep_armed\":%s,"
             "\"fc_pkts\":%lu,\"crc_errs\":%lu,\"fc_raw\":%llu,"
             "\"rx_kbps\":%.2f,\"tx_kbps\":%.2f,\"rx_bytes\":%llu,\"tx_bytes\":%llu}",
             fcOk ? "true" : "false",
             fcBaudLocked ? "true" : "false",
             telem.armed ? "true" : "false",
             tcpOk ? "true" : "false",
             (unsigned long)fcBaud,
             autoSleepArmed ? "true" : "false",
             (unsigned long)fcSniff.validPkts,
             (unsigned long)(fcSniff.crcErrs + usbSniff.crcErrs),
             (unsigned long long)fcRawRxBytes,
             rxKBps, txKBps,
             (unsigned long long)totalRxBytes,
             (unsigned long long)totalTxBytes);
    http.sendHeader("Cache-Control", "no-store");
    http.send(200, "application/json", json);
  });

  http.on("/api/config", HTTP_POST, []() {
    if (http.hasArg("baud")) {
      uint32_t newBaud = (uint32_t)http.arg("baud").toInt();
      if (newBaud >= 57600 && newBaud <= 2000000 && newBaud != fcBaud) {
        fcBaud = newBaud;
        prefs.putUInt("baud", fcBaud);
        fcBaudLocked = false;
        fcSniff.reset();
        fcSerial.updateBaudRate(fcBaud);
        lastBaudTryMs = millis();
      }
    }
    if (http.hasArg("sleep")) {
      autoSleepArmed = (http.arg("sleep").toInt() != 0);
      prefs.putBool("sleep_arm", autoSleepArmed);
    }
    http.send(200, "application/json", "{\"ok\":true}");
  });
}

static void forwardDownlinkBytes(const uint8_t* data, int n) {
  totalRxBytes += n;
  rateRxWindow += n;
  if (wifiActive) {
    if (tcpClient && tcpClient.connected()) {
      tcpClient.write(data, n);
    }
    if (udpRemotePort != 0) {
      udp.beginPacket(udpRemoteIP, udpRemotePort);
      udp.write(data, n);
      udp.endPacket();
    }
  }
}

void setup() {
  // Unified dual-input firmware:
  // Keep USB Serial clean (115200 baud, zero debug prints) for PC MAVLink forwarding,
  // and simultaneously listen on FC UART1 (GPIO 17 TX / GPIO 18 RX) for onboard FC bridge.
  Serial.setRxBufferSize(16384);
  Serial.begin(115200);

  prefs.begin("fc_bridge", false);
  fcBaud = prefs.getUInt("baud", DEFAULT_FC_BAUD);
  autoSleepArmed = prefs.getBool("sleep_arm", false);

  fcSerial.setRxBufferSize(16384);
  fcSerial.setTxBufferSize(2048);
  fcSerial.begin(fcBaud, SERIAL_8N1, FC_RX_PIN, FC_TX_PIN);
  for (uint8_t i = 0; i < NUM_AUTO_BAUDS; i++) {
    if (AUTO_BAUDS[i] == fcBaud) { autoBaudIdx = i; break; }
  }
  lastBaudTryMs = millis();

  setupHttp();
  startWifi();
  setLed(40, 20, 0);
  rateWindowStartMs = millis();
}

void loop() {
  uint32_t now = millis();
  static uint8_t buf[2048];

  // 1. Drain FC UART1 (GPIO 17/18 -> onboard ArduPilot FC log download + HUD)
  int avail = fcSerial.available();
  if (avail > 0) {
    int n = fcSerial.readBytes(buf, min(avail, (int)sizeof(buf)));
    if (n > 0) {
      lastFcUartRxMs = now;
      fcRawRxBytes += n;
      for (int i = 0; i < n; i++) {
        if (fcSniff.feed(buf[i])) {
          if (!fcBaudLocked) {
            fcBaudLocked = true;
            if (prefs.getUInt("baud", 0) != fcBaud) prefs.putUInt("baud", fcBaud);
          }
        }
      }
      // Forward raw bytes to TCP/UDP only after at least 1 CRC-verified MAVLink packet at this baud
      if (fcBaudLocked) {
        forwardDownlinkBytes(buf, n);
      }
    }
  }

  // Auto-probe FC baud if bytes are arriving without valid MAVLink CRC (or UART disconnected initially)
  if (!fcBaudLocked && (now - lastBaudTryMs >= 1800)) {
    lastBaudTryMs = now;
    if (fcSniff.validPkts == 0) {
      autoBaudIdx = (autoBaudIdx + 1) % NUM_AUTO_BAUDS;
      fcBaud = AUTO_BAUDS[autoBaudIdx];
      fcSniff.reset();
      fcSerial.updateBaudRate(fcBaud);
      while (fcSerial.available()) fcSerial.read();
    }
  }

  // 2. Drain USB-UART Serial (DevKit UART COM @ 115200 -> Mission Planner PC ground HUD)
  int usbAv = Serial.available();
  if (usbAv > 0) {
    int n = Serial.readBytes(buf, min(usbAv, (int)sizeof(buf)));
    if (n > 0) {
      lastUsbRxMs = now;
      for (int i = 0; i < n; i++) usbSniff.feed(buf[i]);
      forwardDownlinkBytes(buf, n);
    }
  }

  bool fcHbAlive = (lastFcHbMs != 0) && ((now - lastFcHbMs) < 3500);
  bool fcUartAlive = fcBaudLocked && (lastFcUartRxMs != 0) && ((now - lastFcUartRxMs) < 3500);
  bool usbActive = (lastUsbRxMs != 0) && ((now - lastUsbRxMs) < 10000);

  // 3. Auto-request essential HUD streams when wired to FC without Mission Planner TCP attached
  if (fcHbAlive && fcUartAlive && (now - lastAttRxMs > 2000) && (now - lastStreamReqMs > 4000) && !(tcpClient && tcpClient.connected())) {
    lastStreamReqMs = now;
    sendRequestDataStream(2, 2);    // EXT_STATUS (Battery)
    sendRequestDataStream(6, 5);    // POSITION (Alt rel + GPS)
    sendRequestDataStream(10, 15);  // EXTRA1 (ATTITUDE @ 15Hz)
    sendRequestDataStream(11, 10);  // EXTRA2 (VFR_HUD @ 10Hz)
    sendRequestDataStream(12, 3);   // EXTRA3 (WIND & BATTERY_STATUS)
  }

  // 4. Optional in-flight Wi-Fi sleep when armed (ONLY in onboard FC UART mode, never when plugged into PC USB)
  if (autoSleepArmed && !usbActive && fcUartAlive && fcHbAlive && telem.armed) {
    if (wifiActive) stopWifi();
  } else {
    if (!wifiActive) startWifi();
  }

  // 5. Service Wi-Fi HTTP HUD, TCP 5760, and UDP 14550
  if (wifiActive) {
    http.handleClient();

    if (tcpServer.hasClient()) {
      WiFiClient nextClient = tcpServer.available();
      if (nextClient) {
        if (tcpClient && tcpClient.connected()) tcpClient.stop();
        tcpClient = nextClient;
        tcpClient.setNoDelay(true);
      }
    }

    if (tcpClient && tcpClient.connected()) {
      int nav = tcpClient.available();
      if (nav > 0) {
        int n = tcpClient.readBytes(buf, min(nav, (int)sizeof(buf)));
        if (n > 0) {
          if (usbActive) Serial.write(buf, n);
          if (fcUartAlive || !usbActive) fcSerial.write(buf, n);
          totalTxBytes += n;
          rateTxWindow += n;
        }
      }
    }

    int pktLen = udp.parsePacket();
    if (pktLen > 0) {
      udpRemoteIP = udp.remoteIP();
      udpRemotePort = udp.remotePort();
      int n = udp.read(buf, min(pktLen, (int)sizeof(buf)));
      if (n > 0) {
        if (usbActive) Serial.write(buf, n);
        if (fcUartAlive || !usbActive) fcSerial.write(buf, n);
        totalTxBytes += n;
        rateTxWindow += n;
      }
    }
  }

  // 5. Throughput metrics & RGB LED status every 500ms
  if (now - rateWindowStartMs >= 500) {
    float dt = (now - rateWindowStartMs) / 1000.0f;
    rxKBps = (rateRxWindow / 1024.0f) / dt;
    txKBps = (rateTxWindow / 1024.0f) / dt;
    rateRxWindow = 0;
    rateTxWindow = 0;
    rateWindowStartMs = now;

    bool anyAlive = (lastMavRxMs != 0) && ((now - lastMavRxMs) < 3500);
    if (!wifiActive) {
      setLed(16, 0, 24);
    } else if (tcpClient && tcpClient.connected()) {
      setLed(0, rxKBps > 1.0f ? 60 : 28, 12);
    } else if (anyAlive) {
      setLed(0, 20, 50);
    } else {
      setLed(40, 20, 0);
    }
  }
}
