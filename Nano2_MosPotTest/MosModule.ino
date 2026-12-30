// ==========================================
// MOS 控制模組 (MOS PWM Controller Module)
// 可直接複製至其他 Arduino 專案使用
// ==========================================

// 模組內部私有狀態變數（加上 static 避免與其他檔案變數名稱衝突）
static int _mosPin = -1;
static bool _mosReady = false;
static bool _mosActiveHigh = true;
static uint8_t _mosDuty = 0;
static uint8_t _mosTargetDuty = 0;
static uint8_t _mosBreatheMin = 0;
static uint8_t _mosBreatheMax = 255;
static uint8_t _mosBreatheStep = 5;
static unsigned long _mosBreatheInterval = 30;
static unsigned long _mosLastUpdate = 0;
static bool _mosBreatheEnabled = false;
static bool _mosBreatheRising = true;

// 依觸發極性輸出 PWM（active-low 時會反相）
static void _mosWrite(uint8_t duty) {
  uint8_t out = _mosActiveHigh ? duty : (uint8_t)(255 - duty);
  analogWrite(_mosPin, out);
  _mosDuty = duty;
}

// 1. 初始化 MOS 控制腳位（activeHigh=true 代表 PWM 高電位導通，符合 XY-MOS 常見設定）
void mosInit(int pin, bool activeHigh) {
  _mosPin = pin;
  _mosActiveHigh = activeHigh;
  pinMode(_mosPin, OUTPUT);
  _mosDuty = 0;
  _mosTargetDuty = 0;
  _mosBreatheEnabled = false;
  _mosBreatheRising = true;
  _mosLastUpdate = millis();
  _mosWrite(0);  // 先輸出關閉狀態，避免開機瞬間誤導通
  _mosReady = true;
}

// 2. 直接設定 PWM duty（0~255，0=關，255=全開）
void mosSetDuty(uint8_t duty) {
  if (!_mosReady) return;
  _mosBreatheEnabled = false;
  _mosTargetDuty = duty;
  _mosWrite(duty);
}

// 3. 立即關閉輸出
void mosTurnOff() {
  if (!_mosReady) return;
  _mosBreatheEnabled = false;
  _mosTargetDuty = 0;
  _mosWrite(0);
}

// 4. 全開輸出
void mosTurnOn() {
  if (!_mosReady) return;
  _mosBreatheEnabled = false;
  _mosTargetDuty = 255;
  _mosWrite(255);
}

// 5. 設定呼吸燈參數（min/max 為 duty 範圍，step 為每次變化量，intervalMs 為更新間隔）
void mosSetBreathe(uint8_t minDuty, uint8_t maxDuty, uint8_t step, unsigned long intervalMs) {
  if (!_mosReady) return;
  if (maxDuty < minDuty) {
    uint8_t t = minDuty;
    minDuty = maxDuty;
    maxDuty = t;
  }
  _mosBreatheMin = minDuty;
  _mosBreatheMax = maxDuty;
  _mosBreatheStep = (step == 0) ? 1 : step;
  _mosBreatheInterval = (intervalMs == 0) ? 1 : intervalMs;
}

// 6. 啟動呼吸效果（非阻塞，需在 loop 中持續呼叫 mosUpdate）
void mosStartBreathe() {
  if (!_mosReady) return;
  _mosBreatheEnabled = true;
  _mosBreatheRising = true;
  _mosTargetDuty = _mosBreatheMin;
  _mosLastUpdate = millis();
  _mosWrite(_mosTargetDuty);
}

// 7. 停止呼吸效果（保留目前 duty）
void mosStopBreathe() {
  _mosBreatheEnabled = false;
}

// 8. 查詢目前 duty（0~255）
uint8_t getMosDuty() {
  return _mosDuty;
}

// 9. 查詢是否處於呼吸模式
bool isMosBreathing() {
  return _mosBreatheEnabled;
}

// 10. 狀態更新守護函式（請務必放在 loop() 最上方，不可用 delay 阻塞）
void mosUpdate() {
  if (!_mosReady || !_mosBreatheEnabled) return;
  unsigned long now = millis();
  if (now - _mosLastUpdate < _mosBreatheInterval) return;
  _mosLastUpdate = now;

  if (_mosBreatheRising) {
    uint16_t next = (uint16_t)_mosTargetDuty + _mosBreatheStep;
    if (next >= _mosBreatheMax) {
      _mosTargetDuty = _mosBreatheMax;
      _mosBreatheRising = false;
    } else {
      _mosTargetDuty = (uint8_t)next;
    }
  } else {
    int next = (int)_mosTargetDuty - _mosBreatheStep;
    if (next <= _mosBreatheMin) {
      _mosTargetDuty = _mosBreatheMin;
      _mosBreatheRising = true;
    } else {
      _mosTargetDuty = (uint8_t)next;
    }
  }

  _mosWrite(_mosTargetDuty);
}
