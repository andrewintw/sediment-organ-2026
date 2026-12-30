# 模組測試程式（Organ 2026）

Arduino Nano 模組測試程式，供麵包板階段逐一驗證硬體。

## Nano1_DFPlayer/
- `Nano1_DFPlayer.ino`：主程式；Serial 指令播放/暫停/繼續/停止（`1`/`2`/`p`/`r`/`0`/`s`）。
- `DfPlayerModule.ino`：DFPlayer Mini 控制模組（SoftwareSerial RX=D9/TX=D10，`/mp3` 資料夾 4 碼檔名播放、音量控制）。

## Nano1_RelayTimer/
- `Nano1_RelayTimer.ino`：主程式；Serial 指令控制繼電器導通 N 秒或手動關閉（`1`/`0`/`?`）。
- `RelayModule.ino`：繼電器控制模組（初始化、定時導通、狀態查詢，`relayUpdate()` 非阻塞）。

## Nano1_RelayDFPlayer/
- `Nano1_RelayDFPlayer.ino`：Relay + DFPlayer 合併主程式；指令以 `target:action` 分離（如 `relay:on`、`relay:10`、`relay:status`、`player:play 1`、`player:stop`、`player:status`、`status`）。
- `RelayModule.ino`：繼電器控制模組（同 Nano1_RelayTimer）。
- `DfPlayerModule.ino`：DFPlayer 控制模組（同 Nano1_DFPlayer，init 失敗不阻塞）。

## Nano2_MosTest/
- `Nano2_MosTest.ino`：主程式；D5 PWM 控制 MOS（`0-255` 設 duty、`b` 呼吸、`s` 停止、`o`/`f`、`?`），可選 A0 調呼吸速度。
- `MosModule.ino`：MOS PWM 模組（duty 輸出、呼吸效果，`mosUpdate()` 非阻塞）。

## Nano2_PotTest/
- `Nano2_PotTest.ino`：可變電阻 A0 讀值測試；`PLOTTER_MODE=true` 輸出 `raw<TAB>avg` 供 Serial Plotter，`false` 輸出文字/電壓。

## Nano2_MosPotTest/
- `Nano2_MosPotTest.ino`：MOS + 可變電阻合併測試；`l`=A0 直接控 duty、`b`=A0 控呼吸速度、`0-255/o/f` 手動固定 duty、`?` 顯示說明。
- `MosModule.ino`：MOS PWM 模組（同 Nano2_MosTest）。
