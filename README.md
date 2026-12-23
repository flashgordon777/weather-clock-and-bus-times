# Andrew's Weather Clock

A colourful weather clock and live bus display for the ESP32-2432S028
("Cheap Yellow Display", CYD), made for Talywain, Pontypool, Wales.

![Weather screen](images/weather-screen.jpg)

![Live Stagecoach X24 bus screen](images/bus-screen.jpg)

*Photos of the clock running at home. The code in this repo is v9,
which adds sunrise/sunset to the weather screen.*

## What it does

- **Weather screen** — big clock and date, current temperature and
  conditions, today's high/low, rain chance, and sunrise/sunset times.
  Weather comes from the free [Open-Meteo](https://open-meteo.com/) API,
  updated every 15 minutes.
- **Bus screen** — live Stagecoach X24 buses from St Thomas' Church,
  Talywain, towards Newport/Cwmbran and Blaenavon, using live vehicle
  positions from [bustimes.org](https://bustimes.org/).
- The two screens swap every 30 seconds.
- **Bus alarm** — when a Newport-bound X24 is 5 minutes away or less,
  the bus screen flashes a red/yellow border once a minute with
  "BUS IN n MIN - LEAVE NOW".
- Wi-Fi setup through a captive portal: on first boot the device starts
  a Wi-Fi network called `Andrew-Weather-Clock`; join it with a phone
  and pick your home Wi-Fi. No passwords are stored in the code.
- Time is set automatically over NTP, with UK GMT/BST switching.

This is firmware v9 (sunrise/sunset added). There is no camera code in
this version.

## Hardware

- ESP32-2432S028 Cheap Yellow Display (ESP32, 320x240 ILI9341 TFT)
- USB-C data cable for flashing and power

## Build and flash

Built with [PlatformIO](https://platformio.org/):

```sh
pio run -t upload
```

Libraries (fetched automatically, see `platformio.ini`):

- TFT_eSPI
- ArduinoJson
- WiFiManager

Display pins and driver settings are in `platformio.ini` build flags,
so no manual `User_Setup.h` editing is needed.

A pre-built merged `.bin` can also be flashed at address `0x0` with
[ESP Web Tool / esptool-js](https://espressif.github.io/esptool-js/)
in Chrome or Edge.

## Making it your own — read this first

**The bus times in this code are live Stagecoach X24 times for
Talywain, Wales** (St Thomas' Church stop, towards Newport/Cwmbran and
Blaenavon). If you build this anywhere else, the bus screen will not
show your buses until you edit the code for your own area. The weather
is set to Talywain too.

![Where to edit the code](images/edit-these-lines.png)

Edit these lines in `src/main.cpp`:

| Line | What to change | Why |
| --- | --- | --- |
| 10 | `WEATHER_URL` latitude/longitude | Weather for your town |
| 17 | `RAIN_URL` latitude/longitude | Rain forecast for your town |
| 53 | `BUS_URL` map box (`ymax`, `xmax`, `ymin`, `xmin`) | Area bustimes.org searches for live buses |
| 63 | Route filter `"X24"` | Your bus route number |
| 82 | `"X24 ST THOMAS CHURCH"` | Your stop name on the bus screen |
| 98–101 | `"To Newport"` / `"To Blaenavon"` | Your two direction names |
| 158 | `"TALYWAIN"` | Your town name on the weather screen |

Notes for other areas:

- Live bus positions come from [bustimes.org](https://bustimes.org/),
  which covers many UK operators, not only Stagecoach. Your route
  needs live tracking there for the countdown to work; check your
  route on bustimes.org first.
- The destination matching in `fetchBus()` looks for the destination
  names on the bus (here "Newport"/"Cwmbran" one way, everything else
  the other). Change those names to match your route's destinations.
- The bus alarm is set for the Newport direction. Point it at
  whichever direction you catch.
- Weather needs no API key: Open-Meteo is free. Keep the
  `timezone=Europe%2FLondon` part, or change it to your timezone.

## Support

If this clock helped you, you can buy us a coffee:
https://buymeacoffee.com/bestofbritish

## Licence

Personal project, shared for interest. No warranty — check the code
before flashing your own board.
