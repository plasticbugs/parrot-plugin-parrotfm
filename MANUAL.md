# Parrot FM manual

Parrot FM turns the ColecoVision into a synth, sampler and drum machine. You play it on the controllers' keypads, a USB MIDI keyboard or a USB game pad. It has 75 sounds, four pieces of music to play along with, and effects for the whole mix. It can also load more FM sounds from the card.

To start playing straight away, go to [Your first jam](#your-first-jam).

## Contents

- [Before you start](#before-you-start)
- [The screen](#the-screen)
- [Controller 1: the instrument](#controller-1-the-instrument)
- [Controller 2: drums and the mix](#controller-2-drums-and-the-mix)
- [What the keypad plays](#what-the-keypad-plays)
- [The sounds](#the-sounds)
- [The sound list](#the-sound-list)
- [FILT and TONE](#filt-and-tone)
- [The music](#the-music)
- [Effects for the whole mix](#effects-for-the-whole-mix)
- [A USB MIDI keyboard](#a-usb-midi-keyboard)
- [A USB game pad](#a-usb-game-pad)
- [More sound banks](#more-sound-banks)
- [Your first jam](#your-first-jam)
- [If something's wrong](#if-somethings-wrong)

## Before you start

You need:

- a Parrot Cart, with `PARROTFM.CVP` in the card's `PLUGINS` folder
- controller 1

These are optional:

- controller 2, for drums and the mix effects
- a USB MIDI keyboard
- a USB game pad
- a powered USB hub, which you need for a keyboard or a pad because the cart can't power them
- sound banks (`.SYX` files) in a folder called `PARROTFM` on the card

Pick Parrot FM in the cart's menu. The screen comes up at once. For the first half second the cart measures the console's speed, and after that you can play.

To go back to the menu, press RESET on the console. You can also hold both fire buttons and \* for 2 seconds, or Select and Start on a USB pad.

## The screen

![The main screen while the jam plays](docs/manual/main.png)

From the top:

- Next to the title is what's playing: STOPPED, SONG 1, SONG 2, XMAS or JAM. Under it is the part of the song (INTRO, VERSE, CHORUS, BREAK or ENDING), or PLAY ON for the jam.
- On the right are four beat lights, one for each beat of the bar. The light for the beat you're on comes on, and the first beat's light is red, so you can see where each bar starts. The tempo is under them.
- The waveform is the sound going to the TV, as it plays. It's a flat line when nothing is playing.
- The meters show how loud each of the eight parts of a song is: DRUMS, BASS, PAD, PLUCK, LEAD, VOICE, BREAK and STAB. They only move while a song plays.
- In the sound row, the arrows point to the sound you're playing. Next to it is FILT (for a synth or sample) or TONE (for an FM sound), with a slider. Under the sound is its bank and its number in the bank, such as 2/11.
- The blue keypad is controller 1, and shows what each key plays right now. The red one is controller 2's drums. A key lights up yellow while you hold it.
- Under the keypads is a reminder of what the fire buttons do.
- On the bottom line, LATE counts the times the cart fell behind with the sound, and should stay at 0. The other two numbers are the console's speed as Parrot FM measured it: the time between samples (in the Z80's clock ticks, T) and the samples each second (HZ).

## Controller 1: the instrument

| Control | What it does |
|---|---|
| Keypad | Plays the sound you picked |
| Stick left and right | The previous or next sound. Hold it to keep going, on into the next bank |
| Stick up and down | Opens or closes the filter (FILT), or makes an FM sound brighter or darker (TONE) |
| Left fire, a quick press | Starts the next piece of music: SONG 1, SONG 2, XMAS, JAM, then stop |
| Left fire, held | Opens the sound list |
| Right fire, held | Repeats the last half beat of everything, over and over. The longer you hold it, the faster it goes. |

## Controller 2: drums and the mix

| Control | What it does |
|---|---|
| Keypad | Drums and three samples. See the table below |
| Stick up | Thins out the whole mix (a high-pass filter) |
| Stick down | Muffles the whole mix (a low-pass filter) |
| Stick left or right | Sends everything into the echo while you hold it |
| Left fire, held | Repeats the last quarter beat |
| Right fire, held | Repeats the last eighth of a beat |

Controller 2's keypad:

| Key | On screen | Sound |
|---|---|---|
| 1 | KICK | Kick drum |
| 2 | SNAR | Snare |
| 3 | CLAP | Hand clap |
| 4 | HAT | Closed hi-hat |
| 5 | OPEN | Open hi-hat |
| 6 | TOM1 | High tom |
| 7 | TOM2 | Low tom |
| 8 | RIM | Rim shot |
| 9 | CRSH | Crash cymbal |
| \* | HEY | A shout |
| 0 | STAB | A short stab |
| # | SQWK | A parrot |

Both controllers play at once. While controller 1 plays a tune, someone else can play drums on controller 2.

## What the keypad plays

The twelve keys go in a phone's order: 1 to 9, then \*, 0 and #. What they play depends on the sound you picked, and the screen always shows it.

### Notes

Most sounds play the notes D, F, G, A and C, going up the keypad:

| | | |
|---|---|---|
| 1 D | 2 F | 3 G |
| 4 A | 5 C | 6 D |
| 7 F | 8 G | 9 A |
| \* C | 0 D | # F |

Every one of these fits every chord in the music, so there are no wrong notes. Keys 6 to \* are an octave above keys 1 to 5, and 0 and # go higher still. While a song plays, the keys move with its key changes, so they stay in tune. A note lasts as long as you hold its key.

### Chords

The PAD sound plays a chord on each key, and so can any FM sound (see [The sound list](#the-sound-list)):

| | | |
|---|---|---|
| 1 Dm9 | 2 B♭7 | 3 Gm9 |
| 4 Asus4 | 5 A7 | 6 F9 |
| 7 C9 | 8 C | 9 Dm7 |
| \* Gm7 | 0 Am7 | # Dm |

The screen writes these as DM9, BB7, GM9, A4 and so on. The first five are the chords the jam goes round.

### Slices

BREAK is a drum break cut into twelve pieces, CUT1 to CUT12. Each key plays one piece and stops the one before.

### Drums

The DRUMS sound puts the same twelve drums as controller 2 on controller 1.

### One key at a time

The console reads one key at a time on each keypad. If you press a second key while holding one, neither plays. Let go of one key before you press the next. A MIDI keyboard can play as many notes as you like.

## The sounds

There are three banks built in. The first, PARROT FM, has 11 synths, samples and drums:

| # | Sound | What it is |
|---|---|---|
| 1 | LEAD | A synth lead that plays one note at a time |
| 2 | BASS | A synth bass that plays one note at a time |
| 3 | KEYS | A soft electric keyboard |
| 4 | PAD | A warm synth pad that plays chords |
| 5 | PLUCK | A plucked synth |
| 6 | CHOIR | Voices singing "ah" (a sample) |
| 7 | STAB | A short stab (a sample) |
| 8 | HEY | A shout (a sample) |
| 9 | BREAK | A drum break cut into twelve slices (a sample) |
| 10 | PARROT | A parrot, in tune (a sample) |
| 11 | DRUMS | The drum kit |

All the samples were made for Parrot FM from scratch.

The other two banks have 32 six-operator FM sounds each.

FM KEYS+BAND has TINE PIANO, SOFT TINES, REED PIANO, GRAND, HONKY TONK, CLAV, HARPSI, DRAWBARS, CHAPEL, BRASS HIT, BRASS PAD, HORN SOLO, STRINGS, SLOW BOW, FIDDLE, CHOIR AH, SLAP BASS, SOLID BASS, SYNTH BASS, WOOD BASS, NYLON, JAZZ GTR, ZITHER, FLUTE, CLARINET, SAX, HARMONICA, TUBE BELL, VIBES, MARIMBA, GLOCK and STEEL PAN.

FM STRANGE has GLASS PAD, CRYSTALS, DIGI BELL, ICE RAIN, HOUSE BASS, ACID FM, GROWL BASS, WOBBLEBASS, METAL LEAD, SQUARE LD, WHISTLER, RIP LEAD, FM STAB, BIG HIT, GAMELAN, KALIMBA, TOY PIANO, MUSIC BOX, HARP, SITAR, BANJO, BAGPIPE, ACCORDION, PAN PIPES, TIMPANI, LOG DRUM, COWBELL, CYMBAL, SAUCER, ZAPPER, CHOPPER and PARROT FM.

After these come any banks you put on the card.

When you pick an FM sound, Parrot FM sets its volume so it sits about as loud as the others. Bass sounds play an octave or two lower on the keypad than the rest.

When you change sounds, the notes of the old one die away while the new one starts, so changing in the middle of a phrase doesn't cut anything off.

## The sound list

![The sound list, showing the FM KEYS+BAND bank](docs/manual/sound-list.png)

Hold controller 1's left fire for about a third of a second to open the list. The music keeps playing.

- The list shows one bank at a time, in three columns of eleven. The bank's name and number are at the top.
- The stick moves around the list. Going off the left or right side takes you to the bank before or after.
- The keypad plays the sound you're on. If you hold a key while you move, each sound plays as you reach it, which is a quick way to try a whole bank.
- In an FM bank, right fire switches the keypad between NOTES and CHORDS. With chords on, every FM sound except the basses plays the twelve chords. Chords stay on until you switch them off.
- Left fire closes the list.

![The keypad playing chords with an FM sound](docs/manual/chords.png)

## FILT and TONE

Push controller 1's stick up or down to change the sound you're playing. The slider on the sound row shows where you are, and the middle is where the sound started.

- For a synth or a sample, this is FILT, a filter. Up is brighter and down is darker and softer. It can go three octaves each way.
- For an FM sound, this is TONE. Up makes it brighter and buzzier, and down makes it rounder.

It moves smoothly while you hold the stick, so you can sweep it as you play. It goes back to the middle when you pick another sound.

## The music

Each quick press of controller 1's left fire starts the next piece of music from the beginning:

| Top of the screen | What it is |
|---|---|
| STOPPED | Nothing plays. This is where Parrot FM starts |
| SONG 1 | A song with the synths, samples and drums, at 112 beats a minute |
| SONG 2 | A song with the FM sounds: tine piano, slap bass, marimba, strings and bells |
| XMAS | A Christmas song with sleigh bells, at 150 beats a minute with a swing. It's in F, and the last chorus goes up to G |
| JAM | Drums and bass for four bars, then a pad joins for four. It goes round until you stop it |

Another press after JAM stops the music. The songs stop by themselves at the end, and the screen goes back to STOPPED.

The three songs go INTRO, VERSE, VERSE, CHORUS, BREAK, CHORUS and ENDING. You can play along with any of them. Controller 1's notes and chords follow each song's key, and the echo and repeats follow its tempo.

## Effects for the whole mix

These change everything you hear, the music and what you play.

### Repeat

Hold controller 1's right fire and the last half beat plays over and over. Keep holding it and it gets shorter every eight times round, so it speeds up like a drum roll. Let go and everything carries on. Controller 2's left fire does the same with a quarter beat and its right fire with an eighth. The music keeps going underneath, so letting go on the first beat of a bar lands you back in time. This works with the music stopped too, on whatever you're playing.

### Filter

Hold controller 2's stick down to muffle everything, as if it's in the next room. Hold it up to thin everything out. Let go and it comes back. On a USB pad, the right stick does this, and how far you push it sets how much.

### Echo

Push controller 2's stick left or right and everything goes into the echo until you let go. The echoes carry on after that. It's a good way to end a phrase or a piece. Many sounds also have some echo and reverb built in, which is always on.

## A USB MIDI keyboard

Plug the keyboard into a powered USB hub, and the hub into the cart. The keyboard plays the sound you picked, the same one as controller 1's keypad.

| On the keyboard | What it does |
|---|---|
| Keys | Play the sound at the note you press, as hard as you press. These are single notes even when the keypad plays chords |
| Pitch bend | Up to two semitones up or down |
| Sustain pedal (controller 64) | Holds the notes |
| Mod wheel (controller 1) | Vibrato for an FM sound. For the others it's the filter, and the middle of the wheel is where the sound started |
| Controller 74 | FILT or TONE, like controller 1's stick |
| Program change | Picks a sound in the bank you're in: 0 is the first |
| Bank select (controller 0) | Picks a bank by its number, and its first sound: 0 is PARROT FM, 1 is FM KEYS+BAND, 2 is FM STRANGE, then the card's banks in the list's order |
| All notes off (controller 120 or 123) | Stops every note |
| Channel 10 | Plays the drums, with the usual drum note numbers (35 to 59): kicks, snares, clap, hats, toms, rim and cymbals |

With DRUMS picked as the sound, the keyboard plays all twelve drums on the other channels too. Each octave goes C kick, C♯ snare, D clap, D♯ hat, E open hat, F high tom, F♯ low tom, G rim, G♯ crash, A shout, A♯ stab and B parrot.

## A USB game pad

A game pad works like controller 1, through a powered USB hub. Parrot FM uses the first pad you plug in.

| On the pad | What it does |
|---|---|
| D-pad or left stick | Controller 1's stick |
| Bottom face button | Left fire |
| Right face button | Right fire |
| Top face button | Keypad \* |
| Left face button | Keypad # |
| Right stick up and down | Thins out or muffles the whole mix, like controller 2's stick |
| Select and Start, held 2 seconds | Back to the cart's menu |

A pad only has two of the keypad's keys, so it suits picking sounds and running the effects while the keypad or a MIDI keyboard plays.

## More sound banks

Parrot FM reads sound banks made for the six-operator FM keyboards of the 1980s. You can find lots of them online, as `.SYX` files.

1. Make a folder called `PARROTFM` at the top of the card.
2. Copy the `.SYX` files into it.
3. Start Parrot FM. The banks come after the three built in, in order of their names.

- A bank has 32 sounds. Its name in the list comes from the file's name.
- A file can hold several banks. They show up as NAME, NAME 2, NAME 3 and so on. Parrot FM reads the first 128 KB of a file, which is about 30 banks.
- A file of single sounds becomes one bank. Any places left over repeat its first sound.
- Parrot FM reads up to 63 banks from the card.
- It doesn't look in folders inside `PARROTFM`, so you can keep spare banks in one.
- You can also open a `.SYX` file from anywhere on the card in the cart's menu. Parrot FM starts with that bank first.

## Your first jam

This takes about ten minutes.

1. Press controller 1's left fire quickly four times, until the top of the screen says JAM and PLAY ON. Drums and bass start.
2. Watch the four beat lights. The red one is the first beat of each bar. The jam changes chord every bar, four bars to a round.
3. Push the stick right until the sound row says PAD. The keypad on screen now shows chord names.
4. Play the jam's chords. Press each one as the red light comes on, and hold it through the bar:

   | Bar | Key | Chord |
   |---|---|---|
   | 1 | 1 | Dm9 |
   | 2 | 2 | B♭7 |
   | 3 | 3 | Gm9 |
   | 4 | 4, then 5 halfway through | Asus4, then A7 |

   Then start again from key 1. Let go of each key before you press the next. After four bars the jam adds a pad, so for the next four you're playing along with it.
5. Add a tune. Push the stick right once more for PLUCK, or back to LEAD, and play anything on keys 1 to 9. Every note fits, so try short phrases. Phrases that end on 1 or 6 (both D) sound finished, and ones that end on 4 (A) sound like they want to go on.
6. Hold the stick up for a few seconds while you play to open the filter, then bring it back down.
7. Add drums on controller 2. Press 3 (CLAP) on the second and fourth beats. Hit 9 (CRSH) on the red light at the start of a round, and try # (SQWK) for the parrot.
8. Build up to a drop. In the last bar of a round, hold controller 1's right fire, and the repeat speeds up toward the end of the bar. Let go exactly on the red light and the jam drops back in.
9. Break it down. Hold controller 2's stick down for a whole round, so everything sounds far away, and let go on a red light.
10. Try an FM sound. Hold left fire to open the list. Push the stick right to go into FM KEYS+BAND, then move up to TINE PIANO, at the top of the first column. Press right fire to turn CHORDS on, then left fire to close the list. Play the chords from step 4 again on the tine piano.
11. On your last chord, push controller 2's stick to the side to send it into the echo. Press left fire to stop the jam, and let the echo die away.

Parrot FM doesn't record or save yet. To keep a jam, record the sound from the console or the TV.

## If something's wrong

### CHOIR, STAB, HEY, BREAK and PARROT are silent

If the bottom line says NO PSRAM: THE SAMPLES ARE OFF, the cart's extra memory didn't start. The synths and FM sounds still work. Turn the console off and on again.

### The MIDI keyboard or game pad does nothing

Both need a powered USB hub between them and the cart. If it still does nothing, go back to the menu and start Parrot FM again with it plugged in.

### My banks aren't in the list

Check that the folder is called `PARROTFM`, that it's at the top of the card, and that the files end in `.SYX`. Banks in folders inside it aren't read, and only the first 63 banks are.

### Two keys at once don't play

The console reads one key at a time on each keypad. Let go of one key before pressing the next.

### LATE isn't 0

The cart fell behind with the sound and a moment of it repeated. If this happens, please report it, along with what was playing.
