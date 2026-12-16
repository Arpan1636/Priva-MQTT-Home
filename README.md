# PRIVA MQTT HOME

**Architecture locked:** S3 = 2.4 GHz AP + home Wi-Fi STA + local MQTT broker. C3/DevKit = Wi-Fi clients of S3's AP (NOT clients of home router). Android app will use MQTT through S3 on the local network or via a future secure remote gateway.

## Current progress

- ✅ S3 MQTT Broker firmware prototype added
- ✅ C3 Node 1 MQTT relay firmware prototype added
- ✅ DevKit V1 Node 2 MQTT relay firmware prototype added
- ⏳ Android app MQTT client / discovery / voice integration **not yet implemented**
- ⏳ Secure internet remote access **not yet implemented**
- ⏳ Hardware compilation and actual relay tests **not yet verified**

**IMPORTANT:** These are new prototype sketches. Existing `Priva-Smart-Home` repo/APK is still using its old HTTP + ESP-NOW protocol. Its APK will not automatically discover these MQTT nodes. Do NOT rely on these files to control mains loads until tested.

## Network topology

```
Phone -- (4G/5G, future secure remote gateway) -- Home Internet
                                               |
                                       Home Wi-Fi Router
                                               |
                                            [STA]
                                        ESP32-S3 N16R8
                                   [AP PRIVA-HOME + MQTT:1883]
                                           /       \
                                      Wi-Fi         Wi-Fi
                                       /               \
                              ESP32-C3 Node 1      DevKit Node 2
                                 Relay 1..4           Relay 1..4
```

On the home network, the future phone app may reach the S3's router-assigned IP. While connected to `PRIVA-HOME` locally, the broker is at `192.168.4.1:1883`. The S3's AP and STA use one radio, so its AP channel tracks the home router channel. Nodes must reconnect automatically.

## Firmware links

- [S3 broker](firmware/PrivaS3Broker/PrivaS3Broker.ino)
- [C3 MQTT relay](firmware/PrivaC3Node/PrivaC3Node.ino)
- [DevKit MQTT relay](firmware/PrivaDevKitNode/PrivaDevKitNode.ino)
- [MQTT protocol](docs/MQTT_PROTOCOL.md)

## First-time installation

1. Use the ESP32 Arduino core **3.x**. Install **PicoMQTT** library for S3, **PubSubClient** for relay nodes.
2. On the S3 sketch, replace `ENTER_HOME_WIFI_SSID` and `ENTER_HOME_WIFI_PASSWORD` with the 2.4 GHz home router credentials.
3. Change `AP_PASS` to your own strong 8+ character value (the example is NOT safe for production).
4. Upload S3 sketch as **ESP32S3 Dev Module**, choosing flash/PSRAM settings appropriate for the exact N16R8 board.
5. Open Serial Monitor at 115200. Look for `PRIVA MQTT Broker started`, `192.168.4.1`, and home IP.
6. Set the **same AP_PASS** in C3 and DevKit sketches. C3 has default `NODE_ID=1`; DevKit has `NODE_ID=2`. Each new node must have a unique ID.
7. On C3 start with `RELAY_COUNT=1` and GPIO5; on DevKit start with `RELAY_COUNT=1` and GPIO26. Flash the nodes.
8. Verify connection over serial; use a trusted MQTT client on the `PRIVA-HOME` network to test topics. The current Android APK is NOT yet the MQTT client.

### Relay safety

- ESP32 output is 3.3V logic. Use a relay module compatible with 3.3V GPIO, or an appropriate interface driver.
- Relay-coil power is separate from ESP32 GPIO power. Supply the relay module according to its actual rating.
- GPIO LOW can turn on active-low relays; test whether boot/transient behaviour is acceptable.
- **No 230V mains wiring during initial testing.** Evaluate electrical isolation and safe default state before connecting household loads.
- `state` topics are GPIO-commanded state, not proof that an appliance physically switched.

### Network security

This prototype broker does **not** authenticate MQTT clients. Keep it on a protected private network, use strong Wi-Fi passwords, and **never forward port 1883 publicly**. Since this GitHub repo is PUBLIC, **do not commit your real Wi-Fi password, AP password or gateway keys**. Use local untracked configuration before deploying.

Remote worldwide operation from 4G/5G requires an authenticated encrypted VPN or gateway with secure access. Simply adding home Wi-Fi STA does NOT make the broker reachable from the internet.

## Target application

The new Android APK will include Broker Settings, Local/Remote/Auto connection modes, device discovery, node online/offline states, room naming, relay naming, ACK confirmation, avatar mood state and voice command control. This is future work, not represented as already working.
