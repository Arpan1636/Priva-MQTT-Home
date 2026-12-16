# PRIVA MQTT HOME — STEP-BY-STEP BUILD STATUS

This is a gated sequential build. A step is complete **only after evidence is checked**; the next starts directly on confirmation within the conversation.

| Step | Task | State | Verification to pass |
|---|---|---|---|
| 1 | ESP32-S3 N16R8 MQTT AP+STA broker | FIRMWARE UPLOADED (user); network MQTT verification pending | S3 sketch compiles/flashes; serial shows AP IP and broker; phone detects PRIVA-HOME; home Wi-Fi connected |
| 2 | ESP32-C3 MQTT Node 1 + safe 1-relay test | NOT STARTED | Node joins PRIVA-HOME, reports online and receives ON/OFF; no mains connected |
| 3 | Android MQTT APK + GitHub Actions | BUILD IN PROGRESS | Build SUCCESS; phone installs APK; connects to local broker |
| 4 | Auto-discovery, room/switch controls, ACK/voice & avatars | NOT STARTED | Verified on phone with S3 + C3 |
| 5 | ESP32 DevKit V1 node + multiple rooms | NOT STARTED | Node 2 appears independently and relay states respond |
| 6 | Secure worldwide remote connectivity | NOT STARTED | App controls device on mobile data outside home LAN through authenticated/encrypted gateway |

## Current priority: Android MQTT APK build and install verification (user requested APK-first)

The app has been ported from the previous Priva interface with mood avatar upload and voice commands. MQTT relay publish and subscription have been introduced, but the APK and physical broker connectivity must both be verified. Keep hardware Step 1 network verification pending. The GitHub Actions build should complete before considering APK installation verified.

## Previous hardware instruction: STEP 1
1. Open `firmware/PrivaS3Broker/PrivaS3Broker.ino` in the **local** Android Arduino editor. Do not commit secrets to public GitHub.
2. Replace `ENTER_HOME_WIFI_SSID` and `ENTER_HOME_WIFI_PASSWORD` locally with your home 2.4 GHz Wi-Fi details.
3. Replace the default `AP_PASS` in the S3 sketch with a private password 8+ characters long. Use the same value in future node firmware, but do not post the password in chat or GitHub.
4. Install PicoMQTT library and choose correct S3 board settings; compile and upload.
5. Check serial at `115200` for startup, AP IP `192.168.4.1`, and an actual home router IP. In phone Wi-Fi settings confirm `PRIVA-HOME` appears.
6. Report only SUCCESS or share a **redacted** compiler/serial error or screenshot. Never share Wi-Fi passwords.

**No autonomous background hardware monitoring**: moving ahead requires verified test results provided by the user. An Android APK build succeeding does not prove relay hardware operation.

**Protocol**: `docs/MQTT_PROTOCOL.md`. The S3 MQTT broker is local only. Worldwide remote access still requires a secure gateway; do not publicly expose TCP 1883.
