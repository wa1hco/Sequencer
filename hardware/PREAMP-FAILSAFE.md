# Tower preamp fail-safe input

Bill Katz asked for support for antennas-amplifiers.com EME3 preamps. Those boxes can include a fail-safe ("FS") relay that closes an extra line to ground after the T/R relay has settled in transmit. An open or broken line means the preamp is not safe, and the sequencer must not assert the final PA/TX enable.

The sequencer reads that contact on **J4 pin 8, X6, PB4**. Firmware configures the pin as `INPUT_PULLUP`. Closed to ground pulls the pin LOW, which is the default safe state. X1–X4 stay step-status mirrors. Do not wire the tower cable straight onto PB4.

The main Sequencer PCB is unchanged. This protection belongs on an external board or terminal strip between the tower pair and J4.

## Recommended external interface

Build this on a small board or terminal strip between the tower pair and J4:

1. **Tower pair**: FS contact and its return. Keep the return isolated from station ground until the optocoupler.
2. **Optional 90 V gas discharge tube** across the tower pair for long exposed runs.
3. **PPTC fuse** in series with the sense conductor.
4. **Bidirectional TVS** from the fused sense line to the interface return.
5. **Wetting resistor** from +5 V or +12 V through the tower contact into the TLP185 LED. Size it for about 5–10 mA of LED current.
6. **TLP185 optocoupler**. LED anode toward the wetting resistor, cathode toward the tower return.
7. **Reverse LED protection diode** across the TLP185 LED, cathode toward the anode.
8. **RF bypass capacitor** (about 1–10 nF) across the TLP185 LED.
9. **Transistor side**: emitter to J4 pin 2 (GND), collector to J4 pin 8 (X6 / PB4). J4 pin 1 is 5 V if the wetting supply is taken from the sequencer.

With the default firmware polarity, a closed tower contact lights the LED, turns the transistor on, and pulls PB4 LOW (safe). An open contact, a broken cable, or a missing interface leaves PB4 HIGH (unsafe). Enable the gate only after this interface is in place.

## Firmware defaults

Fail-safe gating is **disabled** out of the box, so existing boards behave as before. When enabled, the default gate is TX step 4, debounce is 8 ms, and the wait timeout is 1000 ms.
