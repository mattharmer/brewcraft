# BrewCraft (Autobrew)

A beer and kombucha brew controller I designed and built myself: motorised valves, temperature sensors, a brew pump, heating elements, and an ESP32 that presents a control page over phone Wi-Fi. I designed the PCB in KiCad and soldered it.

**Matt Harmer** · Lake Macquarie, NSW · [LinkedIn](https://www.linkedin.com/in/matt-harmer-me/) · [GitHub](https://github.com/mattharmer)

This is a personal, hands-on build. It is here as a case study in practical problem-solving, not as a product pitch or a claim that the controller is used in a commercial brewery.

---

## Problem

I wanted a single controller that could hold temperatures, move liquid, and switch valves and heating elements without standing over the gear. Phone control needed to work on the bench, without depending on the house Wi-Fi.

## Approach

I worked up to the finished board in stages, which is all in `source/Sketches/`:

- Temperature-sensor and solenoid (valve) experiments
- A Nextion touch-screen path (`sketch_screen`, `sketch_brew`)
- A fuller Arduino-side sketch (`Brew_001`, `BrewMaster`) with flow sensors, valve outputs, heating and temperature thresholds
- An ESP32 sketch (`sketch_newmain`) that starts a Wi-Fi access point and serves a simple control page, so a phone can join the controller's network and operate valves, the pump and the heating set-points

The PCB work is in `source/KiCad/BrewMaster/`. There is a first layout (`Brewmaster`) with Gerbers in `Production/`, and a later layout (`Brewmaster2`). The schematic is titled BrewCraft, sheet “Auburn Brew”, file `Brewmaster.kicad_sch`, Rev V1.0, dated 2024-05-24, drawn in KiCad 9.0.5. It includes an ESP32-WROOM-32E, DS18B20 temperature sensing, YF-S201 water-flow inputs, SSRs for a magnetic pump and a heating element, and solenoid outputs (including ED120 connectors). The board layout has six relays (K1–K6), PC364N optocouplers, 2N2270 transistors, screw terminals and mounting holes.

I designed the board in KiCad and soldered it myself.

## Photos and drawings

| Image | What it shows |
| --- | --- |
| ![Assembled system](images/assembled-system.jpg) | The brew vessels, lines and controller on the bench |
| ![Vessels and hardware](images/vessels-and-hardware.jpg) | Vessels, pump, motorised valves, heating elements and a coil |
| ![Soldered PCB](images/pcb-assembled.jpg) | The finished BrewCraft V1.0 board, component side |
| ![Powered PCB](images/pcb-powered.jpg) | The same board powered, with the status LED on |
| ![KiCad PCB layout](images/pcb-layout.png) | KiCad PCB layout (ESP32, relays K1–K6, optocouplers, terminals) |
| ![Schematic](images/schematic.png) | KiCad schematic, BrewCraft / Auburn Brew, Rev V1.0, 2024-05-24 |
| ![Phone control mockup](images/phone-control-mockup.png) | A simple **mockup** of the phone Wi-Fi control page (not a live screenshot) |

## What's in this repository

| Path | What's there |
| --- | --- |
| `source/Sketches/` | Arduino / ESP8266 / ESP32 firmware, including early tests |
| `source/KiCad/BrewMaster/` | KiCad schematic, board layouts, and production Gerbers |
| `source/KiCad/` | Component libraries and footprints used on the board |
| `source/Datasheets/` | Vendor datasheets for the parts I designed around |
| `source/Components.ods` | Parts list |
| `images/` | Photos, KiCad exports, and the phone-control mockup |

KiCad dated backup zips were left out to keep the repository readable.

## Firmware notes

The ESP32 control sketch starts its own access point and serves a status page with valve, pump and heating controls, plus temperature thresholds. Relays are a mix of active-low valve outputs and active-high pump and heating outputs, as commented in `sketch_newmain.ino`.

**Wi-Fi credentials in the published sketches are placeholders** (`YOUR_AP_SSID` and `YOUR_AP_PASSWORD`). Put your own access-point name and password in before you flash a board. Do not commit real credentials.

## What this shows

- I will take a practical problem and work it through in hardware and software, including the versions that did not stay in the final path
- I can take a design from a sketch and a schematic to a board I can hold and use
- Phone-side control is built around how the operator stands at the gear
- For a client-manager role, this is the same curiosity and follow-through I would bring to a workplace tool: try it, learn why it fails, document it, and leave something that works

## Safety

This project switches mains-voltage heating elements through solid-state relays. The files are a record of a personal build, not a certified design or a how-to for unsighted mains work.
