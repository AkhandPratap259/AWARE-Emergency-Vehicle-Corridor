# AWARE — Hardware Failure Causes Report

**Date:** 12 December 2026, 09:00 IST. **Board:** ESP32-S3-N16R8 CAM, 40-pin, camera removed, microSD slot empty. **Peripherals:** SSD1306 OLED (0x3C), MPU6050 (0x68), NEO-6M GPS, 4×4 keypad, 3-pin SPDT toggle. **Constraint:** no soldering equipment.

Pins verified against `AWARE_ESP32S3_Board_Pin_Map.md` and `AWARE_S3_Peripheral_Test.ino`: OLED/MPU SDA GPIO 21, SCL GPIO 47; GPS TX→GPIO 16, RX→GPIO 17; keypad rows 13, 12, 14, 15, cols 9, 10, 11, 8; toggle GPIO 4; IO2 LED GPIO 2. GPIO 19/20 are USB D−/D+. One 3V3 pin, one GND pin.

## Verdict in one line

The modules and the I2C bus are proven good. The failures are connection failures — unsoldered header holes plus breadboard spring clips plus cheap jumper crimps, in series — with one wrong pin (GPIO 20) adding a guaranteed failure on top. Nothing found suggests a dead module, a code logic fault, or a power-supply shortfall.

## Observed facts used

1. Board test passed: upload via left USB-UART port, IO2 LED blinks, Serial prints. USB CDC On Boot must be **Disabled** for Serial on the left port.
2. Peripheral test through the breadboard: I2C scan found nothing in three configurations (SDA 21/SCL 20, swapped, SDA 21/SCL 47). OLED blank, MPU6050 power LED on but not detected, keypad no response, GPS sats=0 indoors, toggle on GPIO 4 works.
3. OLED direct-wired (VCC→3V3, GND→GND, SDA→21, SCL→47, no breadboard): found at 0x3C, content visible.
4. Through the breadboard, things work once, then after pressing RST everything is gone. Intermittent contact confirmed by the user ~02:46 IST.
5. The same OLED and MPU6050 worked on the regular ESP32 ambulance unit (SDA 21/SCL 22), 30 Nov–1 Dec 2026.

## Ranked causes for this assembly

### 1. PROVEN — Friction contacts in series: unsoldered holes + breadboard clips + jumper ends

Every signal path that failed went through at least two, usually three, pressure-only contacts: jumper pin in an unsoldered board hole, jumper pin in a breadboard spring clip, and the module end. The one path with the breadboard removed (direct-wired OLED) worked immediately. The toggle, the simplest path (one GPIO, INPUT_PULLUP, to GND), worked. That pattern is the signature of contact failure, not component failure.

Why these contacts fail:

- **Unsoldered header hole.** A standard header pin is a 0.64 mm square post; the plated hole is about 1.02 mm, drilled wide so solder can flow. Unsoldered, the pin leans on the plating at a corner or two with nothing pressing it there, and pressure is what makes a contact — metal surfaces carry oxide/grime film and only steady force pushes through it [1]. A friction fit through an unsoldered hole "is not a connection": resistance in the tens of ohms, changing as anything flexes, working for ten minutes then not, dying when the desk is nudged [2]. Unsoldered header pins are "at best unreliable if they work at all" [3].
- **Breadboard spring clips.** Under each hole a phosphor-bronze/nickel spring clip grips the leg; contact is spring force only [4]. Acceptable leg diameter is roughly 0.4–0.7 mm; too thin a wire gets a weak grip, too fat a pin splays the jaws permanently [4]. Cheap boards use poorer clip metal that deforms after a few insertions of a thick male Dupont pin, after which I2C devices randomly drop off the bus [5]. Contact resistance is tens of milliohms fresh, far more when worn [4]; oxidised/worn contacts can climb to several ohms [6].
- **Jumper wires themselves.** Cheap Dupont jumpers fail at the crimp: strands fatigue and break inside the insulation where the wire bends at the crimp, so the wire looks fine and opens only when moved; the female socket loses spring after use on thick pins and touches only lightly — fine at rest, open with small vibration [7]. Poorly crimped terminals, pushed-back retention tangs and copper-clad aluminium strands are documented failure modes in mass-produced jumpers [8][9].
- **Why pressing RST kills it.** Pressing EN/RST flexes the board and tugs every wire seated in it. A contact that was touching at one corner shifts by microns, lands on oxide film or off the plating, and opens. Small repeated relative movement at tin-plated contacts also generates insulating oxide debris (fretting corrosion), raising resistance from milliohms to ohms to open circuit, closing again when disturbed [10]. This is exactly the reported behaviour: works once, gone after RST.
- **Why new parts are not exempt.** New tin plating oxidises within seconds of exposure; contacts rely on force and wipe to break the film [10]. A loose pin in an oversized hole provides neither. New cheap breadboard clips and jumper sockets also vary widely in grip out of the packet [5][9].

### 2. PROVEN — GPIO 20 is USB D+, not a free pin

GPIO 19/20 are the native USB D−/D+ pair. Espressif: "GPIO 19 and 20 are used by USB-JTAG by default. In order to use them as GPIOs, USB-JTAG will be disabled by the drivers" [11]. On this board those pins are also wired to the right USB-C socket. I2C on GPIO 20 found nothing in either SDA/SCL orientation on the actual hardware. Whether the silicon could be forced into GPIO mode in some other design is irrelevant here: on this board, with USB present, GPIO 19/20 are not usable for sensors. SCL on GPIO 47 is correct and proven by the direct-wired OLED. The original pin map listing 19/20 as free was the assistant's error, now corrected.

Related, also proven: with USB CDC On Boot **Enabled**, `Serial` goes to the native USB (right) port; **Disabled** puts `Serial` on UART0, i.e. the left USB-UART port [12][13]. A blank Serial Monitor on the left port with CDC Enabled is a settings mismatch, not a hardware fault.

### 3. POSSIBLE CONTRIBUTOR — Breadboard layout traps (unverified on his board)

- **Split power rails.** Some breadboards split each rail in the middle; each half is isolated until bridged with a jumper [14][15]. If his 830-point board is split and the 3V3/GND feed landed on one half while a module tapped the other, that module gets no power or no ground while looking correctly wired. Not verified — must be checked on his actual board (see diagnostic plan).
- **Centre gap.** The two five-hole groups in a numbered row, either side of the centre trench, are not connected [14][15]. A wire one row off, or across the gap, is a silent open circuit.
- **Row/rail misplacement under crowding** is the same class: adjacent-but-unconnected holes. With ~25 wires this is statistically likely somewhere, but no specific instance is proven.

Note the MPU6050 power LED was on while the scan found nothing: power reached the module, so for the MPU at least, VCC/GND were making some contact while SDA or SCL (or a marginal ground) was not. That points back to cause 1 rather than a dead rail — but a split rail feeding one module and not another remains possible for other parts.

### 4. POSSIBLE CONTRIBUTOR — Marginal I2C electricals making a bad contact fatal

I2C is open-drain: devices only pull SDA/SCL low; pull-up resistors return the lines high [16]. Numbers for this bus:

- ESP32-S3 internal pull-ups are typ. 45 kΩ [17] — far too weak alone for reliable I2C; external pull-ups are required [16][18]. (Whether the Arduino-ESP32 Wire library enables the internal pull-ups could not be verified from an authoritative source in this search; it does not matter, because 45 kΩ in parallel with module pull-ups changes almost nothing.)
- Typical SSD1306 OLED modules carry on-board pull-ups, commonly 10 kΩ, but values vary by maker [19][20] — **unverified for his exact module**.
- GY-521 MPU6050 modules carry on-board SDA/SCL pull-ups, reported as 2.2 kΩ on common versions (schematics in some listings show 4.7 kΩ) [21][22] — **unverified for his exact module**.
- If both are present as above, the parallel result is roughly 1.8 kΩ, plus the internal 45 kΩ. The I2C minimum at 3.3 V with 3 mA sink is about 0.97 kΩ, and the maximum for 100 kHz (Standard-mode, 1000 ns rise) at 100 pF bus capacitance is about 11.8 kΩ; at 400 kHz the maximum falls to about 3.5 kΩ [16]. So ~1.8 kΩ is inside specification at either speed: pull-ups are **not** the root cause, and adding more pull-ups is not the fix.
- Wire runs at 100 kHz by default [23]; the test sketch does not raise it. At 100 kHz a short bus has generous rise-time margin [16].

Where marginality does bite: a contact resistance of even tens of ohms in series with SDA/SCL, or a ground contact that lifts the module's ground above the ESP32's ground, shifts the logic-low level and eats the noise margin, so the bus ACKs sometimes and not others. The pull-up network cannot compensate for an intermittent open. Fix the contacts; the bus electrics are already adequate, as the direct-wired OLED proved.

One more I2C failure mode worth knowing, not proven here: if the controller resets mid-transaction, a slave can be left holding SDA low, waiting for clocks; recovery is up to 9 SCL pulses then a STOP [24]. Pressing RST during the once-a-second OLED/MPU traffic could do this. But the scan failing from a cold start through the breadboard, and succeeding direct-wired, is explained by contacts alone. If a future build ever scans empty with wiring proven good, power-cycle the modules (unplug USB) rather than only resetting the ESP32 — that clears a stuck slave.

### 5. UNLIKELY — Power budget / brownout

Estimated external load on the single 3V3 pin: OLED module ~20 mA depending on lit pixels [25]; MPU6050 ~3.9 mA with all axes running [25]; NEO-6M ~47 mA acquiring, ~39 mA tracking, 67 mA peak [26]. Total roughly 70–90 mA worst case. The pin map records the board's 3V3 output as ~500 mA (board documentation figure, not measured). Even allowing for regulator optimism, the peripherals are not overloading it. The test sketch runs no Wi-Fi/ESP-NOW, so the radio current spikes that usually trigger ESP32 brownouts [27] are absent, and no brownout message was reported. A brownout also resets the whole chip with a recognisable boot log (`Brownout detector was triggered` / `rst:0xf (BROWNOUT_RST)`) [27] — different from "scan finds nothing but the sketch runs and the toggle works".

What power *can* do here is fail through contact resistance: arithmetic, not measurement — 10 Ω of bad contact in the 3V3 or GND path at 70 mA drops 0.7 V, enough to take a module out of specification while its power LED still glows. That is cause 1 wearing a power costume. Also note some NEO-6M breakout boards run unreliably on 3.3 V because of the drop across their on-board regulator, and prefer 5 V into VCC [28] — unverified for his board; only relevant if GPS later misbehaves with wiring proven good. Do not move GPS VCC to the 5V pin without confirming his module variant first.

### 6. NOT A FAILURE — GPS sats=0 indoors; keypad silence explained

GPS with no sky view reporting 0 satellites is expected behaviour, not evidence of a wiring fault. It proves nothing either way about the GPS wires; only NMEA data flow (or a fix outdoors) proves them. Keypad silence needs no separate explanation: 8 more friction contacts, any one open kills some or all keys; membrane keypad connectors are 8-pin 2.54 mm female headers [29], i.e. the same loose-socket class as the jumpers. The keypad also worked on the old unit on 30 Nov, so the keypad itself is not suspect.

### 7. CONTRIBUTOR TO CONFUSION — The test sketch only scans once

Read from `AWARE_S3_Peripheral_Test.ino`: the I2C scan, `oledOk` and `mpuOk` are latched once in `setup()`. If a contact is open at that instant, the sketch reports "missing" forever, even if the contact later remakes; conversely a contact that breaks after boot is not re-scanned. This does not cause the hardware failure, but it makes intermittent contacts look permanent and hides recovery. A re-scan every report cycle (and printing raw SDA/SCL idle levels) would make the next session far more informative. Proposed, not yet done — one small change, only when he says so.

### Ruled out / no evidence

- Dead OLED or MPU6050: both worked on the old ESP32; OLED works direct-wired on the S3.
- Wrong I2C address: 0x3C found direct-wired; MPU 0x68 is the AD0-low default [22].
- PSRAM pins 35/36/37, strapping pins 0/3/45/46, UART0 43/44: none are used by the test sketch pin list. They remain do-not-use [11], but they caused nothing that night.
- Camera/SD interference: camera removed, SD slot empty, per the pin map.
- Code pin errors in the current sketch: pin constants match the corrected pin map (21/47, 16/17, 13/12/14/15, 9/10/11/8, toggle 4).

## No-solder fix plan, ranked

**Rank 1 — Get the headers soldered at a local mobile/electronics repair shop.** This is the only fix that removes the root cause: solder fills the gap between pin and plated hole and makes one piece of metal [1]. Ask for: male headers soldered into both 20-pin rows of the S3 board, and header pins on the OLED, MPU6050 and GPS modules if theirs are loose. Take the pin map, point at the rows, agree the price before work starts, and inspect for solder bridges between adjacent pins before powering. Cost in India is a quote to obtain, not a number this report can state. Everything below is what to do until then, or if he decides against the shop.

**Rank 2 — Direct wiring, no breadboard, everything on one rigid base.** The proven configuration. Female jumper ends pushed fully onto module header pins; the board end seated firmly and then never touched. Fix the S3 board, OLED, MPU, GPS and keypad to one stiff sheet (the demo-board plywood or thick card) with tape/zip ties so nothing can flex relative to anything else; route wires with slack loops and tape the wire bundles to the base a few centimetres from each connector (strain relief: stop pulling force reaching the contact at all [30]). Short wires, one colour per function, 3V3 and GND as the shortest, most direct runs. For shared 3V3/GND without a breadboard: daisy-chain module to module (3V3 pin → OLED VCC → MPU VCC → GPS VCC) only if each female connector grips firmly; every daisy-chain joint is another friction contact, so fewer, firmer joints beat a neat rail. If a connector slides on with no resistance, replace that jumper — a socket that has lost its spring will not recover [7].

**Rank 3 — Hot glue / tape as a lock, only after a step is verified working.** A small blob over the plastic housing of a seated connector and the wire insulation behind it stops it walking out; keep glue off the metal contact itself. Caveats from the search: hot glue softens with heat, cheap sticks vary, and it is a mechanical lock, not a connection improver [31][32]. It is removable (rubbing alcohol helps release it [33]). Never glue first and debug after — glue makes rework miserable and can freeze a bad contact in place. Tape over housings is the weaker, cleaner alternative.

**Rank 4 — Press-fit / hammer headers.** Real products exist: press-fit 2.54 mm headers with retaining features that grip the PCB hole without solder [34][35]. But they are fiddly, not for beginners, can damage the board if forced, and availability/price in India was not verified in this search [35]. Ranked below the repair shop, which achieves more for likely less money and no board risk.

**Rank 5 — Screw-terminal adapter boards.** These convert soldered header pins to screw terminals and do remove jumper looseness [36]. But they presuppose soldered headers to plug into, and the common ones fit 30/38/44-pin ESP32/S3 DevKit layouts — **not** this 40-pin CAM board. Not applicable here unless a matching adapter is found and headers are soldered first, at which point Rank 1 has already solved the problem.

**Do not use — Conductive glue/epoxy.** Silver-filled adhesives conduct through particle contact, not a metallurgical bond; resistance is orders of magnitude above solder, joints peel under mechanical stress, and contact resistance drifts up with humidity/heat, especially on tin plating [37][38]. On 2.54 mm-pitch header holes it also risks bridging adjacent pins. It would replace an intermittent contact with a permanently mediocre one.

**Resetting without touching the board.** In order of preference: (a) re-upload from the IDE — the USB-UART bridge's DTR/RTS lines drive the auto-reset circuit on boards that have one [39][40]; whether this clone's auto-reset works was not verified, but uploads already succeed, which is evidence it does; (b) close and reopen the Serial Monitor, which toggles DTR/RTS and typically resets the board [40] — use this as the deliberate reset instead of the RST button; (c) unplug/replug the USB cable at the laptop end, with the board-end cable strain-relieved so the assembly does not move; (d) future sketch change, only on his instruction: a serial command that calls `ESP.restart()`. Stop pressing EN/RST on a friction-wired assembly.

## Rebuild order — one confirmed step at a time

Standing rule applies: one step, he confirms, then the next. Do not wire everything and then debug.

0. **Base first.** Board and modules fixed to the rigid sheet. USB cable strain-relieved. Nothing wired yet. Confirm: pressing nothing, touching nothing, the board test still uploads and blinks IO2.
1. **OLED only, direct-wired** (VCC→3V3, GND→GND, SDA→21, SCL→47). Reset by reopening Serial Monitor, not RST. Confirm: scan finds 0x3C and text is on screen, twice in a row across two monitor-reopen resets. Only then tape/glue-lock the four connectors.
2. **Add MPU6050** onto the same bus (SDA→21 side, SCL→47 side, VCC/GND daisy-chained from the OLED end or direct). Confirm: scan finds 0x3C **and** 0x68, MPU reads still/moving correctly, OLED still works. If adding the MPU kills the OLED, the fault is in the new joints or a shorted/misplaced wire — remove the MPU and re-prove step 1 before touching anything else.
3. **Add toggle** (middle→GPIO 4, one side→GND). Confirm: report flips ON/OFF reliably ten times.
4. **Add keypad** (rows 13, 12, 14, 15; cols 9, 10, 11, 8). Confirm: every one of the 16 keys prints its own character. A dead row or column = that one wire; wrong characters = pin order, check against the sketch, do not rewire at random.
5. **Add GPS last** (TX→16, RX→17, VCC/GND). Indoors, confirm only that NMEA data flows (satellite count may stay 0); a fix is confirmed outdoors or at a window. GPS is last because it draws the most current and its indoor silence proves nothing.
6. **Soak test.** Leave the full assembly running, untouched, through several monitor-reopen resets. Then, and only then, final tape/glue locking. Any later failure: wiggle one wire at a time while watching the report — the wire that changes behaviour is the fault [41].

## Diagnostic method with minimal equipment

- **Wiggle test:** with the report printing every second, press/wiggle each wire and module one at a time; a dropout or recovery identifies that contact [41].
- **Swap test:** replace a suspect jumper with a different one on the same pins; if the fault moves or vanishes, the jumper was the cause [7]. Keep a small set of jumpers that have proven good and reuse only those for I2C/power.
- **Move-row test (if a breadboard is ever used again):** move the connection to unused rows; worn clips stay bad, fresh rows grip [5]. Bridge split rails and verify: with power off, continuity between both ends of each rail; no beep = split rail [15].
- **Without a multimeter:** the OLED scan result and the toggle report are the probes; add one part at a time as above so each new failure has exactly one new suspect.
- **With a multimeter (worth buying before any other tool):** continuity while flexing each jumper end-to-end (beep must not break) [7]; DC voltage at each module's VCC/GND pins while running (must be ~3.3 V at the module, not just at the board); SDA and SCL idle voltage ~3.3 V [18]. Warning: a continuity beep at <1 mA can pass a crimp that drops serious voltage under load [8] — the under-load voltage check is the honest one.
- **Tell brownout from contact:** brownout prints a brownout boot message and restarts the whole sketch [27]; contact failure leaves the sketch running with parts missing. Check the boot log before blaming power.

## Unverified items — flagged, not asserted

- His breadboard's rails: split or not — unknown until continuity-checked.
- His OLED/MPU module pull-up values — typical values cited, his modules not measured.
- The board's true 3V3 regulator rating — pin map figure (~500 mA), not measured.
- Whether this clone's DTR/RTS auto-reset circuit is present and correct — uploads working is indirect evidence only.
- GPS module variant and whether it prefers 5 V VCC [28] — do not change GPS power until confirmed.
- Press-fit header and screw-terminal adapter availability/pricing in India — not verified; repair-shop soldering price is a local quote.

## Sources

[1] MakerHub, "Do I Need to Solder Header Pins?" — https://makerhub.my/tutorials/do-you-need-to-solder-header-pins-no-iron-options/
[2] Lonely Binary Learn, "Solder it before you plug it" — https://learn.lonelybinary.com/manuals/max7219-tube-clock/solder-it-before-you-plug-it
[3] Arduino Forum, "Do unsoldered header pins work?" — https://forum.arduino.cc/t/do-unsoldered-header-pins-work/669816
[4] Soldr, "Inside a Breadboard: How the Rows Connect and Why Contacts Fail" — https://soldr.ai/blog/inside-a-breadboard-how-the-rows-connect-and-why-contacts-fail
[5] ElectricalFlux, "How to Crimp a Dupont Jumper Cable" (breadboard leaf-spring fatigue) — https://electricalflux.com/mcu-general/crimp-dupont-jumper-cable-arduino-wiring-tutorial
[6] DeepDataWithMivaa, "The Downsides of Breadboards" — https://deepdatawithmivaa.com/what-are-the-downsides-of-using-a-breadboard/
[7] RoboticsEngineering, "Dupont jumper wires work intermittently" — https://roboticsengineering.in/fix/dupont-jumper-crimp-intermittent-connection/
[8] ElectricalFlux, "Diagnosing Ghost Errors: When Jumper Wires for Arduino Fail" — https://electricalflux.com/mcu-general/diagnosing-intermittent-jumper-wires-for-arduino
[9] EEVblog forum, "recommend a source of good quality jumper wires with Dupont connectors" — https://www.eevblog.com/forum/reviews/please-recommend-me-a-source-of-good-quality-jumper-wires-with-dupont-connectors/
[10] Electron Labs, "A Micron of Motion: Fretting Corrosion" — https://www.electronlabs.org/fretting-corrosion-connector-intermittent-failures/
[11] Espressif ESP-IDF Programming Guide, ESP32-S3 GPIO — https://docs.espressif.com/projects/esp-idf/en/v4.4.3/esp32s3/api-reference/peripherals/gpio.html
[12] Espressif Arduino-ESP32 docs, USB Host API (CDC On Boot behaviour) — https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/usb_host.html
[13] Lonely Binary Learn, "No serial output" (ESP32-S3 CDC) — https://learn.lonelybinary.com/boards/esp32-s3/no-serial-output
[14] SparkFun Learn, breadboard rails/centre trench — https://learn.sparkfun.com/tutorials/red-hat-instrument-kit-hookup-guide
[15] Tinker Mission, "Your first circuit" (split rails, continuity check) — https://tinkermission.com/en/lessons/first-circuit/
[16] Soth.pl, "Connect I²C sensors to an ESP32 reliably" (NXP UM10204 pull-up formulae) — https://en.soth.pl/guides/connect-i2c-sensors-to-an-esp32-reliably-addresses-pull-up-resistors-bus-speed-and-scanning
[17] ESPSSS, GPIO electrical limits (ESP32-S3 datasheet: internal pull typ. 45 kΩ) — https://espsss.fyi/reference/quick/gpio-electrical/
[18] ElectricalFlux, "ESP32 I2C Pins: Pull-Up Rules and Bus Debugging" — https://electricalflux.com/mcu-coding/esp32-i2c-pins-gpio-mapping-pullup-debugging
[19] Arduino Forum, SSD1306 module built-in 10 kΩ pull-ups — https://forum.arduino.cc/t/i2c-problem/511142
[20] ElectricalFlux, SSD1306 I2C speed/pull-ups — https://electricalflux.com/mcu-general/ssd1306-arduino-i2c-speed-sram-optimization
[21] Arduino Forum, GY-521 pull-up resistors — https://forum.arduino.cc/t/help-with-daisy-chaining-multiple-10-mpu6050-gy-521-to-arduino-nano/1142430
[22] Tinkered, MPU6050 GY-521 (on-board pull-ups 2.2 kΩ, address 0x68/0x69) — https://www.tinkered.ai/components/mpu6050
[23] Arduino Wire default 100 kHz — https://forum.arduino.cc/t/wire-library-setclock-and-i2c-lockups/629896
[24] EmbeddedSoft, I2C stuck-bus recovery (9 clocks + STOP) — https://www.embeddedsoft.net/fixing-i2c-stuck-bus-sda/scl-recovery-in-multi-device-sys/
[25] Soldr, ESP32/Arduino power budget (OLED, MPU6050 currents) — https://soldr.ai/blog/esp32-arduino-power-budget-usb
[26] Tinkered, NEO-6M (47 mA acquiring, 39 mA tracking, 67 mA peak; u-blox datasheet) — https://www.tinkered.ai/components/gps-neo6m
[27] OpenGizmo, ESP32 brownout detector — https://opengizmo.dev/blog/esp32-brownout-detector-was-triggered
[28] BlueGrays, NEO-6M with Arduino (regulator drop on 3.3 V) — https://bluegrays.com/en/blog/neo-6m-gps-module-arduino
[29] Robocraze, 4×4 keypad (8-pin, 2.54 mm) — https://robocraze.com/blogs/post/4x4-keypad-arduino-password-door-lock
[30] FreeBSD forums, securing connectors / strain relief first — https://forums.freebsd.org/threads/how-do-you-secure-connectors-onto-boards.85103/
[31] EEVblog forum, hot melt glue on electronics — https://www.eevblog.com/forum/beginners/hot-melt-glue-an-insulator/
[32] EEVblog forum, glue gun isolation/stabilising — https://www.eevblog.com/forum/index.php?thememode=mobile;redirect=https%3A%2F%2Fwww.eevblog.com%2Fforum%2Fbeginners%2Fcan-electrical-glue-gun-be-used-for-isolation-of-conductors%2F%3Fall
[33] Adafruit Learning System, hot glue strain relief/removal — https://learn.adafruit.com/elements/3222666/assets/144936/exhibit
[34] Adafruit, GPIO Hammer Headers (press-fit) — https://www.adafruit.com/product/3413
[35] Adafruit, Solderless Press-Fit Male Pin Header 2.54 mm — https://www.adafruit.com/product/5938
[36] RoboticsBD, ESP32 screw-terminal expansion board — https://store.roboticsbd.com/expanders-extension-breakout-modules/4164-esp32-38-pin-gpio-expansion-board-with-screw-terminal-adapter-robotics-bangladesh.html
[37] JiaHon, conductive adhesive vs solder — https://jiahon.com.tw/en/electrically-conductive-adhesive-eca-vs-solder-guide/
[38] TecheTips, can conductive glue replace soldering — https://techetips.com/can-conductive-glue-replace-soldering/
[39] Espressif esptool docs, reset modes (DTR/RTS) — https://docs.espressif.com/projects/esptool/en/latest/esp32c5/esptool/advanced-options.html
[40] DEV, why ESP32 resets when opening serial monitor — https://dev.to/_8729c5bde46be2/why-your-esp32-resets-every-time-you-open-the-serial-monitor-and-how-to-stop-it-5h2l
[41] RoboticsEngineering, loose breadboard/jumper contacts — https://roboticsengineering.in/fix/loose-breadboard-contacts-intermittent-robot/

Local sources: `AWARE_ESP32S3_Board_Pin_Map.md`, `AWARE_Hardware_Fact_Sheet.md`, `AWARE_S3_Peripheral_Test.ino` (pin constants and setup-only scan read directly), MEMORY.md AWARE entries for the night's timeline.
