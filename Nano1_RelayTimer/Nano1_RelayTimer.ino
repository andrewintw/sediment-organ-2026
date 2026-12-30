// ==========================================
// 硬體接線提醒 (Wiring Note)
// ==========================================
// 1. 【重要】Arduino Nano1 的 GND 必須與 Relay 的 GND (DC-) 共地連接，否則控制訊號無效
// 2. Nano1 D4 腳位 -> Relay IN (SIG)
// 3. 獨立 5V 電源正極 -> Relay DC+；獨立 5V 電源負極 -> Relay DC- (與 Nano1 GND 共地)

// ==========================================
// 系統參數設定區 (硬體規格與測試時間改這裡即可)
// ==========================================
const int RELAY_PIN = 4;              // D4 控制腳位
const bool RELAY_ACTIVE_HIGH = true;  // 觸發電位設定：true = 高電位觸發 (HIGH=ON)，false = 低電位觸發 (LOW=ON)

// ==========================================
// 主程式區 (你的業務邏輯寫在這裡)
// ==========================================
static char _inputBuf[16];
static uint8_t _inputLen = 0;

void setup() {
  Serial.begin(9600);

  // 初始化繼電器（傳入腳位與觸發極性設定，預設關閉）
  relayInit(RELAY_PIN, RELAY_ACTIVE_HIGH);

  Serial.print("System Ready (Trigger Mode: ");
  Serial.print(RELAY_ACTIVE_HIGH ? "ACTIVE HIGH" : "ACTIVE LOW");
  Serial.println(")");
  Serial.println("Commands: 'on' = ON, 'off' = OFF, <number> = ON for N seconds, '?' = status");
}

void loop() {
  relayUpdate();  // 必須持續呼叫，負責在背景檢查時間是否到了

  // 以非阻塞方式讀取一行指令（避免卡住 relayUpdate）
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      _inputBuf[_inputLen] = '\0';
      if (_inputLen > 0) {
        handleCommand(String(_inputBuf));
      }
      _inputLen = 0;
    } else if (_inputLen < sizeof(_inputBuf) - 1) {
      _inputBuf[_inputLen++] = c;
    } else {
      // 輸入過長，丟棄本次緩衝
      _inputLen = 0;
      Serial.println("[Relay] Input too long, ignored.");
    }
  }
}

// 處理一行指令：on/off/數字秒數/?
void handleCommand(String cmd) {
  cmd.trim();
  String lower = cmd;
  lower.toLowerCase();

  if (lower == "on") {
    relayTurnOn();  // 持續導通，不自動關閉
    Serial.println("[Relay] Turned ON.");
    return;
  }

  if (lower == "off") {
    relayTurnOff();  // 立即關閉
    Serial.println("[Relay] Turned OFF.");
    return;
  }

  if (lower == "?") {
    if (isRelayOn()) {
      unsigned long remaining = getRelayRemainingSeconds();
      Serial.print("[Status] ON");
      if (remaining > 0) {
        Serial.print(", remaining: ");
        Serial.print(remaining);
        Serial.println("s");
      } else {
        Serial.println(" (no auto-off)");
      }
    } else {
      Serial.println("[Status] OFF");
    }
    return;
  }

  // 數字指令：導通 N 秒後自動關閉
  bool isNumber = cmd.length() > 0;
  for (unsigned int i = 0; i < cmd.length(); i++) {
    if (!isDigit(cmd.charAt(i))) {
      isNumber = false;
      break;
    }
  }

  if (isNumber) {
    unsigned long seconds = strtoul(cmd.c_str(), NULL, 10);
    if (seconds == 0) {
      relayTurnOff();  // 0 秒視為關閉
      Serial.println("[Relay] 0s -> Turned OFF.");
    } else {
      relayTurnOnFor(seconds);
      Serial.print("[Relay] Turned ON for ");
      Serial.print(seconds);
      Serial.println("s.");
    }
    return;
  }

  Serial.print("[Relay] Unknown command: ");
  Serial.println(cmd);
}