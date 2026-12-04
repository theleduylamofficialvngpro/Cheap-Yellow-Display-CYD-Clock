<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:0ea5e9,100:6366f1&height=180&section=header&text=CYD%20Clock&fontSize=64&fontColor=ffffff&animation=fadeIn&fontAlignY=38&desc=Touch%20clock%20for%20the%20ESP32-2432S028%20%22Cheap%20Yellow%20Display%22&descSize=16&descAlignY=60" alt="🕒CYD Clock🕒"/>

**Wi‑Fi time · weather · dark/light themes · browser remote control · auto hotspot setup · RGB light**

<p>
<img src="https://img.shields.io/badge/ESP32-Arduino-0ea5e9?style=for-the-badge&logo=espressif&logoColor=white" alt="ESP32"/>
<img src="https://img.shields.io/badge/Display-320×240-6366f1?style=for-the-badge" alt="Display"/>
<img src="https://img.shields.io/badge/UI-LovyanGFX-f97316?style=for-the-badge" alt="LovyanGFX"/>
<img src="https://img.shields.io/badge/License-MIT-22c55e?style=for-the-badge" alt="MIT"/>
</p>

<p>
<img src="https://img.shields.io/badge/Weather-Open--Meteo-38bdf8?style=flat-square" alt="Open-Meteo"/>
<img src="https://img.shields.io/badge/Languages-EN%20%7C%20VI-f43f5e?style=flat-square" alt="Languages"/>
<img src="https://img.shields.io/badge/Themes-Dark%20%7C%20Light-0f172a?style=flat-square" alt="Themes"/>
<img src="https://img.shields.io/badge/Remote-Web%20UI-a855f7?style=flat-square" alt="Remote web"/>
<img src="https://img.shields.io/badge/PRs-welcome-22c55e?style=flat-square" alt="PRs welcome"/>
</p>

**English · [Tiếng Việt](#-tiếng-việt)**

<br/>

<!-- PHOTO: add docs/photo.jpg -->
<img src="docs/photo.jpg" alt="CYD Clock photo" width="640"/>


</div>

<br/>

## 🎬 Demo

<!-- VIDEO: add docs/video.mp4 (or drag a video into this README in the GitHub editor to embed it inline) -->

https://github.com/user-attachments/assets/0bf144ca-9520-494a-8e4a-1abfae44b37b

<br/>


## 📑 Contents

[Highlights](#-highlights) · [Features](#-features) · [Quick start](#-quick-start) · [Install .bin](#-install-the-bin-file-no-arduino-ide) · [Hardware](#-hardware) · [Remote web & hotspot](#️-remote-web--hotspot) · [Settings](#️-settings) · [Controls](#-controls) · [Troubleshooting](#️-troubleshooting) · [How it works](#-how-it-works) · [FAQ](#-faq) · [Roadmap](#️-roadmap) · [Contributing](#-contributing) · [License](#-license)

<br/>

## 🌟 Highlights

<table>
<tr>
<td align="center" width="25%">🕒<br/><b>Clock</b><br/><sub>Digital 7‑segment or analog, NTP synced</sub></td>
<td align="center" width="25%">⛅<br/><b>Weather</b><br/><sub>Live conditions, no API key</sub></td>
<td align="center" width="25%">🖥️<br/><b>Remote screen</b><br/><sub>See and touch the CYD from a browser</sub></td>
<td align="center" width="25%">📶<br/><b>Hotspot setup</b><br/><sub>No Wi‑Fi? It hosts its own</sub></td>
</tr>
<tr>
<td align="center">🌗<br/><b>Themes</b><br/><sub>Dark / Light + 8 accents</sub></td>
<td align="center">🔄<br/><b>Auto‑swipe</b><br/><sub>Pages rotate by themselves</sub></td>
<td align="center">💡<br/><b>RGB light</b><br/><sub>8 colors + rainbow</sub></td>
<td align="center">🌐<br/><b>Bilingual</b><br/><sub>English / Tiếng Việt</sub></td>
</tr>
</table>

<br/>

## ✨ Features

- **Clock** – big digital (7‑segment) or analog face, 12/24 h, optional seconds, automatic NTP sync, time‑zone setting
- **Weather** – current conditions, feels‑like, humidity, wind, today's high/low (Open‑Meteo, no API key). Automatic location by IP or search any city, °C / °F
- **Auto‑swipe screens** – pages switch by themselves (configurable) or by swiping / tapping
- **Dark / Light theme** and 8 accent colors, smooth page transitions
- **Remote desktop in the browser** – open the CYD's IP and see the screen live; click or drag to touch it
- **Hotspot setup** – with no Wi‑Fi the CYD hosts its own password‑protected network; join it, open `192.168.4.1`, pick your Wi‑Fi. Or use the on‑screen keyboard
- **RGB back light** – 8 colors + rainbow, adjustable level, one‑tap button on the home screen
- **Display fixes built in** – invert colors, flip screen, ILI9341 ↔ ST7789 driver switch, touch calibration per rotation
- Everything is saved in flash and survives reboots

<br/>

## ⚡ Quick start

```text
1. Install LovyanGFX (Arduino Library Manager)
2. Open CYD_Clock/CYD_Clock.ino
3. Board: ESP32 Dev Module · Partition: Huge APP (3MB No OTA)
4. Upload  →  tap the corners to calibrate  →  Settings → Wi‑Fi
5. Open http://<CYD IP> in your browser 🎉
```

<br/>

## 📥 Install the .bin file (no Arduino IDE)

Don't want to compile? Flash the ready‑made firmware straight from your browser.

**You need:** a CYD, a USB cable, and **Chrome or Edge** on a computer.

1. Download [`firmware/CYD_Clock_FULL_0x0.bin`](https://github.com/theleduylamofficialvngpro/Cheap-Yellow-Display-CYD-Clock/raw/main/firmware/CYD_Clock_FULL_0x0.bin) (or open the file and press the download button).
2. Plug the CYD in over USB.
3. Open the web flasher: **<https://espressif.github.io/esptool-js/>**
4. Click **Connect** and choose the CYD's serial port.
5. In the address box type **`0`** (that is `0x0`), then choose `CYD_Clock_FULL_0x0.bin`.
6. Click **Program** and wait until it reaches 100 %.
7. Press the **RESET** button on the board (or replug USB). The clock starts.

<details>
<summary><b>Flash from the command line instead</b></summary>

```bash
python -m pip install esptool
python -m esptool --chip esp32 --port COM5 --baud 460800 write_flash 0x0 CYD_Clock_FULL_0x0.bin
```

Replace `COM5` with your port (`/dev/ttyUSB0` on Linux, `/dev/cu.usbserial-*` on macOS).
</details>

<details>
<summary><b>Can't connect?</b></summary>

- Use a **data** USB cable (some cables only charge).
- Hold the **BOOT** button while the flasher says *Connecting…*, then release it.
- Close other programs that use the serial port (Arduino IDE serial monitor, etc.).
- Try a lower speed, such as 115200, in the flasher's baud setting.
</details>

> [!NOTE]
> Flashing replaces whatever is on the CYD. After the first start you may be asked to tap the screen corners (touch calibration) and set up Wi‑Fi again.
>
> **Build info:** ESP32 Arduino core 2.0.17 · LovyanGFX 1.3.1 · partition *Huge APP (3MB No OTA)* · flash at address `0x0`.

<br/>

## 🧰 Hardware

| Part | Notes |
|------|-------|
| ESP32‑2432S028 (CYD), 2.8" 320×240 | ILI9341 or ST7789 variant (switchable in Settings) |
| Touch | XPT2046 (resistive) |
| RGB LED | GPIO 4 (R), 16 (G), 17 (B), active‑low |
| Backlight | GPIO 21 (PWM) |

### 🚀 Install (Arduino IDE)

1. Install the **ESP32 board package** (Boards Manager → *esp32* by Espressif).
2. Install the library **LovyanGFX** (Library Manager).
3. Open `CYD_Clock/CYD_Clock.ino`.
4. Tools settings:

   | Setting | Value |
   |---|---|
   | Board | **ESP32 Dev Module** |
   | Partition Scheme | **Huge APP (3MB No OTA)** |
   | Flash Size | **4MB** |
   | Upload Speed | **921600** (460800 / 115200 if uploads fail) |

5. Upload. If it can't connect, hold **BOOT** while it says *Connecting…*.

> [!NOTE]
> The sketch folder name must match the file name (`CYD_Clock/CYD_Clock.ino`).

<br/>

## 🖥️ Remote web & hotspot

**Already on Wi‑Fi:** open `http://<CYD IP>` (shown in *Settings → Remote web*) or `http://cyd-clock.local`.

**No Wi‑Fi yet:** the CYD starts a hotspot and shows a setup page:

| | |
|---|---|
| Network | `CYD-Clock-XXXX` |
| Password | `cydclock` (change it in *Settings → Hotspot password*) |
| Address | `http://192.168.4.1` |

Hotspot modes: **Auto** (only when offline), **Always on**, **Off**. In Auto mode the hotspot turns itself off a few seconds after the CYD joins your Wi‑Fi.

The web page also shows Wi‑Fi status, signal, free memory and uptime, lets you scan and connect to networks, and has *Screenshot* and *Fullscreen* buttons.

> [!WARNING]
> The remote page has no login: anyone on the same Wi‑Fi can view and control the CYD. Turn it off in *Settings → Remote web* if you don't want that.

> [!TIP]
> Page won't open and Chrome says `ERR_NETWORK_ACCESS_DENIED`? A VPN, proxy or firewall is blocking the local network – turn it off or allow local access.

<br/>

## ⚙️ Settings

| Page | Options |
|---|---|
| 1 | Wi‑Fi · Time zone · Time format · Seconds · Clock face · Language |
| 2 | Brightness · Accent color · Theme · **RGB light** · **Light level** · Invert colors |
| 3 | Flip screen · Touch calibration · Units (°C/°F) · City · Auto‑switch · **Remote web** |
| 4 | **Hotspot** · **Hotspot password** · Restart · Display driver |

<br/>

## 🎨 Controls

| Action | Result |
|---|---|
| Tap the clock | switch digital / analog |
| Swipe or tap the page dots | next page (clock / weather / setup) |
| 💡 icon (header) | RGB light on / off |
| ⚙ icon | Settings |
| Tap the weather page | refresh now |

<br/>

## 🛠️ Troubleshooting

<details>
<summary><b>Screen upside down or colors inverted</b></summary>

Settings → *Flip screen* / *Invert colors*, or switch the display driver (ILI9341 ↔ ST7789).
</details>

<details>
<summary><b>Touch is off or mirrored</b></summary>

Settings → *Touch calibration* and tap the four corners. Calibration is stored separately for each rotation and driver.
</details>

<details>
<summary><b>Out of space when uploading</b></summary>

Choose the *Huge APP (3MB No OTA)* partition scheme.
</details>

<details>
<summary><b>Weather says "not found"</b></summary>

Set the city in Settings → City, or enable auto location.
</details>

<details>
<summary><b>Can't open the web page</b></summary>

Use the same Wi‑Fi as the CYD, type `http://` explicitly, and turn off VPN/proxy. Check that *Remote web* is On.
</details>

<br/>

## 🧱 How it works

```text
 UI draw calls ──► LovyanGFX ──► ILI9341 / ST7789 panel
        │
        └──► ring buffer (text ops) ──► /ops ──► browser <canvas> replay
                                            ▲
 browser pointer ──► /t?x&y&s ──────────────┘  (injected as a normal touch)
```

The UI is drawn with LovyanGFX. Every draw call is mirrored into a small ring buffer; the web page polls it and replays the same commands on a `<canvas>`, so the browser shows exactly what the display shows without sending images.

<br/>

## ❓ FAQ

**Does it need an API key?** No. Weather uses Open‑Meteo and location uses a free IP lookup.

**Does it work without internet?** The clock keeps running; time sync and weather need internet.

**Is it safe to expose to the internet?** No. Keep it on your home network.

**Which CYD versions work?** Both ILI9341 and ST7789 boards (choose in Settings).

<br/>

## 🗺️ Roadmap

- [x] Digital & analog clock
- [x] Weather, auto‑swipe, themes
- [x] Remote web + hotspot setup
- [x] RGB light
- [ ] Alarm / timer
- [ ] OTA firmware update
- [ ] Optional password for the web page

<br/>

## 🤝 Contributing

Issues and pull requests are welcome. If you tested another CYD variant, tell us what worked.

If you like the project, give it a ⭐ on GitHub!

<br/>

## 📄 License

MIT – see [LICENSE](LICENSE).

<br/>

---

## 🇻🇳 Tiếng Việt

**CYD Clock** là đồng hồ cảm ứng cho board ESP32‑2432S028 (Cheap Yellow Display).

**Tính năng:** đồng hồ số/kim, thời tiết hiện tại, tự lướt các màn hình, giao diện Tối/Sáng, điều khiển từ xa qua web (xem và chạm màn hình CYD trên trình duyệt), tự phát Wi‑Fi để cài mạng khi không có Wi‑Fi, đèn RGB phía sau, nhiều cài đặt.

**Cài đặt nhanh:**
1. Cài thư viện **LovyanGFX**.
2. Mở `CYD_Clock/CYD_Clock.ino`, chọn *ESP32 Dev Module*, Partition Scheme **Huge APP (3MB No OTA)**.
3. Nạp code, chạm 4 góc để hiệu chỉnh, rồi vào *Cài đặt → Wi‑Fi*.

**Nạp file .bin (không cần Arduino IDE):** tải `firmware/CYD_Clock_FULL_0x0.bin`, mở <https://espressif.github.io/esptool-js/> bằng Chrome/Edge, bấm *Connect*, điền địa chỉ `0`, chọn file `.bin`, bấm *Program*, xong thì bấm RESET trên board. Nếu không kết nối được, giữ nút **BOOT** khi thấy "Connecting…".

**Web từ xa:** khi CYD đã có Wi‑Fi, mở `http://<IP của CYD>` (xem trong *Cài đặt → Web điều khiển*). Khi chưa có mạng, CYD phát Wi‑Fi `CYD-Clock-XXXX`, mật khẩu `cydclock`, mở `http://192.168.4.1` để chọn Wi‑Fi.

> Trang web không có đăng nhập nên chỉ dùng trong mạng tin cậy; có thể tắt trong Cài đặt. Nếu trình duyệt báo `ERR_NETWORK_ACCESS_DENIED`, hãy tắt VPN.

<br/>

<div align="center">

**Made with ❤️ for the Cheap Yellow Display**

</div>
