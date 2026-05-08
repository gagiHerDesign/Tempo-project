# Tempo-project
This is an Aurduno project develop with PlatformIO.
# MotionBox

A 5-track motion-based music sequencer that turns body movement into music. Wave your hands, stomp your feet, and tap RFID tags to create beats — all visualized in a real-time grid sequencer running in your browser.

Built with ESP32, MPU6050 IMUs, FSR pressure sensors, and RC522 RFID reader. No DAW or plugins needed — just a browser and a USB cable.

## How It Works

MotionBox captures motion from sensors attached to your body and maps them to a BeepBox-style sequencer grid:

| Track | Sensor | Default Sound |
|-------|--------|---------------|
| Melody | Locked track (demo pattern or imported) | Triangle synth (D pentatonic) |
| Right Hand | MPU6050 IMU (I2C addr `0x69`) | Snare drum |
| Left Hand | MPU6050 IMU (I2C addr `0x68`) | Hi-hat |
| Left Foot | Force Sensitive Resistor (GPIO 36) | Kick drum |
| Right Foot | Force Sensitive Resistor (GPIO 39) | Bass tom |

Tap an RFID tag on the RC522 reader to switch **all tracks** to a different material sound:

| RFID Tag | UID | Sound Style |
|----------|-----|-------------|
| Glass | `04:81:E5:01:E0:49:03` | Bright, shimmery, long decay |
| Wood | `04:31:8D:01:A9:07:16` | Warm, muted, marimba-like |
| Metal | `04:31:9C:01:43:07:16` | Harsh, resonant, bell/gong-like |

You can also override each track's material individually using the dropdown menus in the sequencer.

## Hardware Requirements

- 1x ESP32 dev board
- 2x MPU6050 IMU modules
- 2x Force Sensitive Resistors (FSR 402 or similar)
- 1x RC522 RFID reader + RFID tags
- 2x 10kΩ resistors (pull-down for FSRs)
- Breadboard, jumper wires (100cm recommended for body-mounted sensors)
- USB cable (for serial connection to computer)

## Wiring

### IMUs (shared I2C bus)

Both IMUs connect to the same SDA/SCL lines. Different addresses are set via the AD0 pin.

| MPU6050 Pin | ESP32 Pin | Notes |
|-------------|-----------|-------|
| VCC | 3.3V | Both IMUs |
| GND | GND | Both IMUs |
| SDA | GPIO 21 | Both IMUs |
| SCL | GPIO 22 | Both IMUs |
| AD0 (Left Hand) | GND | Address = `0x68` |
| AD0 (Right Hand) | 3.3V | Address = `0x69` |

### FSRs

| FSR | ESP32 Pin | Notes |
|-----|-----------|-------|
| Left Foot | GPIO 36 | One leg to 3.3V, other to GPIO 36 + 10kΩ pull-down to GND |
| Right Foot | GPIO 39 | One leg to 3.3V, other to GPIO 39 + 10kΩ pull-down to GND |

### RC522 RFID Reader

| RC522 Pin | ESP32 Pin |
|-----------|-----------|
| SDA (SS) | GPIO 5 |
| SCK | GPIO 18 |
| MOSI | GPIO 23 |
| MISO | GPIO 19 |
| RST | GPIO 27 |
| 3.3V | 3.3V |
| GND | GND |

## Setup Instructions

### Step 1: Flash the ESP32

1. Install [PlatformIO](https://platformio.org/) in VS Code.

2. Clone this repo and open it in VS Code.

3. Make sure your `platformio.ini` includes:

   ```ini
   [env:esp32dev]
   platform = espressif32
   board = esp32dev
   framework = arduino
   monitor_speed = 115200
   lib_deps =
       miguelbalboa/MFRC522@^1.4.10
   ```

4. Open `main.cpp`, build, and upload to your ESP32.

5. Verify the serial output in PlatformIO's Serial Monitor (baud rate: 115200). You should see JSON like:

   ```json
   {
     "leftHand": {"connected":1, "motion":42.5, "swing":0, "shake":0},
     "rightHand": {"connected":1, "motion":55.2, "swing":0, "shake":0},
     "leftFoot": {"value":0, "pressed":0},
     "rightFoot": {"value":0, "pressed":0},
     "rfid": {"detected":0, "uid":"", "lastUID":""}
   }
   ```

6. **Close the Serial Monitor** before connecting from the browser. Only one program can access the COM port at a time.

### Step 2: Run the Web Interface

1. Place `index.html` in any folder on your computer.

2. Open a terminal in that folder and start a local server:

   ```bash
   # macOS / Linux
   cd ~/Desktop
   python3 -m http.server 8000

   # Windows
   cd %USERPROFILE%\Desktop
   python -m http.server 8000
   ```

3. Open **Chrome** or **Edge** (required for Web Serial API) and go to:

   ```
   http://localhost:8000/index.html
   ```

4. Click **Connect ESP32** and select your ESP32's COM port from the dialog. Look for `CP2102 USB to UART Bridge Controller` or similar.

5. The status panel on the right will show live sensor values once connected.

### Step 3: Start Making Music

1. Click **▶ Play / Pause** to start the playhead moving across the grid.
2. Move your hands or stomp your feet — notes appear on the grid in real time at the playhead position.
3. Tap an RFID tag on the reader to switch all tracks to that material's sound.
4. Use the **material dropdown** next to each track name to set sounds per track.
5. Click any cell in the grid to manually toggle a note on or off.
6. Click the **✕** button at the end of a track row to clear just that track.
7. Click **⬇ Download as WAV** to export your composition as an audio file.

## Controls Reference

| Control | Function |
|---------|----------|
| **Connect ESP32** | Open serial connection to the ESP32 |
| **▶ Play / Pause** | Start or stop playhead and playback |
| **Clear Sensor Tracks** | Clear all tracks except the locked melody |
| **Load Demo Melody** | Load a preset melody pattern into the melody track |
| **⬇ Download as WAV** | Render and download the composition as a stereo WAV file |
| **Time Signature** (4/4 / 6/8) | Switch between 4/4 and 6/8 time (resets all tracks) |
| **Speed** slider | Adjust tempo (60–180 BPM) |
| **Track Volume** sliders | Set volume for each track independently |
| **Audio Panner** slider | Pan all audio between left and right speakers |
| **Material dropdown** (per track) | Choose Default, Glass, Wood, or Metal sound |
| **✕** button (per track) | Clear all notes on that specific track |
| **Click on grid cells** | Manually add or remove individual notes |

## Browser Requirements

- **Chrome 89+** or **Edge 89+** required (Web Serial API)
- Safari and Firefox are **not supported**
- Must be accessed via `http://localhost` — opening the HTML file directly via `file://` will not work

## File Structure

```
├── index.html     # Web sequencer interface (runs in browser)
├── main.cpp       # ESP32 firmware (PlatformIO / Arduino)
└── README.md
```

## Troubleshooting

| Problem | Solution |
|---------|----------|
| No COM port appears in browser dialog | Close PlatformIO Serial Monitor or any other program using the port |
| "Web Serial API not supported" | Switch to Chrome or Edge |
| Sensors show no data | Check wiring and verify JSON output in PlatformIO Serial Monitor first |
| RFID tag not detected | Verify RC522 wiring and ensure `miguelbalboa/MFRC522` is in `lib_deps` |
| No sound plays | Click any button on the page first — browsers require user interaction before playing audio |
| Page won't load from `file://` | Start a local server with `python3 -m http.server 8000` |
| "Connection failed" error | Make sure the ESP32 is plugged in and no other program is using the port |

## License

MIT
