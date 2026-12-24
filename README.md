# Portao
This project manages a garage door plus some house lighting with several features. It works with ESP32 and the RainMaker framework.

## Dependencies
This project uses the following libraries:
- RMaker framework;
- Remember to add your user to the dialout group: "sudo usermod -a -G dialout <username>" to be able to access the USB port.
- All relays are activated in low.
- It is designed to work with the ESP32 Dev Module.
<img src="figures/esp32_pinout.png" alt="figEspPinout" width="60%">

# Wiring summary
| ESP32 pin | Connects to |
|---|---|
| GPIO 16 (RX2) | Gate controller push-button input (see "Wiring to the gate motor controller") |
| GPIO 17 (TX2) | IN of the LEDs relay |
| GPIO 19 (D19) | IN of both Hall relays (jumpered) |
| GPIO 18 (D18) | Gate controller signal light ("sinaleira") output: door open/closed status |
| GND | GND of the relay module and of the gate controller |

# Provisioning
- Service name: "Portao"
- RainMaker node name: "Portão"

# Garage Door
#### Activates GPIO 16 (RX2). Sensor on GPIO 18 (D18)
It appears in the RainMaker app as a customized garage-door device ("Garagem"), not as a plain switch. This adds one more step in the app to reach the command, which avoids opening the gate by accident.
- **Power** (trigger): sends a 200 ms LOW pulse on GPIO 16, as if the gate's push button were pressed.
- **LockState** (read only): shows "Aberto" (open) or "Fechado" (closed), based on the signal light ("sinaleira") output of the gate controller, read on GPIO 18. It is read through an interrupt on every change. HIGH means open.

### Wiring to the gate motor controller
The gate motor controller has a push-button input with two terminals, "botoeira" and GND. The ESP32 acts as a second push button, in parallel with the physical one.

The input is triggered by GND: pressing the button pulls the signal pin to GND. This matches the firmware, which keeps GPIO 16 HIGH and pulses it LOW for 200 ms.

**Direct connection (current installation, no relay).** Three wires, in use for more than 2 years and confirmed working again after rewiring in December 2026. The ESP32 is powered by USB, so the common GND is required:

| Gate controller | ESP32 | Direction |
|---|---|---|
| botoeira | GPIO 16 (RX2) | output: open/close pulse |
| sinaleira | GPIO 18 (D18) | input: door open/closed |
| GND | GND | common reference |

When rewiring, power everything off, connect GND first and follow each wire from the controller terminal, so that botoeira and sinaleira are not swapped.

Note: the voltages on the botoeira and sinaleira terminals have not been measured. ESP32 pins are rated for 3.3 V, so measure both terminals before repeating this direct connection with another controller.

**Relay option (not installed, for controllers with higher voltages):** a relay contact across the two pins does the same job and keeps the ESP32 isolated from the controller:

```
Gate controller                     Relay module (garage door)
botoeira ----------+--------------- COM
                   |
              push button (NO)
                   |
GND ---------------+--------------- NO
```

- Closing the contact joins the two pins for 200 ms, exactly as pressing the button does.
- Use the **NO** (normally open) contact, not NC. With NC the input would be held as if the button were always pressed.
- The contact is isolated from the ESP32, so it does not matter which wire goes to COM and which goes to NO.
- With the relay, do not connect the botoeira terminal to any ESP32 pin.
- The relay does not need a common GND, but a direct sinaleira connection to GPIO 18 still does.

### Door status (sinaleira)
A pulse only tells that the gate was commanded, not where it is: it can be stopped before reaching the limit switch. The status is therefore read from the signal light output of the controller:

| GPIO 18 | LockState |
|---|---|
| HIGH | "Aberto" (open) |
| LOW | "Fechado" (closed) |

- On this controller the output is connected directly to GPIO 18.
- On other controllers this output may drive a lamp at 12 V, 24 V or mains voltage (127/220 V), which would destroy the ESP32. Anything above 3.3 V needs a suitable interface, such as an optocoupler.
- The firmware does not enable the internal pull-up or pull-down, so the pin must not be left floating.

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
