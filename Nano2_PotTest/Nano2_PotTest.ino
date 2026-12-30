// ==========================================
// 硬體接線提醒 (Wiring Note)
// ==========================================
// 1. 可變電阻（10K）三腳：左腳 -> 5V，中腳 -> A0，右腳 -> GND
// 2. 【重要】Nano2 GND 必須與可變電阻 GND 共地（同板供電時本來就共地）
// 3. A0 讀值範圍 0~1023，對應 0V~5V（實際端點可能略小於 0/1023）

// ==========================================
// 系統參數設定區 (硬體規格與測試參數改這裡即可)
// ==========================================
const int POT_PIN = A0;                          // 可變電阻中腳接到 A0
const unsigned long PRINT_INTERVAL_MS = 50;      // 序列埠輸出間隔（毫秒，越小曲線越滑順）
const int SAMPLE_COUNT = 10;                     // 平均採樣次數，降低抖動
const bool PLOTTER_MODE = false;                  // true=Serial Plotter 純數字輸出；false=文字除錯輸出

// ==========================================
// 主程式區 (你的業務邏輯寫在這裡)
// ==========================================
static unsigned long _lastPrintMs = 0;

void setup() {
  Serial.begin(9600);
  pinMode(POT_PIN, INPUT);  // A0 類比輸入（可省略，明確標示用途）

  // Plotter 模式不印文字，避免干擾數值曲線
  if (!PLOTTER_MODE) {
    Serial.println("Nano2 Pot Test Ready!");
    Serial.println("Wiring: VR middle -> A0, sides -> 5V/GND");
    Serial.println("Commands: '?' print once");
  }
}

void loop() {
  unsigned long now = millis();

  // 定時輸出目前讀值
  if (now - _lastPrintMs >= PRINT_INTERVAL_MS) {
    _lastPrintMs = now;
    printPotValue();
  }

  // --- 序列埠指令測試 ---
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == '?') {
      printPotValue();
    } else if (cmd == '\n' || cmd == '\r') {
      // 忽略換行符號
    } else if (!PLOTTER_MODE) {
      Serial.print("[POT] Unknown command: ");
      Serial.println(cmd);
    }
  }
}

// 讀取可變電阻並輸出 raw / 平均值 / 電壓估算
void printPotValue() {
  int raw = analogRead(POT_PIN);

  // 簡單平均濾波，減少機械抖動造成的跳動
  long sum = 0;
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    sum += analogRead(POT_PIN);
    delay(2);  // 短暫取樣間隔（僅測試用，正式邏輯避免阻塞）
  }
  int avg = (int)(sum / SAMPLE_COUNT);

  if (PLOTTER_MODE) {
    // Serial Plotter 格式：純數字，兩條線用 Tab 分隔（raw / avg）
    Serial.print(raw);
    Serial.print('\t');
    Serial.println(avg);
  } else {
    float voltage = avg * (5.0 / 1023.0);
    Serial.print("[POT] raw=");
    Serial.print(raw);
    Serial.print(" avg=");
    Serial.print(avg);
    Serial.print(" voltage=");
    Serial.print(voltage, 2);
    Serial.println("V");
  }
}
