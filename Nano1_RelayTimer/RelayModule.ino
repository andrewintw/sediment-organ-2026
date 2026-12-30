// ==========================================
// 繼電器控制模組 (Relay Controller Module)
// 可直接複製至其他 Arduino 專案使用
// ==========================================

// 模組內部私有狀態變數 (加上 static 避免與其他檔案變數名稱衝突)
static int _relayPin = -1;
static uint8_t _relayOnLevel = HIGH;
static uint8_t _relayOffLevel = LOW;
static bool _relayIsOn = false;
static bool _relayAutoOff = false;
static unsigned long _relayStartTime = 0;
static unsigned long _relayDuration = 0;

// 1. 初始化繼電器（傳入控制腳位與觸發極性：true=高電位觸發, false=低電位觸發）
void relayInit(int pin, bool activeHigh) {
  _relayPin = pin;
  _relayOnLevel = activeHigh ? HIGH : LOW;
  _relayOffLevel = activeHigh ? LOW : HIGH;

  digitalWrite(_relayPin, _relayOffLevel);  // 先寫入「關閉電位」，防止開機瞬間誤觸發
  pinMode(_relayPin, OUTPUT);
  _relayIsOn = false;
  _relayAutoOff = false;
}

// 2. 定時導通（輸入秒數，時間到自動關閉）
void relayTurnOnFor(unsigned long durationSeconds) {
  if (_relayPin < 0) return;
  digitalWrite(_relayPin, _relayOnLevel);
  _relayIsOn = true;
  _relayAutoOff = true;
  _relayStartTime = millis();
  const unsigned long maxSeconds = 4294967UL;  // 防止 durationSeconds * 1000UL 溢位
  if (durationSeconds > maxSeconds) durationSeconds = maxSeconds;
  _relayDuration = durationSeconds * 1000UL;  // 自動轉換為毫秒並防溢位
}

// 3. 持續導通（不自動關閉，直到呼叫 relayTurnOff）
void relayTurnOn() {
  if (_relayPin < 0) return;
  digitalWrite(_relayPin, _relayOnLevel);
  _relayIsOn = true;
  _relayAutoOff = false;
}

// 4. 立即關閉繼電器
void relayTurnOff() {
  if (_relayPin < 0) return;
  digitalWrite(_relayPin, _relayOffLevel);
  _relayIsOn = false;
  _relayAutoOff = false;
}

// 5. 查詢目前是否正在運作（回傳 true 代表 ON，false 代表 OFF）
bool isRelayOn() {
  return _relayIsOn;
}

// 6. 查詢距離自動關閉還剩幾秒（未啟動定時則回傳 0）
unsigned long getRelayRemainingSeconds() {
  if (!_relayIsOn || !_relayAutoOff) return 0;
  unsigned long elapsed = millis() - _relayStartTime;
  if (elapsed >= _relayDuration) return 0;
  return (_relayDuration - elapsed) / 1000UL;
}

// 7. 狀態更新守護函式（請務必放在 loop() 最上方，不可用 delay 阻塞）
void relayUpdate() {
  if (_relayIsOn && _relayAutoOff) {
    if (millis() - _relayStartTime >= _relayDuration) {
      relayTurnOff();
      Serial.println("[Relay] Timeout reached, auto-turned OFF.");
    }
  }
}