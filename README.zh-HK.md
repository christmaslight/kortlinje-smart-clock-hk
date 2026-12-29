# KORTLINJE 智能時鐘改裝計劃

**創作及韌體整合：San Ngan Photography**

[English README](README.md)

將 IKEA KORTLINJE LED 時鐘改裝成香港使用嘅 Wi-Fi 智能時鐘。v1.0.0-rc.1 係首個實驗性預發佈候選版。私人原型正常運作；公開版已成功編譯同通過電腦模擬測試，但未曾刷入實體裝置。

> **實驗性 DIY 改裝，請自行承擔風險。** 呢個項目需要拆機、焊接同改動原裝低壓電路，唔係即插即用套件，亦未完成獨立硬件驗證。改裝有機會永久損壞時鐘或影響保養。落手前要自行核對 PCB 版本、接線、訊號隔離同供電；唔肯定點樣安全進行就停手，切勿拆開火牛或改市電部分。本項目與 IKEA 無關。

![完成改裝嘅時鐘，顯示時間](docs/photos/clock-mode.jpg)

*當時已運作嘅原型，攝影：San Ngan Photography。並非公開候選版嘅獨立測試結果。*

## 點樣將原裝鐘變成智能鐘？

<details>
<summary>睇兩張改裝原理圖</summary>

![智能鐘點樣運作](docs/01-how-it-works.png)

![改裝前後對照](docs/02-before-and-after.png)

</details>

[六條控制訊號接線圖](docs/04-wiring-reference.png) 係接線對照，唔係已核實嘅焊盤定位圖。

特別多謝 [VIPnytt](https://github.com/VIPnytt/Kortlinje) 分享之前嘅 KORTLINJE 改裝及 LED mapping，仲有 [RevSpace 討論區](https://forum.revspace.nl/t/ikea-kortlinje-klok-hacken/1129) 嘅 CH23、Atoomnet、Juerd 等人分享拆機、晶片腳位、datasheet 同顯示屏排列嘅研究。以上係參考資料，並非官方認可。

## 功能
- 香港時間同步、加粗 12 小時制、AM/PM 及每秒閃動冒號。
- 自訂最多三條城巴路線及巴士站，顯示每條線最近一班預計到站時間；可設定返工時段。
- 香港天文台天氣、溫度、相對濕度；Open-Meteo 區域降雨預測。
- 日間天氣及抽象動畫各約一半，夜間較柔和動畫；亮度預設日間 6、夜間 2、凌晨 1 點後 1，全部可調。
- 本地網頁設定、畫面預覽、測試、受密碼保護嘅 OTA 韌體更新。
- 冇中央帳戶、遙控雲端服務、分析或遙測。

![時鐘顯示抽象方格動畫](docs/photos/ambient-mode.jpg)

## 目前限制

**巴士到站時間只支援城巴。** 暫未支援九巴、其他營辦商或其他地區嘅巴士。

**呢個版本未支援嘅功能：** 原裝實體按鈕同蜂鳴器（beeper／buzzer）並無接駁到 ESP32，亦唔受新韌體控制，暫時冇 ESP32 控制嘅聲響鬧鐘、貪睡掣或者實體模式切換；請用本地網頁控制。原控制器同蜂鳴器可能仍然相連，所以原裝鬧鐘或開機聲有機會獨立響起。原裝室內感溫感濕器亦未整合，診斷頁嘅模擬感測器唔係真實讀數。

## 由邊度開始？

[下載 RC1 預編譯韌體及安裝工具](https://github.com/christmaslight/kortlinje-smart-clock-hk/releases/tag/v1.0.0-rc.1)。首次安裝請使用 first-flash；OTA 檔案只供已安裝相容韌體嘅裝置使用。先閱讀硬件及安裝指南。
[一頁 A4 接線參考圖（可列印）](docs/kortlinje-wiring-reference.zh-HK.pdf) · [香港購物清單及淘寶搜尋詞](docs/SHOPPING.zh-HK.md)

1. [硬件改裝步驟（實驗版）](docs/visual-hardware/README.zh-HK.md) 及 [硬件接線概要](docs/HARDWARE.zh-HK.md)
2. [USB 安裝及首次設定](docs/INSTALL.zh-HK.md) · [網頁 USB 安裝器](https://christmaslight.github.io/kortlinje-smart-clock-hk/)（毋須 Arduino IDE）
3. [時鐘、巴士及天氣設定](docs/CONFIGURATION.zh-HK.md)
4. [新手排難指南（廣東話）](docs/TROUBLESHOOTING.zh-HK.md)
5. [安全及私隱（英文）](docs/SECURITY.md)
6. [公開發佈前驗收清單（英文）](docs/RELEASE_CHECKLIST.md)

**支援硬件：** ESP32-S3 開發板（16 MB Flash、8 MB OPI PSRAM）、兩粒 74AHCT125、採用三粒 VK1640 驅動晶片嘅 KORTLINJE 電路板。其他規格未確認。呢個計劃需要實體焊接改裝，唔係單靠刷韌體就可以改裝原裝時鐘。

源碼及工具只係實驗性候選版，唔會主動招募測試者。項目公開後，願意自行承擔風險嘅改裝者可以喺 GitHub Issues 分享匿名化經驗；未有獨立硬件同驗收證據之前唔會標示為穩定版。未經確認唔好直接跟焊盤位置落手，亦唔好用其他人嘅時鐘完整 Flash 備份。原創部分採用 MIT 授權；第三方材料另按其授權，第三方授權及來源見附帶聲明。見 [LICENSE](LICENSE)、[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。資料來源：城巴有限公司及香港特別行政區政府（DATA.GOV.HK）、香港天文台、Open-Meteo（區域降雨預測；數據 CC BY 4.0，免費 API 只供非商業用途）。詳見 [第三方聲明](THIRD_PARTY_NOTICES.md)。本項目與 IKEA 無關。

## 日後可能加入（未有時間表）

RC1 功能已凍結。日後如確認電路及接線安全，可能加入：

- 利用原裝實體按鈕切換模式、貪睡或其他本地操作。
- 使用原裝蜂鳴器加入由 ESP32 控制嘅聲響鬧鐘。

以上並非已完成或承諾推出嘅功能；現時唔需要為呢兩項額外改裝硬件。
