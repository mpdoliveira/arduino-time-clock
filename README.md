# Tutor Attendance & Access Controller (Arduino)

## Goals
Track tutoring check-ins and check-outs on an LCD using a 10-digit registration number or RFID card, display the current time, and provide a password-protected admin menu to manage tutors, passwords, and the clock.

## Dependencies
- `Keypad`
- `LiquidCrystal`
- `Ds1302`
- `MFRC522`
- Standard Arduino libraries: `SPI.h`, `string.h`

## Hardware
- **Microcontroller:** Arduino Mega (inferred from pin numbers up to `53` for SPI/RFID)
- **LCD:** 16x2 character display (`RS=31`, `E=30`, `D4=34`, `D5=35`, `D6=32`, `D7=33`)
- **Keypad:** 4x4 matrix (`Rows=22, 24, 26, 28`, `Cols=23, 25, 27, 29`)
- **RTC:** DS1302 module (`RST=36`, `DAT=37`, `CLK=39`)
- **RFID:** MFRC522 module (`SS=53`, `RST=5`, plus hardware SPI)

## Instructions
1. Wire the components to the pins listed above and install the required libraries in the Arduino IDE.
2. Flash the sketch and open the Serial Monitor at `9600` baud if you want debug prints during registration.
3. **Check-in / Check-out:** Tap a registered RFID card in idle mode, or type a 10-digit registration number and press `#`.
4. **Keypad controls:** `A` enters admin password auth (or toggles mode), `D` cancels/sleeps, `*` backspaces, `#` confirms.
5. **Admin menu:** Authenticate with the default password `00000` + `#`, then use `1` (set `hh:mm`), `2` (clear all), `3` (add/remove 10-digit tutor + card), `4` (change password), `5` (list all), `6` (list active), and `#` to flip pages.

### Notes / Known Gaps
- `registerPhoto()` is an empty stub.
- Data is stored in RAM only (resets on power loss);
These choices are temporary strategies to generally test the code since the time clock will soon connect via IoT to a camera and a database.