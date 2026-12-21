# Initial board programming

Use this note when a Sequencer board is first given Optiboot. After that, firmware can be uploaded over USB with J2 left on Comms.

The firmware builds for an ATtiny1616 at 20 MHz on the internal oscillator. The MCU rail on this board is 5 V.

Two ports are involved. Keep the names separate.

- **UPDI** is PA0. J2 selects whether the USB-serial adapter reaches UPDI or the application UART.
- **Application UART** is the FT230XS. The MCU TX pin is PB2. The MCU RX pin is PB3.

`scripts/flash-firmware` runs `pymcuprog write --erase` on the port named in `software/platformio.ini`. That command speaks SerialUPDI. It does not install Optiboot, and it does not load an application through Optiboot. Put J2 in the program position for that path.

`scripts/upload-firmware` talks to Optiboot on the application UART. Put J2 in the Comms position for that path.

## 1. Install Optiboot once, over UPDI

Use a 5 V USB-serial adapter as a SerialUPDI programmer, or the board FT230XS with J2 in the program position.

Do not use a high-voltage UPDI pulse. PA0 is already UPDI.

Confirm the adapter sees the chip. Replace the port with the adapter port.

```
pymcuprog ping -t uart -d attiny1616 -u /dev/ttyUSB0 -c 230400
```

If the ping fails, repeat it at 115200, then at 57600.

The bootloader image is the megaTinyCore file for a 14-pin to 24-pin tinyAVR 0/1-series part, default UART, 8 second wait:

`~/.platformio/packages/framework-arduino-megaavr-megatinycore/bootloaders/hex/optiboot_txyz_all8sec.hex`

That image uses TX on PB2 and RX on PB3. The PC baud is 115200. The bootloader runs for 8 seconds after reset, then jumps to the application.

Write the fuses, then the image. A chip erase clears flash. It does not clear fuses. Fuse 5 value `0xC4` keeps PA0 as UPDI. Fuse 2 value `0x02` selects the 20 MHz internal oscillator. Fuse 8 value `0x02` reserves 512 bytes at the start of flash. Fuse 1 value `0x00` leaves the brown-out detector off.

| Fuse | Name | Value | Meaning |
| --- | --- | --- | --- |
| 0 | WDTCFG | `0x00` | Watchdog off |
| 1 | BODCFG | `0x00` | Brown-out detector off |
| 2 | OSCCFG | `0x02` | 20 MHz internal oscillator |
| 5 | SYSCFG0 | `0xC4` | PA0 stays UPDI |
| 6 | SYSCFG1 | `0x04` | 8 ms startup |
| 7 | APPEND | `0x00` | No application-code section |
| 8 | BOOTEND | `0x02` | 512 byte bootloader |

```
pymcuprog write -t uart -d attiny1616 -u /dev/ttyUSB0 -c 230400 -m fuses -o 0 -b 3 -l 0x00 0x00 0x02
pymcuprog write -t uart -d attiny1616 -u /dev/ttyUSB0 -c 230400 -m fuses -o 5 -b 4 -l 0xC4 0x04 0x00 0x02
pymcuprog write -t uart -d attiny1616 -u /dev/ttyUSB0 -c 230400 --erase --verify -f ~/.platformio/packages/framework-arduino-megaavr-megatinycore/bootloaders/hex/optiboot_txyz_all8sec.hex
```

Leave PA0 as UPDI. Fusing PA0 as reset requires a high-voltage programmer before UPDI works again.

## 2. Load an application through Optiboot

Optiboot occupies the first 512 bytes. An application loaded through Optiboot must be linked at byte `0x200`. The largest application image is 15872 bytes.

`scripts/upload-firmware` builds that image, sends `!` at 57600 baud so the running firmware resets into Optiboot, then runs avrdude at 115200 baud. Leave J2 on Comms.

The `!` byte and the `Boot` command both write the software-reset register. After Optiboot is installed, that reset enters the bootloader.

After Optiboot is installed, do not point `pymcuprog write --erase` at this chip unless you intend to replace the bootloader. That erase removes Optiboot.

## 3. What enters the bootloader

`optiboot_txyz_all8sec` runs after power-up and after a software reset. It does not run after a watchdog reset.

The `!` command restarts Optiboot, so a USB upload does not need a J2 jumper move.

## 4. Checks before the first chip

1. Ping over UPDI succeeds.
2. Fuse 2 reads back `0x02`.
3. Fuse 5 reads back `0xC4`.
4. Fuse 8 reads back `0x02`.
5. The bootloader hex verify passes.
6. The Optiboot application hex starts at `0x200`.
7. Avrdude at 115200 connects after `!` or within 8 seconds of reset.
8. The application console, after that, answers at 57600.

Read the fuses with:

```
pymcuprog read -t uart -d attiny1616 -u /dev/ttyUSB0 -c 230400 -m fuses
```
