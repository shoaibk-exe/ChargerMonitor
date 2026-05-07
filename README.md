# ⚡ ChargerMonitor

> **Never lose your work to a dead battery again.**  
> A tiny, zero-dependency Windows background app that instantly alerts you the moment your charger is unplugged.

<p align="center">
  <img src="assets/logo.png" width="120" alt="ChargerMonitor Logo" />
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Windows%2010%2F11-0078D4?style=flat-square&logo=windows" />
  <img src="https://img.shields.io/badge/language-C%2B%2B%20Win32-00599C?style=flat-square&logo=cplusplus" />
  <img src="https://img.shields.io/badge/size-~170%20KB-brightgreen?style=flat-square" />
  <img src="https://img.shields.io/badge/dependencies-none-brightgreen?style=flat-square" />
  <img src="https://img.shields.io/badge/license-MIT-blue?style=flat-square" />
</p>

---

## 😤 The Problem

You're deep in work, charger accidentally gets unplugged, and 10 minutes later your laptop dies — taking your unsaved progress with it. Windows has no built-in instant alert for charger disconnection. The default battery warnings only appear when you're already critically low.

**ChargerMonitor fixes this.** The moment your charger is pulled, you hear a sound and see a popup. Instantly.

---

## ✨ Features

| Feature | Detail |
|---|---|
| ⚡ **Instant detection** | Uses `WM_POWERBROADCAST` — a direct Windows OS event, fires in milliseconds |
| 🔔 **Sound alert** | Descending alarm beeps the moment charger is disconnected |
| 💬 **Popup notification** | Windows balloon tip showing current battery percentage |
| 🔌 **Reconnect alert** | Pleasant ascending tone when charger is plugged back in |
| 🪫 **Low battery warning** | Extra alert when battery drops to ≤ 20% |
| 🚀 **Auto-start** | Registers itself in Windows registry on first launch — starts with every boot |
| 👻 **Truly invisible** | No window, no console, no taskbar entry — only visible in Task Manager |
| 🖱️ **Tray icon** | Sits in system tray; right-click → Exit to stop |
| 🔒 **Single instance** | Safe to double-click again — second instance exits silently |
| 📦 **Zero dependencies** | Pure Win32 C++ — no Python, no .NET, no runtime to install |

---

## 🚀 Installation

### Option A — Download & Run (Recommended)

1. Go to the [**Releases**](../../releases/latest) page
2. Download `ChargerMonitor.exe`
3. Double-click it once

That's it. It starts running immediately and will **auto-start on every reboot** — no configuration needed.

### Option B — Build from Source

**Requirements:** MinGW-w64 (on Windows or Linux)

```bash
# Clone the repo
git clone https://github.com/YOUR_USERNAME/ChargerMonitor.git
cd ChargerMonitor

# Compile (Linux cross-compile)
x86_64-w64-mingw32-windres resource.rc -O coff -o resource.res
x86_64-w64-mingw32-g++ -O2 -mwindows -static -static-libgcc -static-libstdc++ \
  -o ChargerMonitor.exe charger_monitor.cpp resource.res \
  -lshell32 -luser32 -ladvapi32 -lkernel32

# Compile (Windows with MinGW)
windres resource.rc -O coff -o resource.res
g++ -O2 -mwindows -static -o ChargerMonitor.exe charger_monitor.cpp resource.res \
  -lshell32 -luser32 -ladvapi32 -lkernel32
```

---

## 🛑 How to Exit / Uninstall

**To stop for now:**  
Right-click the tray icon (bottom-right of taskbar) → **Exit**  
This also removes it from Windows startup automatically.

**To fully remove:**  
Just delete `ChargerMonitor.exe`. No installers, no registry leftovers after exit.

---

## 🔧 How It Works

```
Windows OS
    │
    │  AC power status changes
    │  (charger plugged/unplugged)
    ▼
WM_POWERBROADCAST  ◄── instant OS message, no polling delay
    │
    ├── Charger removed?  →  Alarm beeps + warning popup
    ├── Charger connected? →  Pleasant beeps + info popup
    └── Battery ≤ 20%?    →  Urgent beeps + critical popup
```

- Runs as a **message-only hidden window** (`HWND_MESSAGE`) — no visible window, no taskbar entry
- Auto-registers via `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` — **no admin rights needed**
- Fallback 2-second poll runs alongside `WM_POWERBROADCAST` to catch any edge cases
- Named mutex ensures only one instance runs at a time

---

## 📁 Project Structure

```
ChargerMonitor/
├── charger_monitor.cpp   # Full source — pure Win32 C++
├── resource.rc           # Embeds the icon into the exe
├── assets/
│   └── logo.png          # App icon (transparent background)
├── ChargerMonitor.exe    # Pre-built binary (see Releases)
└── README.md
```

---

## 🖥️ System Requirements

- Windows 10 or Windows 11
- A laptop with a battery (desktop PCs without a battery are not supported)
- No other dependencies

---

## 📜 License

MIT License — free to use, modify, and distribute. See [LICENSE](LICENSE) for details.

---

## 🤝 Contributing

Pull requests are welcome! Some ideas for improvements:
- Customizable beep patterns / volume
- Settings GUI (system tray menu)
- Custom notification sounds (WAV file support)
- Battery percentage threshold configuration

---

<p align="center">Made because this problem is genuinely frustrating 😤</p>
