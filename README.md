# KickrGearDisplay

A minimalistic gear display for the **Wahoo KICKR BIKE V1** using a
**LilyGO T-Display S3 (1.9")**.

The display shows only the current gears:

-   **Left:** Front chainring
-   **Right:** Rear cassette

Nothing else. No power, cadence, heart rate or other distractions.

![Example](screenshots/display.jpg)

------------------------------------------------------------------------

## Features

-   Automatic Bluetooth connection to the Wahoo KICKR BIKE V1
-   Large white digits on a black background
-   Minimalistic interface
-   Fast updates while shifting
-   Optimized for riding and readability

------------------------------------------------------------------------

## Hardware

-   LilyGO T-Display S3 (1.9")
-   ESP32-S3R8
-   USB-C power
-   Wahoo KICKR BIKE V1

------------------------------------------------------------------------

## Software

-   Arduino IDE 2.3.x
-   ESP32 by Espressif 2.0.17
-   TFT_eSPI
-   BLE library included with the ESP32 core

------------------------------------------------------------------------

## Arduino Board Settings

  Setting        Value
  -------------- -----------------------
  Board          ESP32S3 Dev Module
  Flash Size     16 MB
  PSRAM          OPI PSRAM
  Upload Speed   115200
  USB Mode       Hardware CDC and JTAG
  Upload Mode    UART0 / Hardware CDC

For the TFT_eSPI library enable:

`Setup206_LilyGo_T_Display_S3.h`

------------------------------------------------------------------------

## Bluetooth

Tested with:

**Wahoo KICKR BIKE V1**

The software connects automatically to the configured bike.

------------------------------------------------------------------------

## Installation

1.  Install Arduino IDE.
2.  Install **ESP32 by Espressif 2.0.17**.
3.  Install the required libraries.
4.  Configure TFT_eSPI with `Setup206_LilyGo_T_Display_S3.h`.
5.  Open `KickrGearDisplay.ino`.
6.  Compile and upload.

------------------------------------------------------------------------

## Screenshots

Place screenshots in:

``` text
/screenshots
```

Suggested files:

-   display.jpg
-   lilygo.jpg

------------------------------------------------------------------------

## Credits

This project was inspired by the excellent work of the
**stareat/wahoo-kickr-bike-shift-display** project and simplified into a
dedicated gear-only display.

------------------------------------------------------------------------

## License

MIT License
