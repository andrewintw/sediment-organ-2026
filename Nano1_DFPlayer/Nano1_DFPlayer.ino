// ==========================================
// 硬體接線提醒 (Wiring Note)
// ==========================================
// 1. 【重要】Nano GND、DFPlayer GND、PAM8403 GND (power- / G) 與獨立 5V 負極必須全部共地
// 2. UART 通訊：
//    - Nano D9  (RX) <- DFPlayer TX (第 3 腳)
//    - Nano D10 (TX) -> 串接 1kΩ 電阻 -> DFPlayer RX (第 2 腳)
// 3. 音頻與功放接線：
//    - DFPlayer DAC_L / DAC_R -> PAM8403 input L / R；DFPlayer GND -> PAM8403 G
//    - 獨立 5V 正極 -> DFPlayer VCC 與 PAM8403 power +
//    - PAM8403 lout+/- 與 rout+/- -> 分別接兩顆 4Ω 3W 喇叭 (負極不可接 GND)

// ==========================================
// SD 卡檔案規範與模組限制說明 (SD Card Rules & Limitations)
// ==========================================
// 1. 檔案系統與目錄結構：
//    - SD 卡須格式化為 FAT32（建議 32GB 以內），音訊建議為 44.1kHz 立體聲 MP3。
//    - 根目錄下必須建立小寫 "mp3" 資料夾，例如：
//      /mp3/0001_test.mp3
//      /mp3/0002_yaya_2019.mp3
// 2. 檔名規則（搭配 playMp3Folder() 使用）：
//    - 檔名前 4 個字元必須為 4 位數數字（0001 ~ 3000），後方可接英文說明文字。
//    - 使用 /mp3 資料夾時，晶片會嚴格比對「前 4 碼數字」播放，不受檔案複製寫入先後順序影響。
//    - （註：若直接放 SD 卡根目錄並用 play()，則會依檔案複製進去的物理順序編號，極易錯亂，故不採用。）
// 3. 功能限制（DFPlayer 無法做到的事）：
//    - 【無法讀取檔名清單】DFPlayer 為純硬體解碼器，無法透過 UART 回傳 SD 卡內的檔名文字或目錄列表。
//    - 【無法直接用字串指定播放】不能傳入 "test.mp3" 播放，必須在程式中預先建立 enum 編號對照表。
//    - 【播完狀態偵測】若未接 BUSY 硬體腳位且關閉 ACK，程式無法自動得知曲目何時自然播放結束。

// ==========================================
// 參數與曲目編號設定區
// ==========================================
const int RX_PIN = 9;       // Nano D9 接 DFPlayer TX
const int TX_PIN = 10;      // Nano D10 接 DFPlayer RX
const uint8_t VOLUME = 22;  // DFPlayer DAC 輸出音量 (0 ~ 30，搭配 PAM8403 旋鈕微調)

// 曲目編號對照表 (對應 /mp3 資料夾檔名前 4 碼)
enum AudioTrack {
  TRACK_TEST = 1,      // 對應 /mp3/0001_test.mp3
  TRACK_YAYA_2019 = 2  // 對應 /mp3/0002_yaya_2019.mp3
};

// ==========================================
// 主程式區
// ==========================================
void setup() {
  Serial.begin(9600);

  // 初始化 DFPlayer 模組（傳入 RX 腳位、TX 腳位、初始音量）
  if (!mp3Init(RX_PIN, TX_PIN, VOLUME)) {
    while (true)
      ;  // 初始化失敗則停在這裡
  }

  Serial.println("DFPlayer Ready! Commands:");
  Serial.println("  '1' : Play /mp3/0001_test.mp3");
  Serial.println("  '2' : Play /mp3/0002_yaya_2019.mp3");
  Serial.println("  'p' : Pause");
  Serial.println("  'r' : Resume from pause");
  Serial.println("  '0' or 's' : Stop");
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    if (cmd == '1') {
      playTrack(TRACK_TEST);  // 播放 0001_test.mp3
    } else if (cmd == '2') {
      playTrack(TRACK_YAYA_2019);  // 播放 0002_yaya_2019.mp3
    } else if (cmd == 'p') {
      pauseAudio();  // 暫停
    } else if (cmd == 'r') {
      resumeAudio();  // 從暫停處繼續
    } else if (cmd == '0' || cmd == 's') {
      stopAudio();  // 停止
    }
  }
}