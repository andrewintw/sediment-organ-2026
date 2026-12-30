// ==========================================
// 硬體接線提醒 (Wiring Note)
// ==========================================
// 1. Nano2 D5 -> 心臟板 J30 (Mos_D5) -> XY-MOS TRIG/PWM
// 2. 【重要】Nano2 GND 必須與心臟板 M2 控制地 / VIN- 共地，否則 PWM 無效
// 3. XY-MOS 為 low-side switch：OUT+ 常接 VIN+，OUT- 由 PWM 切換負端
// 4. 先用 5V 小 LED 負載驗證，再接氣泵/燈條；高功率負載請用獨立電源
// 5. 若使用 A0 可變電阻調整呼吸速度：RV 中腳 -> A0，兩側腳 -> 5V / GND

// ==========================================
// 系統參數設定區 (硬體規格與測試參數改這裡即可)
// ==========================================
const int MOS_PIN = 5;                         // D5 PWM 輸出腳位（Nano 支援 PWM）
const bool MOS_ACTIVE_HIGH = true;             // 觸發極性：true = HIGH/PWM 導通（XY-MOS 常見），false = 反相
const int SPEED_POT_PIN = A0;                  // 可變電阻輸入腳位（用於調整呼吸速度）
const bool USE_SPEED_POT = false;              // 是否啟用 A0 可變電阻調整呼吸速度

const uint8_t BREATHE_MIN_DUTY = 0;            // 呼吸最小亮度 (0~255)
const uint8_t BREATHE_MAX_DUTY = 255;          // 呼吸最大亮度 (0~255)
const uint8_t BREATHE_STEP = 5;                // 每次更新變化量（越大越快）
const unsigned long BREATHE_INTERVAL_MS = 30;  // 預設更新間隔（毫秒，越小越快）

// ==========================================
// 主程式區 (你的業務邏輯寫在這裡)
// ==========================================
void setup() {
  Serial.begin(9600);

  // 初始化 MOS 控制（傳入腳位與觸發極性，預設關閉）
  mosInit(MOS_PIN, MOS_ACTIVE_HIGH);
  mosSetBreathe(BREATHE_MIN_DUTY, BREATHE_MAX_DUTY, BREATHE_STEP, BREATHE_INTERVAL_MS);

  Serial.println("Nano2 MOS Test Ready!");
  Serial.println("Commands:");
  Serial.println("  0-255 : Set PWM duty (0=off, 255=full)");
  Serial.println("  'b'   : Start breathe mode");
  Serial.println("  's'   : Stop breathe and keep current duty");
  Serial.println("  'o'   : Turn fully ON");
  Serial.println("  'f'   : Turn OFF");
  Serial.println("  '?'   : Print status");
}

void loop() {
  mosUpdate();  // 必須持續呼叫，負責非阻塞呼吸效果更新（不可用 delay 阻塞）

  // 若啟用可變電阻，動態調整呼吸速度
  if (USE_SPEED_POT && isMosBreathing()) {
    int pot = analogRead(SPEED_POT_PIN);
    unsigned long interval = map(pot, 0, 1023, 5, 80);  // 5~80ms，避免 0
    mosSetBreathe(BREATHE_MIN_DUTY, BREATHE_MAX_DUTY, BREATHE_STEP, interval);
  }

  // --- 序列埠指令測試 ---
  if (Serial.available() > 0) {
    char cmd = Serial.peek();

    // 數字指令：直接設定 PWM duty（0~255）
    if (isDigit(cmd)) {
      int duty = 0;
      unsigned long t0 = millis();
      while (millis() - t0 < 100) {  // 最多等 100ms 收完整數字（避免 parseInt timeout/時序問題）
        if (Serial.available() == 0) continue;
        char c = Serial.peek();
        if (isDigit(c)) {
          duty = duty * 10 + (Serial.read() - '0');
          if (duty > 255) duty = 255;
          t0 = millis();  // 收到數字就續等
        } else {
          char tail = Serial.read();  // 吃掉 \r/\n 等非數字字元
          if (tail == '\n') break;
        }
      }
      duty = constrain(duty, 0, 255);
      mosSetDuty((uint8_t)duty);
      Serial.print("[MOS] Duty set to ");
      Serial.print(duty);
      Serial.println("/255");
      return;
    }

    cmd = Serial.read();
    if (cmd == 'b') {
      mosStartBreathe();
      Serial.println("[MOS] Breathe mode started.");
    } else if (cmd == 's') {
      mosStopBreathe();
      Serial.print("[MOS] Breathe stopped. Duty=");
      Serial.println(getMosDuty());
    } else if (cmd == 'o') {
      mosTurnOn();
      Serial.println("[MOS] Fully ON.");
    } else if (cmd == 'f') {
      mosTurnOff();
      Serial.println("[MOS] Turned OFF.");
    } else if (cmd == '?') {
      Serial.print("[Status] duty=");
      Serial.print(getMosDuty());
      Serial.print("/255 breathing=");
      Serial.println(isMosBreathing() ? "YES" : "NO");
    } else if (cmd == '\n' || cmd == '\r') {
      // 忽略換行符號
    } else {
      Serial.print("[MOS] Unknown command: ");
      Serial.println(cmd);
    }
  }
}
