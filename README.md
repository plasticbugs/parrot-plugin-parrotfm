# Squawk

A synth, sampler and drum machine for the ColecoVision.

This is a first playable demo. It has a song, a groove to play over, and eleven sounds.

## Controls

- Controller 1's keypad: plays the sound you picked
- Controller 1's stick: left and right pick a sound, up and down open and close its filter
- Left fire: the song, then a groove that goes round, then stop
- Right fire: hold it to repeat the last half beat. It speeds up as you hold it.
- Controller 2's keypad: drums, a shout, a chord and a parrot
- Controller 2's stick: up and down filter the whole mix, left and right send it into the echo
- Controller 2's fire buttons: shorter repeats
- A USB MIDI keyboard: plays the sound you picked, with pitch bend, the pedal and the mod wheel (the filter). Channel 10 plays the drums.
- A USB game pad: works like controller 1. The right stick filters the whole mix.
- RESET, or both fire buttons and \* held for 2 seconds (Select and Start on a USB pad): back to the cart's menu

## What it needs

- Controller 2, a MIDI keyboard and a game pad are all optional.
- A MIDI keyboard or a game pad needs a powered USB hub between it and the cart, because the cart can't power it.

## Credits

- Parrot Cart plugin template and SDK, by the Parrot Cart contributors, MIT: <https://github.com/plasticbugs/parrot-plugin-template>
- TinyUSB, by Ha Thach and contributors, MIT: <https://github.com/hathach/tinyusb>
- Raspberry Pi Pico SDK, BSD 3-Clause: <https://github.com/raspberrypi/pico-sdk>

Source: put your repository's address here.

## License

MIT. See LICENSE. THIRD-PARTY.md lists the parts that came from other projects.

## Building

To build `build/SQUAWK.CVP`:

```sh
cmake -B build -G Ninja \
  -DPICO_SDK_PATH=$HOME/pico-sdk
ninja -C build
```

- docs/getting-started.md: installing the tools, and using the card
- test/squawk.sh: this plugin's tests (the cart's loop, the bus, what it costs)
- test/app.sh: what it plays and shows for a script of inputs, through MAME
