# Blown Reed (VST3)

**Status:** 0.1.0 built and installed with a plain window, 2026-12-26; Stephen has tried it and likes the sound. He likes the rendered window too. Cards, Play again and Drag as WAV are in. Help, About and the manual are in. Public on GitHub, with a release and a place on the web page, as he asked. **From:** Stephen. Takes in `E:\Claude\Ideas\filtered-reed-vst3.md`.

A vintage button melodica as the starting point, played from a MIDI keyboard, with the **modulation wheel as the breath**. Then the stranger uses: plate, ring modulator, tape echo, and the bass filtered away as in *Blue Veils and Golden Sands*.

## The instrument in the pictures
- Soprano, green: 25 buttons in two rows, C to C by the pattern of black ones. Alto, red: F to F. Cream mouthpiece and naturals, black sharps. (A later piano-keyed one is also pictured.)
- Octaves are to be confirmed; C4 to C6 and F3 to F5 are assumed.

## The model
- A tongue swings through its slot; air passes when it is clear; what is heard is the change in the flow.
- **Breath** sets loudness and brightness together, and flattens the pitch as it rises. A published study of an organ reed found the pitch falling steadily with pressure; the amount used here (16 cents) is a guess.
- Big reeds speak later. Chords share one breath, so each reed gets less.
- A key half down makes the pitch sag. On a keyboard: pitch bend.
- **Not measured:** the box's resonances, breath noise, speaking times. A clean recording of a real one, soft to loud, would settle them.

## Decided by Stephen, 2026-12-26
- The filtering is important; "Bass filtered away" and "All together" are the sounds to aim for.
- The ring modulator is less musical by itself, but stays because "All together" uses it. It works on the drone unless told otherwise.
- Drag as WAV exports the last phrase played, breath and all, as Stephen agreed.

## Decided in building
- A phrase begins with the first key after a pause and ends when no key has been down for two seconds; three minutes at most. It is kept as notes, breath and bends, and made into sound with the settings as they are at the time of the export. It is not saved with the song; the cards are.
- A card brings its sound back in silence. Play again plays the last phrase with it.
- The About card is a tribute to Delia Derbyshire, agreed with Stephen. Its source is the Radio Scotland interview on WikiDelia. It says plainly that hers were square waves, not a reed.
- The manual: `plugin_tests picture build/checks/window.png 3 2`, then `manual/build.py build/checks`, then build again, which copies the PDF into the plugin.
- The drone plays its own note and chord, and blows itself. It starts when it is switched on or, after a preset or song is loaded, at the first key. It ends with its switch or when the song stops. Keys below a split can play it instead. (The first version had only the split, so Stephen heard no drone.)
- The three reeds have different waveforms, all guessed: soprano thin, alto round, bass buzzing and an octave down. (At first they differed only in the box's resonances, which could not be heard.) Tests now compare them, plain and filtered.
- The instrument in the window is red, at Stephen's request.
- Four filters in a row, each with a switch. Most of the loudness they take is given back.
- Wheel at zero is silent; key velocity can blow instead. CC2 works as well as the wheel.

## To settle
- One voice through each treatment, or an order that can be changed?

## The plugin, proposed
Reed (soprano, alto, and lower), filters in a row, ring modulator, tape echo, plate. The window: our own model of the instrument, buttons lighting as they are played, no maker's name. Cards, presets, drag as WAV, Help and About as before.

## Order of work
1. Stephen chooses from the trials (`trial/`). 2. Engine in C++. 3. Plugin with a plain window. 4. Rendered window. 5. Manual, Help, About.
6. Done: the photographs are in `E:\Claude\Blown Reed Sources`: they are other people's, one with a stock library's watermark.
