#include <Arduino.h>
#include <DHT.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <time.h>


const char *ssid = "403CLASS";
const char *password = "403CLASS";

#define DHTPIN D6
#define DHTTYPE DHT11
#define BUZZER_PIN D5

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);
ESP8266WebServer server(80);

float temp = 0.0, humi = 0.0;
unsigned long prevMillis = 0;

int dispHour = 0, dispMin = 0, dispSec = 0;
int baseHour = 0, baseMin = 0, baseSec = 0;
int lastHour = -1;
bool buzzerEnabled = true;

bool lcdBacklight = true;
bool alarmEnabled = false;
int alarmHour = 7;
int alarmMin = 0;
int lastAlarmMinute = -1;
bool timeSynced = false;

int alarmBeepsLeft = 0;
unsigned long lastAlarmBeepMillis = 0;

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ko">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, viewport-fit=cover">
  <title>HomeClock</title>
  <style>
    :root {
      --bg: #0b1120;
      --card: #131c31;
      --card-inner: #1a2640;
      --border: rgba(148, 163, 184, 0.14);
      --text: #f1f5f9;
      --muted: #94a3b8;
      --primary: #3b82f6;
      --primary-hover: #2563eb;
      --success: #10b981;
      --danger: #ef4444;
      --temp: #fb923c;
      --humi: #38bdf8;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, "Noto Sans KR", sans-serif;
      background: radial-gradient(circle at top, #172554 0%, var(--bg) 55%);
      color: var(--text);
      min-height: 100vh;
      padding: 20px 16px 40px;
      display: flex;
      justify-content: center;
      -webkit-tap-highlight-color: transparent;
    }
    .container {
      width: 100%;
      max-width: 420px;
      display: flex;
      flex-direction: column;
      gap: 14px;
    }
    .header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 4px 4px 2px;
    }
    .brand {
      font-size: 18px;
      font-weight: 700;
      letter-spacing: -0.02em;
      display: flex;
      align-items: center;
      gap: 8px;
    }
    .dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: var(--success);
      box-shadow: 0 0 8px var(--success);
      transition: background 0.3s, box-shadow 0.3s;
    }
    .dot.offline {
      background: var(--danger);
      box-shadow: 0 0 8px var(--danger);
    }
    .badge {
      font-size: 12px;
      font-weight: 600;
      padding: 4px 10px;
      border-radius: 999px;
      background: rgba(59, 130, 246, 0.15);
      color: #93c5fd;
      border: 1px solid rgba(59, 130, 246, 0.25);
    }
    .badge.warn {
      background: rgba(245, 158, 11, 0.14);
      color: #fcd34d;
      border-color: rgba(245, 158, 11, 0.25);
    }
    .card {
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 20px;
      padding: 20px;
      box-shadow: 0 12px 30px rgba(0, 0, 0, 0.28);
    }
    .clock-card {
      text-align: center;
      padding: 26px 20px;
    }
    .clock-label {
      font-size: 12px;
      text-transform: uppercase;
      letter-spacing: 0.12em;
      color: var(--muted);
      margin-bottom: 8px;
    }
    .clock-time {
      font-size: clamp(40px, 11vw, 52px);
      font-weight: 700;
      letter-spacing: 0.03em;
      font-variant-numeric: tabular-nums;
      line-height: 1.1;
      color: #ffffff;
    }
    .grid-2 {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 12px;
    }
    .stat-card {
      padding: 16px 18px;
      display: flex;
      flex-direction: column;
      gap: 6px;
    }
    .stat-label {
      font-size: 13px;
      color: var(--muted);
      font-weight: 500;
    }
    .stat-value {
      font-size: 28px;
      font-weight: 700;
      font-variant-numeric: tabular-nums;
    }
    .stat-value.temp { color: var(--temp); }
    .stat-value.humi { color: var(--humi); }
    .card-title {
      font-size: 14px;
      font-weight: 600;
      color: var(--muted);
      margin-bottom: 14px;
      display: flex;
      align-items: center;
      justify-content: space-between;
    }
    .control-list {
      display: flex;
      flex-direction: column;
      gap: 12px;
    }
    .control-row {
      display: flex;
      align-items: center;
      justify-content: space-between;
      background: var(--card-inner);
      padding: 13px 14px;
      border-radius: 14px;
      border: 1px solid var(--border);
    }
    .control-info {
      display: flex;
      flex-direction: column;
      gap: 2px;
    }
    .control-name {
      font-size: 15px;
      font-weight: 600;
    }
    .control-sub {
      font-size: 12px;
      color: var(--muted);
    }
    .switch {
      position: relative;
      width: 50px;
      height: 28px;
      flex-shrink: 0;
    }
    .switch input {
      opacity: 0;
      width: 0;
      height: 0;
    }
    .slider {
      position: absolute;
      inset: 0;
      cursor: pointer;
      background: #334155;
      border-radius: 999px;
      transition: background 0.22s;
    }
    .slider::before {
      content: "";
      position: absolute;
      height: 22px;
      width: 22px;
      left: 3px;
      top: 3px;
      background: #fff;
      border-radius: 50%;
      transition: transform 0.22s;
      box-shadow: 0 2px 6px rgba(0,0,0,0.3);
    }
    .switch input:checked + .slider {
      background: var(--success);
    }
    .switch input:checked + .slider::before {
      transform: translateX(22px);
    }
    .btn {
      width: 100%;
      padding: 13px 16px;
      border: none;
      border-radius: 12px;
      font-size: 15px;
      font-weight: 600;
      cursor: pointer;
      color: #fff;
      transition: transform 0.1s, opacity 0.2s, background 0.2s;
    }
    .btn:active { transform: scale(0.98); }
    .btn:disabled { opacity: 0.6; cursor: not-allowed; }
    .btn-primary { background: var(--primary); }
    .btn-primary:hover { background: var(--primary-hover); }
    .btn-secondary {
      background: #283548;
      color: #e2e8f0;
      border: 1px solid var(--border);
    }
    .btn-danger {
      background: rgba(239, 68, 68, 0.16);
      color: #fca5a5;
      border: 1px solid rgba(239, 68, 68, 0.3);
    }
    .alarm-form {
      display: flex;
      flex-direction: column;
      gap: 12px;
    }
    .time-input-wrap {
      display: flex;
      align-items: center;
      gap: 10px;
      background: var(--card-inner);
      padding: 10px 14px;
      border-radius: 14px;
      border: 1px solid var(--border);
    }
    .time-input-wrap label {
      font-size: 14px;
      color: var(--muted);
      white-space: nowrap;
    }
    input[type="time"] {
      flex: 1;
      background: transparent;
      border: none;
      color: #fff;
      font-size: 20px;
      font-weight: 600;
      font-family: inherit;
      text-align: right;
      outline: none;
      color-scheme: dark;
    }
    .btn-row {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
    }
    .alarm-pill {
      font-size: 12px;
      padding: 3px 9px;
      border-radius: 999px;
      font-weight: 600;
    }
    .alarm-pill.on {
      background: rgba(16, 185, 129, 0.16);
      color: #6ee7b7;
    }
    .alarm-pill.off {
      background: rgba(148, 163, 184, 0.14);
      color: var(--muted);
    }
    .toast {
      position: fixed;
      bottom: 20px;
      left: 50%;
      transform: translateX(-50%) translateY(20px);
      background: #1e293b;
      color: #f8fafc;
      border: 1px solid rgba(148, 163, 184, 0.25);
      padding: 10px 18px;
      border-radius: 999px;
      font-size: 13px;
      font-weight: 500;
      box-shadow: 0 10px 25px rgba(0, 0, 0, 0.45);
      opacity: 0;
      pointer-events: none;
      transition: opacity 0.22s, transform 0.22s;
      z-index: 100;
      white-space: nowrap;
    }
    .toast.show {
      opacity: 1;
      transform: translateX(-50%) translateY(0);
    }
    .help-list {
      display: flex;
      flex-direction: column;
      gap: 10px;
    }
    .help-item {
      background: var(--card-inner);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 11px 13px;
    }
    .help-title {
      font-size: 13px;
      font-weight: 600;
      color: #e2e8f0;
      margin-bottom: 3px;
    }
    .help-desc {
      font-size: 12px;
      line-height: 1.5;
      color: var(--muted);
    }
  </style>
</head>
<body>
  <div class="container">
    <div class="header">
      <div class="brand">
        <span class="dot" id="connDot"></span>
        <span>HomeClock</span>
      </div>
      <span class="badge" id="syncBadge">연결 중...</span>
    </div>

    <div class="card clock-card">
      <div class="clock-label">현재 시각</div>
      <div class="clock-time" id="clockTime">--:--:--</div>
    </div>

    <div class="grid-2">
      <div class="card stat-card">
        <span class="stat-label">온도</span>
        <span class="stat-value temp" id="tempVal">--°C</span>
      </div>
      <div class="card stat-card">
        <span class="stat-label">습도</span>
        <span class="stat-value humi" id="humiVal">--%</span>
      </div>
    </div>

    <div class="card">
      <div class="card-title">
        <span>알람 설정</span>
        <span class="alarm-pill off" id="alarmBadge">해제됨</span>
      </div>
      <div class="alarm-form">
        <div class="time-input-wrap">
          <label for="alarmTime">알람 시각</label>
          <input type="time" id="alarmTime" value="07:00">
        </div>
        <div class="btn-row">
          <button type="button" class="btn btn-primary" onclick="setAlarm(true)">알람 설정</button>
          <button type="button" class="btn btn-danger" onclick="setAlarm(false)">알람 해제</button>
        </div>
      </div>
    </div>

    <div class="card">
      <div class="card-title"><span>장치 제어</span></div>
      <div class="control-list">
        <div class="control-row">
          <div class="control-info">
            <span class="control-name">정각 알림</span>
            <span class="control-sub" id="chimeText">상태 확인 중</span>
          </div>
          <label class="switch">
            <input type="checkbox" id="chimeToggle" onchange="toggleChime(this.checked)">
            <span class="slider"></span>
          </label>
        </div>

        <div class="control-row">
          <div class="control-info">
            <span class="control-name">LCD 백라이트</span>
            <span class="control-sub" id="backlightText">상태 확인 중</span>
          </div>
          <label class="switch">
            <input type="checkbox" id="backlightToggle" onchange="toggleBacklight(this.checked)">
            <span class="slider"></span>
          </label>
        </div>

        <button type="button" class="btn btn-secondary" id="beepBtn" onclick="testBeep()">부저 테스트</button>
      </div>
    </div>

    <div class="card">
      <div class="card-title"><span>사용 설명 도움말</span></div>
      <div class="help-list">
        <div class="help-item">
          <div class="help-title">실시간 상태 확인</div>
          <div class="help-desc">현재 시각과 온도·습도가 1초마다 자동으로 갱신됩니다. 상단 배지에서 NTP 동기화 여부와 연결 상태를 확인할 수 있습니다.</div>
        </div>
        <div class="help-item">
          <div class="help-title">알람 시간 설정</div>
          <div class="help-desc">원하는 시/분을 선택한 뒤 <b>알람 설정</b>을 누르면 해당 시각에 부저가 울립니다. <b>알람 해제</b>를 누르면 예약이 꺼지고 울리던 알람도 즉시 멈춥니다.</div>
        </div>
        <div class="help-item">
          <div class="help-title">정각 알림 ON/OFF</div>
          <div class="help-desc">스위치를 켜 두면 매시 정각(00분 00초)마다 짧은 알림음이 울립니다.</div>
        </div>
        <div class="help-item">
          <div class="help-title">LCD 백라이트</div>
          <div class="help-desc">시계 본체 LCD 화면의 백라이트를 웹에서 원격으로 켜거나 끌 수 있습니다.</div>
        </div>
        <div class="help-item">
          <div class="help-title">부저 테스트</div>
          <div class="help-desc">부저 테스트 버튼을 누르면 짧은 테스트 비프음이 울려 부저 동작 여부를 바로 확인할 수 있습니다.</div>
        </div>
      </div>
    </div>
  </div>

  <div class="toast" id="toast"></div>

  <script>
    let alarmInputInitialized = false;
    let isFetching = false;
    let pollTimer = null;
    let toastTimer = null;

    function pad2(n) {
      return String(n).padStart(2, '0');
    }

    function showToast(msg) {
      const el = document.getElementById('toast');
      el.textContent = msg;
      el.classList.add('show');
      clearTimeout(toastTimer);
      toastTimer = setTimeout(() => el.classList.remove('show'), 2200);
    }

    function applyStatus(data) {
      document.getElementById('clockTime').textContent = data.time;
      document.getElementById('tempVal').textContent = data.temp + '°C';
      document.getElementById('humiVal').textContent = data.humi + '%';

      const dot = document.getElementById('connDot');
      dot.classList.remove('offline');

      const syncBadge = document.getElementById('syncBadge');
      if (data.synced) {
        syncBadge.textContent = 'NTP 동기화';
        syncBadge.classList.remove('warn');
      } else {
        syncBadge.textContent = '오프라인 시계';
        syncBadge.classList.add('warn');
      }

      const chimeToggle = document.getElementById('chimeToggle');
      chimeToggle.checked = !!data.buzzerEnabled;
      document.getElementById('chimeText').textContent = data.buzzerEnabled ? '매시 정각에 울림' : '꺼짐';

      const blToggle = document.getElementById('backlightToggle');
      blToggle.checked = !!data.lcdBacklight;
      document.getElementById('backlightText').textContent = data.lcdBacklight ? '켜짐' : '꺼짐';

      const alarmBadge = document.getElementById('alarmBadge');
      const hhmm = pad2(data.alarmHour) + ':' + pad2(data.alarmMin);
      if (data.alarmEnabled) {
        alarmBadge.textContent = 'ON · ' + hhmm;
        alarmBadge.className = 'alarm-pill on';
      } else {
        alarmBadge.textContent = '해제됨';
        alarmBadge.className = 'alarm-pill off';
      }

      const alarmInput = document.getElementById('alarmTime');
      if (!alarmInputInitialized) {
        alarmInput.value = hhmm;
        alarmInputInitialized = true;
      }
    }

    async function fetchStatus() {
      if (isFetching) return;
      isFetching = true;
      try {
        const res = await fetch('/api/status', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const data = await res.json();
        applyStatus(data);
      } catch (e) {
        document.getElementById('connDot').classList.add('offline');
        const syncBadge = document.getElementById('syncBadge');
        syncBadge.textContent = '연결 끊김';
        syncBadge.classList.add('warn');
      } finally {
        isFetching = false;
      }
    }

    function schedulePoll() {
      clearTimeout(pollTimer);
      pollTimer = setTimeout(async () => {
        await fetchStatus();
        schedulePoll();
      }, 1000);
    }

    async function toggleChime(enabled) {
      try {
        const res = await fetch('/api/chime?enabled=' + (enabled ? '1' : '0'), { method: 'POST' });
        const data = await res.json();
        applyStatus(data);
        showToast(data.buzzerEnabled ? '정각 알림이 켜졌습니다' : '정각 알림이 꺼졌습니다');
      } catch (e) {
        showToast('정각 알림 변경 실패');
        fetchStatus();
      }
    }

    async function toggleBacklight(enabled) {
      try {
        const res = await fetch('/api/backlight?enabled=' + (enabled ? '1' : '0'), { method: 'POST' });
        const data = await res.json();
        applyStatus(data);
        showToast(data.lcdBacklight ? 'LCD 백라이트가 켜졌습니다' : 'LCD 백라이트가 꺼졌습니다');
      } catch (e) {
        showToast('백라이트 제어 실패');
        fetchStatus();
      }
    }

    async function testBeep() {
      const btn = document.getElementById('beepBtn');
      btn.disabled = true;
      try {
        await fetch('/api/beep', { method: 'POST' });
        showToast('부저 테스트 알림을 울렸습니다');
      } catch (e) {
        showToast('부저 테스트 실패');
      } finally {
        setTimeout(() => { btn.disabled = false; }, 400);
      }
    }

    async function setAlarm(enable) {
      const val = document.getElementById('alarmTime').value || '07:00';
      const parts = val.split(':');
      const h = parseInt(parts[0], 10);
      const m = parseInt(parts[1], 10);
      if (isNaN(h) || isNaN(m)) {
        showToast('올바른 시간을 입력하세요');
        return;
      }
      try {
        const url = `/api/alarm?enabled=${enable ? '1' : '0'}&hour=${h}&min=${m}`;
        const res = await fetch(url, { method: 'POST' });
        const data = await res.json();
        applyStatus(data);
        if (data.alarmEnabled) {
          showToast(`알람이 ${pad2(data.alarmHour)}:${pad2(data.alarmMin)}로 설정되었습니다`);
        } else {
          showToast('알람이 해제되었습니다');
        }
      } catch (e) {
        showToast('알람 설정 실패');
      }
    }

    document.addEventListener('visibilitychange', () => {
      if (!document.hidden) fetchStatus();
    });

    fetchStatus().then(schedulePoll);
  </script>
</body>
</html>
)rawliteral";

void sendStatusJson() {
  char json[256];
  snprintf(
      json, sizeof(json),
      "{\"time\":\"%02d:%02d:%02d\",\"hour\":%d,\"min\":%d,\"sec\":%d,"
      "\"temp\":%d,\"humi\":%d,\"buzzerEnabled\":%s,\"alarmEnabled\":%s,"
      "\"alarmHour\":%d,\"alarmMin\":%d,\"lcdBacklight\":%s,\"synced\":%s}",
      dispHour, dispMin, dispSec, dispHour, dispMin, dispSec, (int)temp,
      (int)humi, buzzerEnabled ? "true" : "false",
      alarmEnabled ? "true" : "false", alarmHour, alarmMin,
      lcdBacklight ? "true" : "false", timeSynced ? "true" : "false");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

// 웹페이지 화면 생성
void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleStatus() { sendStatusJson(); }

void handleChime() {
  if (server.hasArg("enabled")) {
    buzzerEnabled =
        (server.arg("enabled") == "1" || server.arg("enabled") == "true");
  } else {
    buzzerEnabled = !buzzerEnabled;
  }
  sendStatusJson();
}

void handleBacklight() {
  if (server.hasArg("enabled")) {
    lcdBacklight =
        (server.arg("enabled") == "1" || server.arg("enabled") == "true");
  } else {
    lcdBacklight = !lcdBacklight;
  }
  if (lcdBacklight) {
    lcd.backlight();
  } else {
    lcd.noBacklight();
  }
  sendStatusJson();
}

void handleAlarm() {
  if (server.hasArg("hour")) {
    int h = server.arg("hour").toInt();
    if (h >= 0 && h <= 23)
      alarmHour = h;
  }
  if (server.hasArg("min")) {
    int m = server.arg("min").toInt();
    if (m >= 0 && m <= 59)
      alarmMin = m;
  }
  if (server.hasArg("enabled")) {
    alarmEnabled =
        (server.arg("enabled") == "1" || server.arg("enabled") == "true");
  } else {
    alarmEnabled = true;
  }
  lastAlarmMinute = -1;
  if (!alarmEnabled) {
    alarmBeepsLeft = 0;
    noTone(BUZZER_PIN);
  }
  sendStatusJson();
}

void handleBeep() {
  tone(BUZZER_PIN, 1000, 300);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(D2, D1);
  lcd.init();
  lcd.backlight();
  dht.begin();

  // Wi-Fi/NTP 연결 전이나 실패 시 사용할 업로드 시간 초기화
  baseHour = (__TIME__[0] - '0') * 10 + (__TIME__[1] - '0');
  baseMin = (__TIME__[3] - '0') * 10 + (__TIME__[4] - '0');
  baseSec = (__TIME__[6] - '0') * 10 + (__TIME__[7] - '0');

  WiFi.disconnect(true);
  delay(200);
  WiFi.mode(WIFI_STA);

  Serial.println("Scanning nearby WiFi networks...");
  int n = WiFi.scanNetworks();
  if (n <= 0) {
    Serial.println("No WiFi networks found.");
  } else {
    Serial.printf("Found %d networks:\n", n);
    for (int i = 0; i < n; i++) {
      Serial.printf("%2d: %s (%d dBm, ch %d) %s\n", i + 1, WiFi.SSID(i).c_str(),
                    WiFi.RSSI(i), WiFi.channel(i),
                    WiFi.encryptionType(i) == ENC_TYPE_NONE ? "[Open]"
                                                            : "[Secured]");
    }
  }
  WiFi.scanDelete();

  WiFi.begin(ssid, password);

  lcd.setCursor(0, 0);
  lcd.print("WiFi Connecting ");

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 40) {
    delay(500);
    lcd.setCursor(retry % 16, 1);
    lcd.print(".");
    retry++;
  }

  lcd.clear();
  if (WiFi.status() == WL_CONNECTED) {
    configTime(9 * 3600, 0, "pool.ntp.org", "time.google.com",
               "kr.pool.ntp.org");

    lcd.setCursor(0, 0);
    lcd.print("WiFi Connected! ");
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP()); // 접속할 웹사이트 IP 표시
    Serial.print("Web Server IP: http://");
    Serial.println(WiFi.localIP());

    server.on("/", handleRoot);
    server.on("/api/status", handleStatus);
    server.on("/api/chime", handleChime);
    server.on("/api/backlight", handleBacklight);
    server.on("/api/alarm", handleAlarm);
    server.on("/api/beep", handleBeep);
    server.begin();

    tone(BUZZER_PIN, 1000, 200);
    delay(4000); // IP 주소를 볼 수 있도록 4초 대기
  } else {
    lcd.setCursor(0, 0);
    lcd.print("WiFi Failed:    ");
    lcd.setCursor(13, 0);
    lcd.print(WiFi.status());
    lcd.setCursor(0, 1);
    lcd.print("Offline Mode    ");
    tone(BUZZER_PIN, 400, 500);
    delay(2500);
  }
  lcd.clear();
}

void loop() {
  server.handleClient();

  if (alarmBeepsLeft > 0 && millis() - lastAlarmBeepMillis >= 350) {
    lastAlarmBeepMillis = millis();
    tone(BUZZER_PIN, 2000, 180);
    alarmBeepsLeft--;
  }

  if (millis() - prevMillis >= 1000) {
    prevMillis += 1000;

    // 오프라인 대비용 시간 1초 증가
    baseSec++;
    if (baseSec >= 60) {
      baseSec = 0;
      baseMin++;
      if (baseMin >= 60) {
        baseMin = 0;
        baseHour = (baseHour + 1) % 24;
      }
    }

    time_t now = time(nullptr);
    struct tm *timeinfo = localtime(&now);
    bool isSynced = (timeinfo->tm_year + 1900 >= 2025);
    timeSynced = isSynced;

    if (isSynced) {
      dispHour = timeinfo->tm_hour;
      dispMin = timeinfo->tm_min;
      dispSec = timeinfo->tm_sec;
    } else {
      dispHour = baseHour;
      dispMin = baseMin;
      dispSec = baseSec;
    }

    if (buzzerEnabled && dispMin == 0 && dispSec == 0 && dispHour != lastHour) {
      lastHour = dispHour;
      tone(BUZZER_PIN, 1500, 500);
    }

    int currentMinute = dispHour * 60 + dispMin;
    if (alarmEnabled && dispHour == alarmHour && dispMin == alarmMin &&
        dispSec < 2 && lastAlarmMinute != currentMinute) {
      lastAlarmMinute = currentMinute;
      tone(BUZZER_PIN, 2000, 180);
      alarmBeepsLeft = 5;
      lastAlarmBeepMillis = millis();
    }
    if (lastAlarmMinute != -1 && lastAlarmMinute != currentMinute) {
      lastAlarmMinute = -1;
    }

    if (dispSec % 2 == 0) {
      float h = dht.readHumidity();
      float t = dht.readTemperature();
      if (!isnan(h) && !isnan(t)) {
        humi = h;
        temp = t;
      }
    }

    lcd.setCursor(0, 0);
    char timeBuf[17];
    sprintf(timeBuf, "Time  %02d:%02d:%02d  ", dispHour, dispMin, dispSec);
    lcd.print(timeBuf);

    lcd.setCursor(0, 1);
    char envBuf[17];
    sprintf(envBuf, "T:%2dC   H:%2d%%   ", (int)temp, (int)humi);
    lcd.print(envBuf);
  }
}