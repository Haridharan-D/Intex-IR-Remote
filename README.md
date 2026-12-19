# 📡 ESP32-Based Intex Smart TV IR Remote Learning, Replay and ESP-NOW Verification System

![Platform](https://img.shields.io/badge/Platform-ESP32-E7352C?logo=espressif&logoColor=white)
![Framework](https://img.shields.io/badge/Framework-Arduino-00979D?logo=arduino&logoColor=white)
![Language](https://img.shields.io/badge/Language-C%2B%2B%20%7C%20Python-3776AB?logo=python&logoColor=white)
![Protocol](https://img.shields.io/badge/IR-PulseDistance-6A5ACD)
![Wireless](https://img.shields.io/badge/Wireless-ESP--NOW-2E8B57)
![Status](https://img.shields.io/badge/Hardware%20Test-Pending-orange)

> **Project status:** Offline decoding and validation are complete. Generated firmware and the ESP-NOW integration have **not yet passed physical hardware testing.**

---

## 📌 Overview

This project captures infrared (IR) remote-control signals using an ESP32-S3 with a dedicated IR receiver, stores the decoded signals in a structured database, and replays them using an ESP32 and an IR transmitter module. An optional ESP-NOW link coordinates independent optical verification between the two boards.

The original IR signal source is a **physical Intex Smart TV remote**. All 53 button labels were captured experimentally from this remote; 49 mappings are unambiguous and four require targeted recapture. They are not generic or predefined IR codes. The current implementation is designed specifically for this captured remote. Future work may extend it to other TV and air-conditioner brands, but **universal compatibility is not claimed.**

### Key Results (Offline)

| Metric | Result |
|---|---|
| Button labels captured | **53** |
| IR frames independently validated by offline pulse decoding | **62** |
| Unambiguous button mappings ready for hardware testing | **49** |
| Ambiguous mappings requiring recapture | **4** (`1`, `4`, `INFO`, `HOME`) |
| Physical IR capture | Completed; captured remote data logged and decoded |
| Generated replay and ESP-NOW hardware validation | Pending |

---

## 🎯 Problem Statement

Universal IR remotes rely on large code libraries, and many devices use proprietary or undocumented encodings. A single-remote setup often needs a remote that is lost, broken, or never existed in a database. This project asks whether an inexpensive ESP32 can:

1. **Capture** the raw timing of each button press from a real remote,
2. **Decode** those timings into a reproducible code,
3. **Store** each mapping in a structured database, and
4. **Retransmit** the signal accurately enough to control the original device,

with a separate wireless path for verifying that transmissions actually occurred.

### Objectives

- Build a reliable IR capture pipeline for the Intex remote.
- Decode PulseDistance-modulated frames into 24-bit hexadecimal codes.
- Validate every captured frame offline before hardware use.
- Expose replay and capture through a simple serial command interface.
- Verify transmissions on a second ESP32 node over ESP-NOW.
- Document the process so the work is reproducible.

---

## 🏗️ System Architecture

```mermaid
flowchart LR
    R[Intex Smart TV Remote] -->|Infrared| RX[KY-022-type IR Receiver]
    RX -->|GPIO16| S3[ESP32-S3 Capture or Verifier]
    S3 -->|USB Serial| PC[Python Logger and Offline Decoder]
    PC --> DB[(IR Command Database)]
    DB -->|Generated C++ Table| ESP[ESP32 Transmitter]
    U[Serial Command] --> ESP
    ESP -->|GPIO4| TX[Driven IR Emitter Module]
    TX -->|Infrared Replay| TV[Intex Smart TV]
    TX -->|Infrared Replay| RX
    ESP -. ESP-NOW EXPECT .-> S3
    S3 -. READY and Verification Result .-> ESP
```

### Software Flow

```mermaid
sequenceDiagram
    participant U as User
    participant R as ESP32-S3 Capture
    participant P as Python Tools
    participant E as ESP32 Transmitter
    U->>R: Jump to button with G POWER
    U->>R: Press physical remote button
    R->>P: Labeled decode and raw pulse timings
    P->>P: Validate and generate command database
    U->>E: POWER
    E->>E: Look up command and send PulseDistance frame
```

The capture sketch and transmitter are separate programs. Captures are stored on the PC and converted to a firmware code table by the Python extractor; the transmitter does not learn new buttons directly at run time.

---

## 🔧 Hardware Components

| Component | Purpose | Details |
|---|---|---|
| ESP32 Dev Module | IR transmission and ESP-NOW controller | ESP32-WROOM-32-type board; detected chip ESP32-D0WD-V3 |
| ESP32-S3 Dev Module | IR capture and optional optical verifier | ESP32-S3, 8 MB embedded PSRAM reported by upload tool |
| Keyes KY-022-type IR receiver module | Demodulates remote signals | Three-pin module, powered at 3.3 V; exact receiver IC marking not established |
| Three-pin driven IR transmitter module | Replays infrared frames | IN, +5 V, GND; active-HIGH drive assumed, verify 3.3 V input compatibility |
| Intex Smart TV remote | Original signal source | Physical device used for all 53 button-label captures |
| USB cables and jumper wires | Power, serial communication and interconnects | Two independent USB-powered boards |

### GPIO Wiring

#### ESP32 — IR transmitter

| Module pin | ESP32 connection | Direction |
|---|---|---|
| IN | GPIO4 (D4) | Output from ESP32 |
| +5V | 5 V / VIN (if supplied at 5 V by USB) | Power |
| GND | GND | Ground |

#### ESP32-S3 — IR capture and verifier

| Module pin | ESP32-S3 connection | Direction |
|---|---|---|
| S / OUT | GPIO16 | Input to ESP32-S3 |
| VCC (middle pin) | 3.3 V | Power |
| − / GND | GND | Ground |

Each module shares ground with its own ESP32. The two boards do not require a wired interconnection for optical communication and ESP-NOW. Confirm the actual module pinout, supply limits and 3.3 V logic compatibility before applying power. Do not connect a 5 V signal directly to an ESP32 GPIO.

---

## 📡 IR Signal Capture and Decoding

### PulseDistance Modulation

PulseDistance encoding represents bits by the **spacing between pulses** rather than the pulse width. Each bit is a fixed mark followed by a gap whose length determines whether the bit is `0` or `1`. Because timing carries the data, the decoder must measure the mark and space durations accurately.

| Parameter | Captured / derived value |
|---|---:|
| Protocol classification | PulseDistance |
| Payload | 24 bits, LSB first |
| Header mark | 3,900–3,950 µs |
| Header space | 4,000–4,050 µs |
| Logic 0 | 500 µs mark + 1,000 µs space |
| Logic 1 | 500 µs mark + 2,000 µs space |
| Frame duration | Approximately 56.2–56.3 ms |
| Observed repeat gap | Approximately 9.05–9.10 ms |
| Configured repeat period | 65 ms, start-to-start |
| Carrier frequency | 38 kHz (assumed from the library's suggested send call; not measured) |

For example, the POWER command was captured as `0xAB054F` in two independent presses and their repeat frames.

### 24-Bit HEX Decoding

Each valid frame is decoded from its pulse-distance sequence into a **24-bit value (six hexadecimal digits)**. The decoder:

1. Records the raw mark/space durations from the receiver.
2. Checks the leader and frame length.
3. Classifies each gap as `0` or `1` against the measured thresholds.
4. Assembles the bits into a 24-bit HEX code.
5. Flags frames that fail any check as invalid instead of storing them.

The offline extractor in [tools/extract_codes.py](tools/extract_codes.py) uses these explicit checks:

| Check | Accepted condition |
|---|---|
| Frame format | 24 bits, LSB-first, PulseDistance |
| Mark and space count | 51 durations excluding the leading idle gap |
| Header mark and space | 3,400–4,500 µs each |
| Data and stop marks | 300–700 µs |
| Logic 0 space | 700–1,300 µs |
| Logic 1 space | 1,700–2,300 µs |
| Decision threshold | Space above 1,500 µs becomes bit 1 |
| Data integrity | Reconstructed value must equal logged HEX |

Duplicate labels or conflicting code values are flagged for recapture rather than enabled automatically.

### Retransmission

To replay a stored code, the ESP32 regenerates the pulse-distance sequence from the 24-bit HEX value and drives the IR LED with the same carrier and timing. Replay accuracy is confirmed only by hardware testing, which is still pending.

### Offline Validation

Before any hardware use, every captured frame is decoded offline with the Python tools:

- **62 frames** were independently validated.
- **49 mappings** were unambiguous and are ready for hardware testing.
- **4 mappings** (`1`, `4`, `INFO`, `HOME`) were ambiguous and must be recaptured.

---

## 📶 ESP-NOW Optical Verification

ESP-NOW provides a separate peer-to-peer wireless link, while infrared carries the actual TV command. The receiver decodes the optical signal independently and compares it with the expected value.

```mermaid
sequenceDiagram
    participant T as ESP32 Transmitter
    participant V as ESP32-S3 Verifier
    T->>V: ESP-NOW EXPECT (sequence, expected HEX)
    V->>T: ESP-NOW READY
    T->>V: IR PulseDistance frame
    V->>V: Decode 24-bit payload and compare
    V->>T: ESP-NOW MATCH, MISMATCH or NO_IR
```

| Parameter | Implementation |
|---|---|
| Wi-Fi mode | Station (WIFI_STA), channel 1 |
| Peer addressing | Two configurable 6-byte MAC addresses |
| Packet layout | 16 bytes: 32-bit sequence ID, expected value, actual value, one-byte type, three reserved bytes |
| Message types | EXPECT = 1, READY = 2, MATCH = 3, MISMATCH = 4, NO_IR = 5 |
| READY timeout | 1,500 ms |
| Delay after READY | 30 ms |
| Receiver capture window | 1,800 ms after arming |
| Verification reply timeout | 2,500 ms after IR sending |
| Link encryption | Disabled in prototype |

Enable `ENABLE_ESPNOW_VERIFICATION` in the transmitter sketch only after standalone IR replay works. Configure the opposite board's station MAC in each sketch's `verification_link.h`; real device MACs are deliberately omitted from the public source. Upload [RemoteVerifier.ino](firmware/RemoteVerifier/RemoteVerifier.ino) to the ESP32-S3 first.

> ⚠️ This optional feature has not been verified on physical hardware. MATCH indicates an independently received optical code equals the requested value, not that the TV acted on it. See [verification setup](docs/VERIFICATION.md).

---

## 📂 Repository Structure

```text
Intex-IR-Remote/
├── firmware/
│   ├── RemoteCapture/
│   │   └── RemoteCapture.ino
│   ├── RemoteTransmitter/
│   │   ├── RemoteTransmitter.ino
│   │   ├── remote_codes.h
│   │   └── verification_link.h
│   └── RemoteVerifier/
│       ├── RemoteVerifier.ino
│       └── verification_link.h
├── data/
│   ├── capture_log.txt
│   ├── captures.json
│   └── remote_codes.csv
├── tools/
│   ├── extract_codes.py
│   └── ir_logger.py
├── tests/
│   └── test_capture.py
├── docs/
│   ├── CAPTURE_REVIEW.md
│   ├── VERIFICATION.md
│   └── CLAUDE_README_PROMPT.md
├── .gitignore
├── requirements.txt
└── README.md
```

---

## 🚀 Installation and Firmware Upload

### Prerequisites

- Arduino IDE 2.x
- [ESP32 by Espressif Systems](https://github.com/espressif/arduino-esp32) board package **3.3.12** (version used during capture)
- [Arduino-IRremote](https://github.com/Arduino-IRremote/Arduino-IRremote) by Armin Joachimsmeyer (IRremote.hpp API; exact installed library version was not recorded)
- Python 3.x (Python 3.12 used during capture) and PySerial 3.5 via [requirements.txt](requirements.txt)

### 1. Download

Use **Code → Download ZIP** on the GitHub repository and extract it, or use **Code → HTTPS** to obtain its clone URL. Open a terminal in the extracted repository root.

```bash
python -m pip install -r requirements.txt
python -m unittest discover -s tests -v
```

### 2. Capture remote buttons

1. Open `firmware/RemoteCapture/RemoteCapture.ino` in Arduino IDE.
2. Choose **ESP32S3 Dev Module** and the connected receiver port (COM25 during original testing).
3. Upload the sketch and close Arduino Serial Monitor.
4. Run the logger from the repository root:

```powershell
python tools/ir_logger.py --port COM25 --output capture_session.txt
```

5. Press each physical button twice separately, wait for the output, then enter `N` to advance. Enter `Q` to finish logging.
6. To regenerate files for the original capture, run:

```bash
python tools/extract_codes.py
```

For a fresh complete capture, run `python tools/extract_codes.py capture_session.txt`. Use the targeted procedure in [Capture review](docs/CAPTURE_REVIEW.md) for the four ambiguous commands.

### 3. Replay IR commands

1. Open `firmware/RemoteTransmitter/RemoteTransmitter.ino`.
2. Select **ESP32 Dev Module**, and the transmitter port (COM27 in the original setup).
3. Upload with the generated `remote_codes.h` and supporting header in the same sketch folder.
4. Open Serial Monitor at 115200 baud and select **New Line**.
5. Enter `HELP` to list available commands or `POWER` to transmit the power code.

Keep ESP-NOW verification disabled until standalone replay is confirmed. COM numbers depend on the computer; substitute the actual port.

---

## 💻 Serial Command Examples

### Capture mode (ESP32-S3)

| Command | Function |
|---|---|
| N | Advance to next button |
| R | Repeat capture for the current button |
| G POWER | Jump to a named button |
| Q | Exit the Python logger |

### Replay mode (ESP32)

```text
HELP
POWER
T
VOL_UP
VOL_DOWN
MUTE
CH_UP
CH_DOWN
YOUTUBE
OK
```

Enter the button name directly; no SEND prefix is required. T is an alias for POWER. HELP, COMMANDS and ? display the full command list.

Illustrative output from the program (not hardware test evidence):

```text
COMMAND=POWER EXPECTED=0xAB054F
IR FRAME(S) SENT
```

The blocked buttons (`1`, `4`, `INFO`, `HOME`) produce `RECAPTURE REQUIRED - no IR sent`. See [remote_codes.csv](data/remote_codes.csv) for the complete dataset.

---

## 📊 Captured Data and Validation Results

| Category | Count |
|---|---|
| Button labels captured | 53 |
| Frames validated offline | 62 |
| Unambiguous mappings (ready for hardware test) | 49 |
| Ambiguous mappings (recapture required) | 4: `1`, `4`, `INFO`, `HOME` |
| Hardware replay tests | Not yet performed |
| ESP-NOW verification tests | Not yet performed |

**Ambiguous mappings:**

| Button | Recorded HEX | Issue |
|---|---|---|
| 1 | 0xD302CF | Duplicate of 4 |
| 4 | 0xD302CF | Duplicate of 1 |
| INFO | 0xC303CF | Conflicts with HOME |
| HOME | 0xC303CF / 0xEF010F | Two different captured values |

**Offline software tests:** Four tests passed: capture counts, ambiguous-button detection, known HEX values and rejection of corrupted raw timing data.

**Next step:** Recapture only the four ambiguous buttons using [the targeted recapture workflow](docs/CAPTURE_REVIEW.md), then test replay against the receiver and the TV.

---

## 🛠️ Troubleshooting

| Symptom | Possible Cause | Suggested Check |
|---|---|---|
| No frames captured | Receiver wiring or power | Confirm 3V3/GND and the data pin |
| Decoded HEX differs between presses | Timing jitter or noise | Recapture from 30–50 cm with short, separate presses |
| TV does not respond to replay | LED too weak or wrong polarity | Check drive polarity, module power, carrier assumption and replay timing |
| Ambiguous mapping | Duplicate or conflicting captured HEX values | Recapture the named button and regenerate the database |
| ESP-NOW no ACK | MAC address or channel mismatch | Check peer MAC and Wi-Fi channel |


---

## 🗺️ Future Improvements and Roadmap

- [ ] Recapture the four ambiguous mappings (`1`, `4`, `INFO`, `HOME`)
- [ ] Hardware replay validation of the 49 unambiguous mappings
- [ ] ESP-NOW optical verification on hardware
- [x] Offline decoder regression checks (four tests passed)
- [ ] Extend the database to other TV and air-conditioner brands, with per-device captures
- [ ] Add a web or mobile control interface
- [ ] Power optimization and enclosure design

---

## 👤 Author

**Haridharan D**: Electronics and Communication Engineering student

📧 dharidharan07@gmail.com · 🔗 [LinkedIn](https://www.linkedin.com/in/haridharan-d-6b3a31383/)


---

Independent educational project; not affiliated with Intex. The repository license has not yet been selected. Third-party libraries retain their respective licenses.
