// ==========================================
// 硬體接線提醒 (Wiring Note)
// ==========================================
// 1. Nano2 D5 -> 心臟板 J30 (Mos_D5) -> XY-MOS TRIG/PWM
// 2. 【重要】Nano2 GND 必須與心臟板 M2 控制地 / VIN- 共地，否則 PWM 無效
// 3. XY-MOS 為 low-side switch：OUT+ 常接 VIN+，OUT- 由 PWM 切換負端
// 4. 可變電阻（10K）三腳：左腳 -> 5V，中腳 -> A0，右腳 -> GND
// 5. 先用 5V 小 LED 負載驗證，再接氣泵/燈條；高功率負載請用獨立電源

// ==========================================
// 系統參數設定區 (硬體規格與測試參數改這裡即可)
// ==========================================
const int MOS_PIN = 5;              // D5 PWM 輸出腳位（Nano 支援 PWM）
const bool MOS_ACTIVE_HIGH = true;  // 觸發極性：true = HIGH/PWM 導通（XY-MOS 常見），false = 反相
const int POT_PIN = A0;             // 可變電阻中腳接到 A0

const uint8_t BREATHE_MIN_DUTY = 0;                // 呼吸最小亮度 (0~255)
const uint8_t BREATHE_MAX_DUTY = 255;              // 呼吸最大亮度 (0~255)
const uint8_t BREATHE_STEP = 20;                   // 每次更新變化量（越大越快）
const unsigned long BREATHE_INTERVAL_MIN_MS = 0;   // A0 最快時的呼吸間隔（毫秒）
const unsigned long BREATHE_INTERVAL_MAX_MS = 80;  // A0 最慢時的呼吸間隔（毫秒）
const unsigned long BREATHE_INTERVAL_DEFAULT_MS = 30;

const unsigned long PRINT_INTERVAL_MS = 50;  // 序列埠輸出間隔（毫秒）
const int SAMPLE_COUNT = 10;                 // A0 平均採樣次數，降低抖動

// 控制模式：LIVE=可變電阻直接控制 duty；BREATHE=可變電阻控制呼吸速度；MANUAL=手動指令固定 duty
enum ControlMode {
  MODE_LIVE,
  MODE_BREATHE,
  MODE_MANUAL
};

// ==========================================
// 主程式區 (你的業務邏輯寫在這裡)
// ==========================================
static unsigned long _lastPrintMs = 0;
static ControlMode _mode = MODE_BREATHE;  // 開機預設進入 BREATHE 呼吸模式
static bool _plotterMode = false;         // false=文字除錯輸出；true=Serial Plotter 純數字輸出

void setup() {
  Serial.begin(9600);
  pinMode(POT_PIN, INPUT);

  // 初始化 MOS 控制（傳入腳位與觸發極性，預設關閉）
  mosInit(MOS_PIN, MOS_ACTIVE_HIGH);
  mosSetBreathe(BREATHE_MIN_DUTY, BREATHE_MAX_DUTY, BREATHE_STEP, BREATHE_INTERVAL_DEFAULT_MS);
  mosStartBreathe();  // 開機即啟動呼吸效果

  // Plotter 模式不印文字，避免干擾數值曲線
  if (!_plotterMode) {
    printHelp();
  }
}

void loop() {
  mosUpdate();  // 必須持續呼叫，負責非阻塞呼吸效果更新（不可用 delay 阻塞）

  int potAvg = readPotAvg();

  // 依模式使用可變電阻 A0
  if (_mode == MODE_LIVE) {
    uint8_t duty = (uint8_t)map(potAvg, 0, 1023, 0, 255);
    mosSetDuty(duty);  // A0 直接控制 PWM duty
  } else if (_mode == MODE_BREATHE) {
    unsigned long interval = (unsigned long)map(potAvg, 0, 1023, BREATHE_INTERVAL_MIN_MS, BREATHE_INTERVAL_MAX_MS);
    mosSetBreathe(BREATHE_MIN_DUTY, BREATHE_MAX_DUTY, BREATHE_STEP, interval);  // A0 控制呼吸速度
    if (!isMosBreathing()) {
      mosStartBreathe();
    }
  }

  // 定時輸出狀態
  unsigned long now = millis();
  if (now - _lastPrintMs >= PRINT_INTERVAL_MS) {
    _lastPrintMs = now;
    printStatus(potAvg);
  }

  // --- 序列埠指令測試 ---
  if (Serial.available() > 0) {
    char cmd = Serial.peek();

    // 數字指令：手動設定 PWM duty（0~255）
    if (isDigit(cmd)) {
      int duty = 0;
      unsigned long t0 = millis();
      while (millis() - t0 < 100) {  // 最多等 100ms 收完整數字（避免 parseInt 1000ms 阻塞）
        if (Serial.available() == 0) continue;
        char c = Serial.peek();
        if (isDigit(c)) {
          duty = duty * 10 + (Serial.read() - '0');
          if (duty > 255) duty = 255;
          t0 = millis();
        } else {
          char tail = Serial.read();  // 吃掉 \r/\n 等非數字字元
          if (tail == '\n') break;
        }
      }
      duty = constrain(duty, 0, 255);
      _mode = MODE_MANUAL;
      mosSetDuty((uint8_t)duty);
      if (!_plotterMode) {
        Serial.print("[MOS] Manual duty set to ");
        Serial.print(duty);
        Serial.println("/255");
      }
      return;
    }

    cmd = Serial.read();
    handleCommand(cmd, potAvg);
  }
}

// 處理單字元指令
void handleCommand(char cmd, int potAvg) {
  if (cmd == 'l') {
    _mode = MODE_LIVE;
    if (!_plotterMode) Serial.println("[MODE] LIVE: pot controls duty");
  } else if (cmd == 'b') {
    _mode = MODE_BREATHE;
    mosStartBreathe();
    if (!_plotterMode) Serial.println("[MODE] BREATHE: pot controls speed");
  } else if (cmd == 's') {
    _mode = MODE_MANUAL;
    mosStopBreathe();
    if (!_plotterMode) {
      Serial.print("[MODE] MANUAL: breathe stopped. duty=");
      Serial.println(getMosDuty());
    }
  } else if (cmd == 'o') {
    _mode = MODE_MANUAL;
    mosTurnOn();
    if (!_plotterMode) Serial.println("[MOS] Fully ON.");
  } else if (cmd == 'f') {
    _mode = MODE_MANUAL;
    mosTurnOff();
    if (!_plotterMode) Serial.println("[MOS] Turned OFF.");
  } else if (cmd == 'p') {
    _plotterMode = !_plotterMode;  // 切換 Serial Plotter / 文字模式
    if (!_plotterMode) {
      Serial.println("[UI] Text mode");
      printHelp();
    }
  } else if (cmd == '?') {
    if (!_plotterMode) printHelp();
    printStatus(potAvg);
  } else if (cmd == '\n' || cmd == '\r') {
    // 忽略換行符號
  } else if (!_plotterMode) {
    Serial.print("[MOS] Unknown command: ");
    Serial.println(cmd);
  }
}

// 以滑動平均讀取可變電阻，避免 delay() 阻塞 mosUpdate()
int readPotAvg() {
  static int samples[SAMPLE_COUNT];
  static int index = 0;
  static long sum = 0;
  static int count = 0;

  int reading = analogRead(POT_PIN);
  if (count < SAMPLE_COUNT) {
    samples[index] = reading;
    sum += reading;
    count++;
  } else {
    sum -= samples[index];
    samples[index] = reading;
    sum += reading;
  }
  index = (index + 1) % SAMPLE_COUNT;
  return (int)(sum / count);
}

// 輸出目前狀態（Plotter 模式輸出純數字）
void printStatus(int potAvg) {
  if (_plotterMode) {
    // Serial Plotter 格式：pot / duty 兩條線
    Serial.print(potAvg);
    Serial.print('\t');
    Serial.println(getMosDuty());
    return;
  }

  Serial.print("[Status] mode=");
  Serial.print(modeName(_mode));
  Serial.print(" pot=");
  Serial.print(potAvg);
  Serial.print(" duty=");
  Serial.print(getMosDuty());
  Serial.print("/255 breathing=");
  Serial.println(isMosBreathing() ? "YES" : "NO");
}

// 模式名稱（供文字輸出使用）
const char* modeName(ControlMode mode) {
  switch (mode) {
    case MODE_LIVE: return "LIVE";
    case MODE_BREATHE: return "BREATHE";
    case MODE_MANUAL: return "MANUAL";
    default: return "UNKNOWN";
  }
}

// 顯示可用指令
void printHelp() {
  Serial.println("Nano2 MOS+Pot Test Ready!");
  Serial.println("Commands:");
  Serial.println("  'l'   : LIVE mode (pot controls duty)");
  Serial.println("  'b'   : BREATHE mode (pot controls speed)");
  Serial.println("  's'   : Stop breathe, keep duty (manual)");
  Serial.println("  0-255 : Manual duty (0=off, 255=full)");
  Serial.println("  'o'   : Fully ON");
  Serial.println("  'f'   : Turn OFF");
  Serial.println("  'p'   : Toggle Serial Plotter mode (pot<TAB>duty)");
  Serial.println("  '?'   : Help + status");
}