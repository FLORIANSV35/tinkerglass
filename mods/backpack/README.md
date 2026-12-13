# ELRS Backpack (`backpack`)

The goggles follow an ExpressLRS radio over their own Wi-Fi: nothing to plug in, nothing to change on the radio or
on other receivers.

```
radio (TX backpack) ))) ESP-NOW ))) goggles' Wi-Fi ─► backpack ─► Analog FPV: channel, recording, text
```

Status: **alpha.** On goggles (firmware 01.00.1600), the channel change and the recording from a radio work, and a
race timer's OSD messages show on the picture and in the recording, and the radio changes hands with the Network mod
and with DJI's own Wi-Fi, and back. Not yet checked: long bursts of OSD lines, after a power cycle and over a long
session.

## Using it

1. Install the mod with the Analog FPV mod.
2. Give it the radio's ExpressLRS bind phrase, in its settings (web app, or `tg config`).
3. Turn off the goggles' own Wi-Fi.
4. **More > tinkerglass > Mods > ELRS Backpack**: on. Home shows whether it is listening.

| On the radio | On the goggles |
|---|---|
| VTX Administrator > **Send VTx** | The analog channel changes. With analog off it is kept for the next time |
| The DVR switch | The recording starts and stops, while analog is on. A "stop" the radio did not start is ignored: it says one as it boots |
| ExpressLRS OSD messages | The text shows over the analog picture, and in its recordings, until it is cleared or the mod is off |

Channels outside 5470 to 5969 MHz (band L1 to L4) are refused: the goggles' radio does not take them.

## OSD messages

A sender of OSD messages (a race timer's backpack) has to reach the goggles as the radio does: ESP-NOW to the bind
phrase's UID, from that UID as its address, on channel 1, at an ordinary rate. ExpressLRS's Long Range rate is a
modulation of Espressif's that the goggles' chip does not receive.

The messages are MSP `0x00B6` with DisplayPort's subcommands: clear (`2`), write (`3`: row, column, attribute,
text) and draw (`4`), on a grid of 50 by 18, plain ASCII; the attribute is ignored. Text that no draw follows within
half a second is shown anyway. The chip has few buffers: after a first message the mod reads them every 5 ms, but a
long burst of lines sent back to back may still lose some.

## How it hears the radio

The Wi-Fi chip receives ESP-NOW frames (vendor action frames) and acknowledges them, but its firmware hands none to
Linux in any mode. They stay in the chip's receive buffers, so the mod:

1. loads a copy of DJI's Wi-Fi driver with one word changed, its log level (at DJI's it writes three kernel lines per
   command and the goggles keep the kernel log on flash), gives the interface the bind phrase's UID as its address and holds channel 1
   with a Wi-Fi Direct device (no network appears);
2. reads the receive buffers about 30 times a second with the driver's factory command that reads a register, which
   takes any address, and keeps the new ESP-NOW frames from that UID.

The buffers' places are those of firmware 01.00.1600 (`contract.json`); the mod does not start on a driver of another
size or with another log level word. While it listens the Wi-Fi driver logs nothing, its errors included. Only those places are read: a read past the chip's memory crashes its firmware until the driver is loaded
again. The command that writes registers is never used.

Turning the mod off unloads the copy and puts DJI's driver back if it was loaded; a reboot does the same. While it listens the goggles'
Wi-Fi is taken.

ESP-NOW proves nothing about its sender, here as for any ExpressLRS backpack: someone in range who knows the bind
phrase, or takes the radio's address off the air, can send the same commands.

With the Network mod the radio changes hands by itself: switching Network on, the mod gives the radio back (its own
address restored) and Network's link comes up; it listens again once Network is off. DJI's own Wi-Fi does not ask:
if it starts meanwhile, the mod stops listening and leaves the driver to it, the interface keeping the UID as its
address. Turn the mod off before turning the goggles' Wi-Fi on.

If the mod crashes, or cannot unload its copy, the Network mod refuses to start: switch the Backpack on and off
again, or restart the goggles. Restart them too before uninstalling after such a crash: uninstalling forgets the mark
and leaves the copy loaded.
