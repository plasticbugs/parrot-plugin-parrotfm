# Parrot FM

A synth, sampler and drum machine for the ColecoVision.

MANUAL.md has every control, a first jam and a first song to try.

It has three songs to play along with (the third is a Christmas one), a groove to play over, and 75 sounds. Eleven are synths, samples and drums. The other 64 are six-operator FM sounds: pianos, basses, bells, brass, strings and stranger things. You can record your own songs, with 16 patterns of eight tracks, edit them a step at a time, and save them on the card.

## Controls

- Controller 1's keypad: plays the sound you picked
- Controller 1's stick: left and right pick a sound, up and down open and close its filter (an FM sound's brightness)
- Left fire: song 1, song 2, the Christmas song, a groove that goes round, then stop
- Left fire, held: the list of sounds, then the SONG and STEPS pages for your own song
- Right fire: hold it to repeat the last half beat. It speeds up as you hold it.
- Controller 2's keypad: drums, a shout, a chord and a parrot
- Controller 2's stick: up and down filter the whole mix, left and right send it into the echo
- Controller 2's left fire: record your song (a bar's count-in when it's stopped)
- Controller 2's right fire: play your song, or stop it
- A USB MIDI keyboard: plays the sound you picked, with pitch bend and the pedal. The mod wheel is vibrato for FM sounds and the filter for the others. Channel 10 plays the drums, and program changes pick a sound from the bank.
- A computer, through the cart's USB-C port with no hub: it's a MIDI device called Parrot Cart MIDI, and plays what your music program sends the same way a MIDI keyboard's notes play.
- A USB game pad: works like controller 1. The right stick filters the whole mix, and L and R are record and play.
- RESET, or both fire buttons and \* held for 2 seconds (Select and Start on a USB pad): back to the cart's menu

In the list of sounds, the stick moves, and going off the left or right side changes the bank. The keypad plays the sound, and if you hold a key while you move, each sound plays as you get to it. Right fire switches the keypad between notes and chords. Left fire goes back.

## Your songs

Your songs are saved in `PARROTFM/SONGS` on the card as `.PFM` files. Parrot FM saves by itself a few seconds after you stop, as SONG1, SONG2 and so on, and you can rename them on a computer. Open one in the cart's menu and Parrot FM starts with it. `tools/parrotfm/pfm.py` prints what's in one.

## Sound banks

Parrot FM reads FM sound banks made for the six-operator keyboards of the 1980s. Put the `.SYX` files in a folder called `PARROTFM` on the card. Each bank has 32 sounds, and Parrot FM reads up to 63 banks. It doesn't look in folders inside `PARROTFM`, so you can keep more banks in those. Open one in the cart's menu and Parrot FM starts with it.

The 64 FM sounds that come with Parrot FM are in `banks/` too, as text and as `.SYX` files.

## What it needs

- Controller 2, a MIDI keyboard, a game pad and the sound banks are all optional.
- A MIDI keyboard or a game pad needs a powered USB hub between it and the cart, because the cart can't power it.

## Credits

- Parrot Cart plugin template and SDK, by the Parrot Cart contributors, MIT: <https://github.com/plasticbugs/parrot-plugin-template>
- The FM sounds' scaling curves are from Music Synthesizer for Android, by Google, Apache 2.0: <https://github.com/google/music-synthesizer-for-android>
- TinyUSB, by Ha Thach and contributors, MIT: <https://github.com/hathach/tinyusb>
- Raspberry Pi Pico SDK, BSD 3-Clause: <https://github.com/raspberrypi/pico-sdk>

Source: https://github.com/plasticbugs/parrot-plugin-parrotfm

## License

MIT. See LICENSE. THIRD-PARTY.md lists the parts that came from other projects.

## Building

To build `build/PARROTFM.CVP`:

```sh
cmake -B build -G Ninja \
  -DPICO_SDK_PATH=$HOME/pico-sdk
ninja -C build
```

- docs/getting-started.md: installing the tools, and using the card
- test/parrotfm.sh: this plugin's tests (the FM voice, the card, the cart's loop, recording and saving songs, the bus, what it costs)
- tools/parrotfm/bank.py: makes a bank from text
- test/app.sh: what it plays and shows for a script of inputs, through MAME
