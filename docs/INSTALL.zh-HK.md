# USB 安裝及首次設定

[English](INSTALL.md) · [主頁](../README.zh-HK.md)

> **實驗性 DIY 改裝，請自行承擔風險。** 呢個項目需要拆機、焊接同改動原裝低壓電路，唔係即插即用套件，亦未完成獨立硬件驗證。改裝有機會永久損壞時鐘或影響保養。落手前要自行核對 PCB 版本、接線、訊號隔離同供電；唔肯定點樣安全進行就停手，切勿拆開火牛或改市電部分。本項目與 IKEA 無關。

**巴士到站時間只支援城巴，未支援九巴等其他營辦商。**

**呢個版本未支援嘅功能：** 原裝實體按鈕同蜂鳴器（beeper／buzzer）並無接駁到 ESP32，亦唔受新韌體控制，暫時冇 ESP32 控制嘅聲響鬧鐘、貪睡掣或者實體模式切換；請用本地網頁控制。原控制器同蜂鳴器可能仍然相連，所以原裝鬧鐘或開機聲有機會獨立響起。原裝室內感溫感濕器亦未整合，診斷頁嘅模擬感測器唔係真實讀數。

## 方法一：網頁 USB 安裝器（新手推薦）

需要電腦版 Chrome 或 Edge、支援數據傳輸嘅 USB 線，以及指定規格 ESP32-S3 開發板。唔需要 Arduino IDE 或編譯源碼。

1. 完全斷開 IKEA 火牛、電池同原板接線。只接 ESP32 嘅 USB-to-UART 插口。
2. 打開已解壓嘅獨立安裝器套件。未發佈到 GitHub Pages 前，可以開 Terminal，進入包含 index.html 嘅資料夾，執行：

       python3 -m http.server 8000 --bind 127.0.0.1

   喺 Chrome 或 Edge 開啟 http://localhost:8000。唔好直接雙擊 HTML 檔案。Windows 可用 Python 嘅對應指令。
3. 核對 16 MB Flash、8 MB OPI PSRAM，剔選確認框。**全新安裝會完全清除裝置原有韌體、Wi-Fi、密碼及設定。** 必要時先作私人備份。
4. 按 Connect & install，再揀正確嘅 ESP32 serial port，選 Install 並確認。完成前唔好拔線。關閉安裝視窗。
5. 前往首次設定頁，按 Read device codes，揀同一 USB 序列埠。呢個頁面只係本地讀取兩組獨立密碼，唔會上載或儲存。請自己安全保管，唔好截圖分享。

如果未見到序列埠，確認 USB 線可傳數據，關閉 Arduino Serial Monitor 或其他 serial 工具，按開發板說明進入 BOOT 模式或重啟。

## 方法二：用 esptool

下載完整 first-flash.bin 及 SHA256SUMS.txt，核對雜湊值，先確認型號及容量。對於已有個人設定嘅裝置，必須先私人備份；以下方法會清除全部 Flash。

Mac / Linux Terminal：

    python3 -m venv .venv
    source .venv/bin/activate
    python -m pip install esptool==5.3.1
    python -m serial.tools.list_ports
    python -m esptool --chip esp32s3 --port PORT --baud 115200 flash-id
    python -m esptool --chip esp32s3 --port PORT --baud 115200 erase-flash
    python -m esptool --chip esp32s3 --port PORT --baud 115200 write-flash 0x0 kortlinje-1.0.0-rc.1-first-flash.bin

將 PORT 改成實際序列埠。Windows 可用相應虛擬環境 Scripts 啟動指令及 COM port。Mac 可用 shasum -a 256 檔案名核對校驗值。裝置容量唔符就停低，唔好亂改 offset。

## 首次連接
1. 使用安裝器嘅首次設定頁讀取密碼；或者 USB Serial Monitor 開 115200 baud，選 Newline，再輸入 SHOW CODES。
2. 用 Setup Wi-Fi password 加入 IKEA-Clock-Setup。
3. 打開 http://192.168.4.1（或序列埠報告嘅設定網址），用 admin 及 Web password 登入。
4. Settings 輸入屋企 Wi-Fi 名稱及密碼，儲存並重啟。連返家用 Wi-Fi，開 http://ikea-clock.local（或實際 LAN IP）。
5. [設定巴士路線及時段](CONFIGURATION.zh-HK.md)。

## 日後更新
已經使用公開版嘅時鐘，可以入 Tools > Firmware update，上載 **OTA app image**（-ota.bin）。唔可以上載完整 first-flash.bin。由舊私人版轉去公開版就用乾淨 USB 安裝，唔好將個人設定保留入發佈版本。管理頁係本地 HTTP，唔好開放俾互聯網。

呢版只係候選版，尚未完成獨立裝置 USB 實測，唔應當作穩定版發佈。
