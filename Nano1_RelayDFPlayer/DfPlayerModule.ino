#include <Arduino.h>
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// ==========================================
// DFPlayer MP3 播放控制模組 (Audio Controller Module)
// 可直接複製至其他 Arduino 專案使用
// ==========================================

// 模組內部私有狀態變數（加上 static 避免與其他檔案變數名稱衝突）
static SoftwareSerial* _mp3Serial = nullptr;
static DFRobotDFPlayerMini _mp3;
static bool _isReady = false;
static bool _isPlaying = false;
static bool _isPaused = false;
static int _currentTrack = 0;

// 1. 初始化 DFPlayer（傳入 Nano RX 腳位、TX 腳位與初始音量 0~30）
bool mp3Init(int rxPin, int txPin, uint8_t initVolume) {
  if (_mp3Serial == nullptr) {
    _mp3Serial = new SoftwareSerial(rxPin, txPin);
  }
  _mp3Serial->begin(9600);

  Serial.println("[MP3] Initializing DFPlayer...");

  // 關閉 ACK 檢查並將 doReset 設為 false，減少開機重複重置爆音
  if (!_mp3.begin(*_mp3Serial, /*isACK=*/false, /*doReset=*/false)) {
    Serial.println("[MP3] Init failed! Check wiring, GND, or SD card.");
    _isReady = false;
    return false;
  }

  _isReady = true;
  uint8_t safeVol = (initVolume > 30) ? 30 : initVolume;
  _mp3.volume(safeVol);

  Serial.print("[MP3] Initialized. Volume: ");
  Serial.println(safeVol);
  return true;
}

// 2. 指定曲目從頭播放（對應 /mp3 資料夾前 4 碼編號）
void playTrack(int trackNumber) {
  if (!_isReady) {
    Serial.println("[MP3] Not ready.");
    return;
  }
  _mp3.playMp3Folder(trackNumber);
  _currentTrack = trackNumber;
  _isPlaying = true;
  _isPaused = false;

  char trackBuf[8];
  snprintf(trackBuf, sizeof(trackBuf), "%04d", trackNumber);
  Serial.print("[MP3] Playing /mp3/");
  Serial.print(trackBuf);
  Serial.println("...");
}

// 3. 繼續播放（僅在暫停狀態時從斷點接續）
void resumeAudio() {
  if (!_isReady) {
    Serial.println("[MP3] Not ready.");
    return;
  }
  if (_isPaused) {
    _mp3.start();
    _isPaused = false;
    _isPlaying = true;
    Serial.print("[MP3] Resumed track ");
    Serial.println(_currentTrack);
  } else {
    Serial.println("[MP3] Not paused, cannot resume.");
  }
}

// 4. 暫停播放（保留目前進度）
void pauseAudio() {
  if (!_isReady) {
    Serial.println("[MP3] Not ready.");
    return;
  }
  if (_isPlaying && !_isPaused) {
    _mp3.pause();
    _isPaused = true;
    Serial.print("[MP3] Paused track ");
    Serial.println(_currentTrack);
  } else {
    Serial.println("[MP3] Not playing, cannot pause.");
  }
}

// 5. 停止播放（徹底結束並重置進度）
void stopAudio() {
  if (!_isReady) {
    Serial.println("[MP3] Not ready.");
    return;
  }
  _mp3.stop();
  _isPlaying = false;
  _isPaused = false;
  _currentTrack = 0;
  Serial.println("[MP3] Stopped.");
}

// 6. 動態調整音量（0 ~ 30）
void setAudioVolume(uint8_t vol) {
  if (!_isReady) {
    Serial.println("[MP3] Not ready.");
    return;
  }
  uint8_t safeVol = (vol > 30) ? 30 : vol;
  _mp3.volume(safeVol);
  Serial.print("[MP3] Volume set to ");
  Serial.println(safeVol);
}

// 7. 查詢 DFPlayer 是否初始化成功
bool isMp3Ready() {
  return _isReady;
}

// 8. 查詢目前曲目編號（0 代表未播放/已停止）
int getCurrentTrack() {
  return _currentTrack;
}

// 9. 查詢是否正在播放
bool isMp3Playing() {
  return _isPlaying && !_isPaused;
}

// 10. 查詢是否暫停中
bool isMp3Paused() {
  return _isPaused;
}
