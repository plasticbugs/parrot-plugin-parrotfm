# Parrot FM manual

Parrot FM turns the ColecoVision into a synth, sampler and drum machine. You play it on the controllers' keypads, a USB MIDI keyboard, a USB game pad or a music program on a computer. It has 75 sounds, four pieces of music to play along with, and effects for the whole mix. You can record your own songs and save them on the card, and it can load more FM sounds from the card too.

To start playing straight away, go to [Your first jam](#your-first-jam). To record something, go to [Your first song](#your-first-song).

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
- [A computer](#a-computer)
- [A USB game pad](#a-usb-game-pad)
- [More sound banks](#more-sound-banks)
- [Your own songs](#your-own-songs)
- [Recording](#recording)
- [The SONG page](#the-song-page)
- [The STEPS page](#the-steps-page)
- [Saving and loading](#saving-and-loading)
- [Your first jam](#your-first-jam)
- [Your first song](#your-first-song)
- [If something's wrong](#if-somethings-wrong)

## Before you start

You need:

- a Parrot Cart, with `PARROTFM.CVP` in the card's `PLUGINS` folder
- controller 1

These are optional:

- controller 2, for drums, the mix effects and recording
- a USB MIDI keyboard
- a USB game pad
- a computer and a USB cable, to play it from a music program
- a powered USB hub, which you need for a keyboard or a pad because the cart can't power them
- sound banks (`.SYX` files) in a folder called `PARROTFM` on the card

Pick Parrot FM in the cart's menu. The screen comes up at once. For the first half second the cart measures the console's speed, and after that you can play.

To go back to the menu, press RESET on the console. You can also hold both fire buttons and \* for 2 seconds, or Select and Start on a USB pad.

## The screen

![The main screen while the jam plays](docs/manual/main.png)

From the top:

- Next to the title is what's playing: STOPPED, SONG 1, SONG 2, XMAS, JAM, or MY SONG for your own. Under it is the part of the song (INTRO, VERSE, CHORUS, BREAK or ENDING), PLAY ON for the jam, or where your song is, such as A 2.3 for pattern A, bar 2, beat 3. While you record it says REC, or COUNT during the count-in.
- On the right are four beat lights, one for each beat of the bar. The light for the beat you're on comes on, and the first beat's light is red, so you can see where each bar starts. The tempo is under them.
- The waveform is the sound going to the TV, as it plays. It's a flat line when nothing is playing.
- The meters show how loud each of the eight parts of a song is: DRUMS, BASS, PAD, PLUCK, LEAD, VOICE, BREAK and STAB. They only move while a song plays. For your own song they show its tracks, and the track for the sound you're playing is yellow.
- In the sound row, the arrows point to the sound you're playing. Next to it is FILT (for a synth or sample) or TONE (for an FM sound), with a slider. Under the sound is its bank and its number in the bank, such as 2/11.
- The blue keypad is controller 1, and shows what each key plays right now. The red one is controller 2's drums. A key lights up yellow while you hold it.
- At the bottom is a reminder of what the fire buttons do. The left two are controller 1's, and the right two are controller 2's.

## Controller 1: the instrument

| Control | What it does |
|---|---|
| Keypad | Plays the sound you picked |
| Stick left and right | The previous or next sound. Hold it to keep going, on into the next bank |
| Stick up and down | Opens or closes the filter (FILT), or makes an FM sound brighter or darker (TONE) |
| Left fire, a quick press | Starts the next piece of music: SONG 1, SONG 2, XMAS, JAM, then stop. While your own song plays, it stops it |
| Left fire, held | Opens the pages: the sound list, then SONG, then STEPS. A quick press comes back |
| Right fire, held | Repeats the last half beat of everything, over and over. The longer you hold it, the faster it goes. |

## Controller 2: drums and the mix

| Control | What it does |
|---|---|
| Keypad | Drums and three samples. See the table below |
| Stick up | Thins out the whole mix (a high-pass filter) |
| Stick down | Muffles the whole mix (a low-pass filter) |
| Stick left or right | Sends everything into the echo while you hold it |
| Left fire | RECORD: starts and stops recording your song |
| Right fire | PLAY: plays your song, or stops it |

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

Both controllers play at once. While controller 1 plays a tune, someone else can play drums on controller 2. When you record, both are recorded.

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

Hold controller 1's left fire for about a third of a second to open the list. The music keeps playing. Hold it again for the [SONG page](#the-song-page), and again for the [STEPS page](#the-steps-page). The bottom row shows which page you're on.

- The list shows one bank at a time, in three columns of eleven. The bank's name and number are at the top.
- The stick moves around the list. Going off the left or right side takes you to the bank before or after.
- The keypad plays the sound you're on. If you hold a key while you move, each sound plays as you reach it, which is a quick way to try a whole bank.
- In an FM bank, right fire switches the keypad between NOTES and CHORDS. With chords on, every FM sound except the basses plays the twelve chords. Chords stay on until you switch them off.
- A quick press of left fire closes the list.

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

Hold controller 1's right fire and the last half beat plays over and over. Keep holding it and it gets shorter every eight times round, so it speeds up like a drum roll. Let go and everything carries on. The music keeps going underneath, so letting go on the first beat of a bar lands you back in time. This works with the music stopped too, on whatever you're playing.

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

While Parrot FM records, what you play on the keyboard is recorded too, and channel 10 goes on the drums track.

With DRUMS picked as the sound, the keyboard plays all twelve drums on the other channels too. Each octave goes C kick, C♯ snare, D clap, D♯ hat, E open hat, F high tom, F♯ low tom, G rim, G♯ crash, A shout, A♯ stab and B parrot.

## A computer

You can play Parrot FM from a music program on a computer, with no hub. Plug the cart's USB-C port straight into the computer, then pick Parrot FM in the cart's menu. The computer gets a MIDI device called Parrot Cart MIDI. Pick it as the MIDI output in your program, and what the program sends plays the same way a MIDI keyboard's notes do (the table above). While Parrot FM records, that's recorded too.

- Plug the cable in before you start Parrot FM. For the first second and a half it looks for a computer, and if there's none it uses the hub's keyboards and pads instead. It doesn't look again until you start it again.
- The first time, a Mac may ask whether to allow the accessory to connect. Until you allow it, the TV says ALLOW THE CART ON THE COMPUTER, and you have a minute. Then it says COMPUTER MIDI: PARROT CART MIDI.
- With a computer plugged in, the hub's keyboards and pads don't work. It's one or the other.
- Parrot FM only listens. It sends nothing back to the computer.

## A USB game pad

A game pad works like controller 1, through a powered USB hub. Parrot FM uses the first pad you plug in.

| On the pad | What it does |
|---|---|
| D-pad or left stick | Controller 1's stick |
| Bottom face button | Left fire |
| Right face button | Right fire |
| Top face button | Keypad \* |
| Left face button | Keypad # |
| L shoulder button | RECORD, like controller 2's left fire |
| R shoulder button | PLAY, like controller 2's right fire |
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

## Your own songs

A song has 16 patterns, A to P, and each pattern has eight tracks. The first track is DRUMS. Each of the other seven plays one sound, so a song can use seven sounds and the drums.

A pattern is 1, 2, 4 or 8 bars long, and starts at 4. While you record, it goes round and round, so you can add a part each time round. Then you can put patterns in a row to make a whole song.

The song keeps each track's sound, with its level and its FILT or TONE. An FM sound's settings are saved in the song, so it plays the same even if its bank isn't on the card any more.

You need the cart's extra memory to record. Without it the screen says NO PSRAM: IT CAN'T RECORD.

## Recording

![Recording a bass line over the drums and a lead](docs/manual/recording.png)

Press controller 2's left fire to start recording. Four clicks count you in, one bar at the song's tempo, and the top of the screen says COUNT. Then it says REC, and everything you play on either keypad, or on a MIDI keyboard, goes into the pattern you're on.

- Press left fire again to stop recording. The pattern keeps playing, so you can listen back.
- Press it while the pattern plays to start recording again at once, with no count-in. This is how you add a part.
- Press controller 2's right fire to stop.
- A note played just before the count-in ends goes on the first beat.

Notes go on the track for their sound. The first time you record with a sound, the song gives it a free track, and its name appears on the meters. Drums always go on the DRUMS track. If you change a sound's FILT or TONE and record with it again, the whole track takes the new setting.

While you record, a click plays on every beat, louder on the first beat of each bar. You can turn it off on the SONG page. The count-in always clicks.

TIDY TIMING on the SONG page moves what you play onto the nearest sixteenth note. FULL puts each note right on it, HALF moves it halfway there, and OFF leaves it where you played it.

To take back a take, use UNDO on the SONG page. It takes back everything since you last pressed RECORD.

## The SONG page

![The SONG page](docs/manual/song-page.png)

Hold controller 1's left fire twice to get here. The stick moves up and down the list. Left and right change the setting, and right fire does the ones that are actions. Your song's name is at the top, and NOT SAVED while it has changes.

| Setting | What it does |
|---|---|
| PATTERN | The pattern you record into, edit and play from. EMPTY means it has no notes. Changing it while the song plays jumps to that pattern |
| BARS | How long the pattern is: 1, 2, 4 or 8 bars |
| PLAYS | How many times the pattern plays when PLAY is THE SONG, 1 to 16 |
| PLAY | THIS PATTERN plays the pattern round and round. THE SONG plays from this pattern on, each one PLAYS times, skipping empty ones, and then stops |
| TEMPO | 40 to 250 beats a minute |
| SWING | 0 to 40. It pushes every other sixteenth note a little later. It starts at 10 |
| TIDY TIMING | FULL, HALF or OFF. See [Recording](#recording) |
| CLICK | ON or OFF, the click while you record |
| COPY IT TO | Pick a pattern, and right fire copies this pattern there, with its length. USED means that one has notes, and you press right fire twice to copy over them |
| CLEAR TRACK | Pick a track, and press right fire twice to clear it in this pattern |
| UNDO | Takes back the last change: a take, a copy, a clear, or a step on the STEPS page. Press it again to put the change back |
| SAVE | Saves the song now, under the name shown |
| SAVE AS NEW | Saves it under a new name, and keeps the old file too |
| LOAD | Pick a song on the card, and right fire loads it. If your song has changes that aren't saved, press right fire twice |
| NEW SONG | Starts an empty song. If yours has changes that aren't saved, press right fire twice |

## The STEPS page

![The STEPS page](docs/manual/steps-page.png)

Hold controller 1's left fire three times to get here. It shows one bar of the pattern as a grid: the eight tracks going down, and the bar's sixteen steps going across. The bar number is at the top. The square on the beat ruler shows the step playing.

On the DRUMS track each drum is a letter: K kick, S snare, C clap, H hat, O open hat, L and M the toms, R rim, X crash, Y shout, B stab and Q parrot. On the other tracks a note shows as its name, such as D2 or F#4, where it starts, and dashes show how long it lasts. A chord shows its lowest note and a +.

- The stick moves the cursor. Up and down change the track, and left and right change the step. Moving past the end of a bar shows the next one.
- On the DRUMS track, controller 1's keypad puts that drum on the step, or takes it off if it's already there. The cursor stays, so you can put several drums on one step.
- On another track, the keypad puts the note or chord the track's sound plays on that key on the step. It lasts until the next note on the track, a bar at most, and the cursor moves on a step.
- An empty track takes the sound you're playing. Under the grid, KEYPAD shows which sound that is.
- Right fire takes out what starts on the step.
- Under the grid is the track's name and the notes that start on the step.

Press PLAY to hear the pattern while you edit it.

## Saving and loading

Songs are saved in `PARROTFM/SONGS` on the card, as `.PFM` files. Parrot FM makes the folder.

You don't have to save. When nothing is playing and nothing has been played for 5 seconds, Parrot FM saves your song's changes by itself. The first time, it names the song SONG1, then SONG2 for the next one, and so on. You can rename a file on a computer. Keep the name to 16 letters and numbers, and keep `.PFM` on the end.

While it saves, the sound goes quiet for a moment and the top of the screen says SAVING, then SAVED. Each save writes a spare copy first, so if the power goes off in the middle, one of the two is whole. A spare copy left on the card (a `.NEW` file) shows in the LOAD list under the song's name and loads like the song.

To load a song, use LOAD on the SONG page. The list holds up to 48 songs, in order of their names. You can also open a `.PFM` file in the cart's menu, and Parrot FM starts with that song.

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

To keep what you played, record it as a song: see [Your first song](#your-first-song).

## Your first song

This takes about fifteen minutes. You need controller 2.

1. Press controller 2's left fire. Four clicks count you in, then the top of the screen says REC. The pattern is four bars long and goes round every 8 or 9 seconds at 112 beats a minute.
2. On controller 2, press 1 (KICK) on the first and third beats. Watch the beat lights: the first is red. The next time round you'll hear your kicks play back.
3. On the next times round, add 2 (SNAR) on the second and fourth beats, then 4 (HAT) between the beats.
4. Press controller 2's left fire to stop recording. The pattern keeps playing.
5. Push controller 1's stick right to BASS. Press controller 2's left fire at the start of a round to record again, and play 1 (D) and 4 (A) on controller 1. BASS appears on the meters: it has its own track. Press left fire again when you're done.
6. To take back a mistake, hold controller 1's left fire twice for the SONG page. Move the stick down to UNDO and press right fire. That takes back the last take, and pressing it again puts it back.
7. Hold left fire once more for the STEPS page. Move to a note with the stick and press right fire to take it out, or press a key to put one in.
8. Press controller 2's right fire to stop. Five seconds later the top of the screen says SAVED SONG1.
9. Make a second part. On the SONG page, go to COPY IT TO, pick B and press right fire. Change PATTERN to B, press RECORD, and play a new tune over the copy. Stop it when you're done.
10. Play it all. Set PATTERN back to A, set PLAY to THE SONG, and press controller 2's right fire. Pattern A plays, then B, and then it stops. Set PLAYS to 2 for a pattern to hear it twice.

## If something's wrong

### CHOIR, STAB, HEY, BREAK and PARROT are silent

If the bottom of the screen says NO PSRAM: THE SAMPLES ARE OFF, the cart's extra memory didn't start. The synths and FM sounds still work. Turn the console off and on again.

### The MIDI keyboard or game pad does nothing

Both need a powered USB hub between them and the cart. If it still does nothing, go back to the menu and start Parrot FM again with it plugged in.

### The computer doesn't show Parrot Cart MIDI

Plug the cart's USB-C port straight into the computer, with no hub, before you start Parrot FM. If it was plugged in after, go back to the menu and start Parrot FM again. On a Mac, if the TV says ALLOW THE CART ON THE COMPUTER, click Allow in the message on the Mac.

### My banks aren't in the list

Check that the folder is called `PARROTFM`, that it's at the top of the card, and that the files end in `.SYX`. Banks in folders inside it aren't read, and only the first 63 banks are.

### NO FREE TRACK: CLEAR ONE FIRST

All seven tracks have sounds with notes. Record with one of the song's sounds, which go on their own tracks, or clear a track in every pattern that uses it (CLEAR TRACK on the SONG page). A track with no notes left takes the next new sound.

### NOT SAVED

The top of the screen says why: NO CARD, THE CARD IS FULL, THE CARD SAID NO, or READ BACK WRONG (what was written didn't read back the same). Your song is still there. Parrot FM tries again by itself a minute later, or you can use SAVE on the SONG page. If it keeps failing, try SAVE AS NEW, or another card.

### My song isn't in the LOAD list

Check that it's in `PARROTFM/SONGS`, that it ends in `.PFM`, and that its name has 16 letters or fewer before the `.PFM`. The list holds 48 songs.

### Two keys at once don't play

The console reads one key at a time on each keypad. Let go of one key before pressing the next.
