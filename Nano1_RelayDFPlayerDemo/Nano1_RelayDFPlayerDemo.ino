// ==========================================
// 硬體接線提醒 (Wiring Note)
// ==========================================
// [Relay]
// 1. 【重要】Arduino Nano1 GND 必須與 Relay GND (DC-) 共地連接，否則控制訊號無效
// 2. Nano1 D4 腳位 -> Relay IN (SIG)
// 3. 獨立 5V 電源正極 -> Relay DC+；獨立 5V 電源負極 -> Relay DC- (與 Nano1 GND 共地)
//
// [DFPlayer]
// 4. Nano1 D9 (RX) <- DFPlayer TX
// 5. Nano1 D10 (TX) -> 1kΩ 電阻 -> DFPlayer RX
// 6. DFPlayer VCC/GND 接 5V/GND；與 Nano1 共地
// 7. SD 卡 FAT32，檔案放 /mp3/0001_xxx.mp3（前 4 碼數字）

// ==========================================
// 系統參數設定區 (硬體規格與測試參數改這裡即可)
// ==========================================
const int RELAY_PIN = 4;              // D4 控制繼電器
const bool RELAY_ACTIVE_HIGH = true;  // 觸發電位設定：true = 高電位觸發 (HIGH=ON)

const int DF_RX_PIN = 9;       // Nano D9 接 DFPlayer TX
const int DF_TX_PIN = 10;      // Nano D10 接 DFPlayer RX
const uint8_t DF_VOLUME = 22;  // DFPlayer 音量 (0 ~ 30)

// Demo 流程參數設定
const unsigned long DEMO_STEP1_MS = 20000;  // 階段 1：Relay ON + 第 1 首持續時間（毫秒）
const unsigned long DEMO_STEP2_MS = 20000;  // 階段 2：Relay OFF + 第 2 首持續時間（毫秒）
const bool DEMO_LOOP = false;               // true = 兩段無限循環；false = 開機執行一次後停止

// ==========================================
// 主程式區 (你的業務邏輯寫在這裡)
// ==========================================
static char _inputBuf[32];
static uint8_t _inputLen = 0;

// Demo 狀態機
enum DemoState {
  DEMO_IDLE,
  DEMO_STEP1,  // Relay ON + 播放第 1 首
  DEMO_STEP2   // Relay OFF + 播放第 2 首
};
static DemoState _demoState = DEMO_IDLE;
static unsigned long _demoStepStartMs = 0;

void setup() {
  Serial.begin(9600);

  // 初始化繼電器（傳入腳位與觸發極性設定，預設關閉）
  relayInit(RELAY_PIN, RELAY_ACTIVE_HIGH);

  // 等待 DFPlayer 硬體上電與 SD 卡掛載完成（關鍵！）
  delay(1500);

  // 初始化 DFPlayer（失敗不阻塞，讓 relay 仍可獨立測試）
  bool mp3Ready = mp3Init(DF_RX_PIN, DF_TX_PIN, DF_VOLUME);
  if (!mp3Ready) {
    Serial.println("[System] DFPlayer not ready, relay control still available.");
  }

  Serial.print("System Ready (Relay trigger: ");
  Serial.print(RELAY_ACTIVE_HIGH ? "ACTIVE HIGH" : "ACTIVE LOW");
  Serial.println(")");
  printHelp();

  // 等音量設定指令穩定後再開始播放第一首
  delay(200);
  startDemo();
}

void loop() {
  relayUpdate();  // 必須持續呼叫，負責在背景檢查時間是否到了
  demoUpdate();   // 非阻塞更新 Demo 流程

  // 以非阻塞方式讀取一行指令（避免卡住 relayUpdate 與 demoUpdate）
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
      Serial.println("[System] Input too long, ignored.");
    }
  }
}

// ==========================================
// Demo 控制函式
// ==========================================
void startDemo() {
  Serial.println("[Demo] Start: Relay ON + Play Track 1");
  relayTurnOn();
  playTrack(1);
  _demoState = DEMO_STEP1;
  _demoStepStartMs = millis();
}

void demoUpdate() {
  if (_demoState == DEMO_IDLE) return;

  unsigned long now = millis();

  if (_demoState == DEMO_STEP1) {
    if (now - _demoStepStartMs >= DEMO_STEP1_MS) {
      Serial.println("[Demo] Step 2: Relay OFF + Play Track 2");
      relayTurnOff();
      playTrack(2);
      _demoState = DEMO_STEP2;
      _demoStepStartMs = now;
    }
  } else if (_demoState == DEMO_STEP2) {
    if (now - _demoStepStartMs >= DEMO_STEP2_MS) {
      if (DEMO_LOOP) {
        startDemo();
      } else {
        Serial.println("[Demo] Finished.");
        _demoState = DEMO_IDLE;
      }
    }
  }
}

// ==========================================
// 序列埠指令處理
// ==========================================
// 處理一行指令（格式：<target>:<action>）
void handleCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;

  // 全域狀態指令
  if (cmd == "?" || cmd.equalsIgnoreCase("status")) {
    printStatus();
    return;
  }

  // 重新觸發 Demo 指令
  if (cmd.equalsIgnoreCase("demo")) {
    startDemo();
    return;
  }

  int sep = cmd.indexOf(':');
  if (sep < 0) sep = cmd.indexOf(' ');  // 同時接受空白分隔
  if (sep < 0) {
    Serial.print("[System] Unknown command: ");
    Serial.println(cmd);
    printHelp();
    return;
  }

  String target = cmd.substring(0, sep);
  String action = cmd.substring(sep + 1);
  target.trim();
  action.trim();
  target.toLowerCase();
  action.toLowerCase();

  if (target == "relay") {
    if (action != "status" && action != "?") _demoState = DEMO_IDLE;
    handleRelayCommand(action);
  } else if (target == "player") {
    if (action != "status" && action != "?") _demoState = DEMO_IDLE;
    handlePlayerCommand(action);
  } else {
    Serial.print("[System] Unknown target: ");
    Serial.println(target);
    printHelp();
  }
}

// 處理 relay 指令：on / off / <seconds> / status
void handleRelayCommand(String action) {
  if (action == "on") {
    relayTurnOn();  // 持續導通，不自動關閉
    Serial.println("[Relay] Turned ON.");
    return;
  }

  if (action == "off") {
    relayTurnOff();  // 立即關閉
    Serial.println("[Relay] Turned OFF.");
    return;
  }

  if (action == "status" || action == "?") {
    printRelayStatus();
    return;
  }

  // 數字指令：導通 N 秒後自動關閉
  if (isNumberString(action)) {
    unsigned long seconds = strtoul(action.c_str(), NULL, 10);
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
  Serial.println(action);
}

// 處理 player 指令：play <n> / <n> / pause / resume / stop / vol <n> / status
void handlePlayerCommand(String action) {
  if (action == "pause") {
    pauseAudio();
    return;
  }
  if (action == "resume") {
    resumeAudio();
    return;
  }
  if (action == "stop") {
    stopAudio();
    return;
  }
  if (action == "status" || action == "?") {
    printPlayerStatus();
    return;
  }

  // play <n> 或 play:<n>
  if (action.startsWith("play")) {
    String arg = action.substring(4);
    arg.trim();
    if (arg.startsWith(":") || arg.startsWith(" ")) arg = arg.substring(1);
    arg.trim();
    if (isNumberString(arg)) {
      playTrack(arg.toInt());
    } else {
      Serial.println("[MP3] Usage: player:play <track>");
    }
    return;
  }

  // vol <n>
  if (action.startsWith("vol")) {
    String arg = action.substring(3);
    arg.trim();
    if (arg.startsWith(":") || arg.startsWith(" ")) arg = arg.substring(1);
    arg.trim();
    if (isNumberString(arg)) {
      setAudioVolume((uint8_t)constrain(arg.toInt(), 0, 30));
    } else {
      Serial.println("[MP3] Usage: player:vol <0-30>");
    }
    return;
  }

  // 純數字：視為播放指定曲目（player:1 / player:2）
  if (isNumberString(action)) {
    playTrack(action.toInt());
    return;
  }

  Serial.print("[MP3] Unknown command: ");
  Serial.println(action);
}

// 判斷字串是否為純數字
bool isNumberString(const String& s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

// 顯示 relay 狀態
void printRelayStatus() {
  if (isRelayOn()) {
    unsigned long remaining = getRelayRemainingSeconds();
    Serial.print("[Status] Relay ON");
    if (remaining > 0) {
      Serial.print(", remaining: ");
      Serial.print(remaining);
      Serial.println("s");
    } else {
      Serial.println(" (no auto-off)");
    }
  } else {
    Serial.println("[Status] Relay OFF");
  }
}

// 顯示 player 狀態
void printPlayerStatus() {
  Serial.print("[Status] Player ready=");
  Serial.print(isMp3Ready() ? "YES" : "NO");
  Serial.print(" track=");
  Serial.print(getCurrentTrack());
  Serial.print(" playing=");
  Serial.print(isMp3Playing() ? "YES" : "NO");
  Serial.print(" paused=");
  Serial.println(isMp3Paused() ? "YES" : "NO");
}

// 顯示整體狀態
void printStatus() {
  printRelayStatus();
  printPlayerStatus();
}

// 顯示可用指令
void printHelp() {
  Serial.println("Commands:");
  Serial.println("  demo                - run demo sequence");
  Serial.println("  relay:on            - relay ON");
  Serial.println("  relay:off           - relay OFF");
  Serial.println("  relay:<seconds>     - relay ON for N seconds");
  Serial.println("  relay:status        - show relay status");
  Serial.println("  player:play <n>     - play track (e.g. player:play 1)");
  Serial.println("  player:<n>          - play track (short form)");
  Serial.println("  player:pause        - pause");
  Serial.println("  player:resume       - resume");
  Serial.println("  player:stop         - stop");
  Serial.println("  player:vol <0-30>   - set volume");
  Serial.println("  player:status       - show player status");
  Serial.println("  status / ?          - show relay + player status");
}