# Portao
This project manages a garage door plus some house lighting with several features. It works with ESP32 and the RainMaker framework.

## Dependencies
This project uses the following libraries:
- RMaker framework;
- Remember to add your user to the dialout group: "sudo usermod -a -G dialout <username>" to be able to access the USB port.
- All relays are activated in low.
- It is designed to work with the ESP32 Dev Module.
<img src="figures/esp32_pinout.png" alt="figEspPinout" width="60%">

# Provisioning
- Service name: "Portao"
- RainMaker node name: "Portão"

# Garage Door
#### Activates GPIO 16 (RX2). Sensor on GPIO 18 (D18)
It appears in the RainMaker app as a customized garage-door device ("Garagem"), not as a plain switch. This adds one more step in the app to reach the command, which avoids opening the gate by accident.
- **Power** (trigger): sends a 200 ms LOW pulse to the relay, as if the gate's push button were pressed.
- **LockState** (read only): shows "Aberto" (open) or "Fechado" (closed), based on the door sensor on GPIO 18. The sensor is read through an interrupt on every change. HIGH means open.

# Switch Features
Remember that activation is done with logic level 0. Deactivation is done with logic level 1, as per the relay modules.
These features appear as switches in the RainMaker app.

## LEDs
#### Activates GPIO 17 (TX2)
Manages the LED lighting.

## Hall
#### Activates GPIO 19
Manages the hall lighting power supply. The supply is fed phase-to-phase (220 V), so the coils of two relays are jumpered to GPIO 19: one relay on each phase, so that both phases are cut when the switch is off.

# Boot button (GPIO 0)
- Short press: triggers the garage door with the same 200 ms pulse used by the app.
- Pressed for more than 10 s: factory reset.
- Pressed for more than 3 s: Wi-Fi reset.

# Wi-Fi
If the Wi-Fi connection is lost after the first connection, the firmware forces a reconnection every 10 s.
