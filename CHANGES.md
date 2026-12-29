# OASE – changes

The newest first. Pull requests write their notes under "## Unreleased" and leave VERSION alone: after the merge
into main the release is made by itself (auto-release.yml), the downloads are built into it, and the website and
the Discord post follow.

## Unreleased

## 2.3
- Fix: a note no longer rings on forever when the DAW ends it on another MIDI channel than it began, or begins it on two

## 2.2
- The filter envelope now opens the filter all the way: with CUTOFF closed and the envelope amount at its end it used to stop short of the top. The lower half of the amount knob is as before, the upper half reaches further. Your projects and presets sound as they did. <!-- no-announce -->

## 2.1
- MPE: the slide (CC 74) no longer shuts the filter on controllers that start it at 0 (like the Osmose). New MPE SLIDE menu: UP ONLY (new default), AROUND KNOB (the old way, kept by older projects) or OFF, plus its depth. <!-- no-announce -->

## 2.0
- Turning a knob or automating it is smooth now: levels, effects and modulation amounts no longer move in small steps <!-- no-announce -->

## 1.9
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 1.8
- Windows: less CPU load while knobs move or are automated with the window open <!-- no-announce -->
- Resizing the window is smoother: the panel is stretched while you drag and drawn sharp once it stands still <!-- no-announce -->

## 1.7
- The built-in manual (?) and the tooltips speak of the new panel <!-- no-announce -->

## 1.6
- New front panel: every knob, key and LED is a real 3D model, rendered under one studio lamp, and the knobs really turn - flutes, shadow, both white dots
- Everything on one grid: OSC and FILTER as clean ovals, the three envelopes side by side, VOICE in the dark strip at the left, the ribbon and the logo along the bottom
- New lettering in capitals, larger and easier to read, on the panel and on the fader page; the display stays readable in a small window
- The ribbon as a real one: a woven strap between two moulded holders; it gives way under the finger, and with HOLD you see where it was left
- The display like the real ones of its time: 240 x 64 dots, tall narrow letters, PROG / NAME / STATUS over the program, the value of a knob just turned in large letters, and tabs along its foot that open PROG, MATRIX, ARP, LFO and FX with a click

## 1.5
- Fix: the echo no longer chirps when its TIME is thrown from one end to the other, and the first echo after a program change is in tune at once. <!-- no-announce -->

## 1.4
- The window opens smaller the first time: at most 70 % of the screen, so it fits inside a DAW's own frame; a size you have set yourself stays as it is <!-- no-announce -->

## 1.3
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 1.2
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.5
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.4.17
- Sound: VCM key follow - each voice card now also has its own slight tuning scale, spot on at middle C and a few cents sharp or flat towards the ends of the keyboard, like the expo converters of real voice cards. <!-- no-announce -->

## 0.4.16
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.4.15
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.4.14
- Filter: the resonance gives out towards the very top, as an analogue filter's does - no piercing whistle with the cutoff and resonance all the way up. Self-oscillation below 10 kHz plays as before. <!-- no-announce -->

## 0.4.13
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 0.4.12
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.4.11
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 0.4.10
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.4.9
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.4.8
- MPE now switches itself on as soon as an MPE controller plays (or sends its MPE message) - no setting needed. The MPE switch still forces it on. <!-- no-announce -->

## 0.4.7
- The brand on the panel now carries our own /// mark instead of the old "SD" letters.

## 0.4.6
- Fix: knobs and caps are fully solid - nothing shows through them anymore.

## 0.4.5
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.4.4
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 0.4.3
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.4.2
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 0.4.1
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 0.4.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - CARAVAN AT DUSK (pad), OASIS BRASS (poly) and DUNE BASS (bass). OASE is an instrument to learn, not a preset dispenser
- Already had OASE? Your own programs stay right where they are, and the old factory programs are kept for you in Programs/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 0.3.0
- Fix: FADERS page - a lit LED's glow is no longer cut off at the list's edge
- Delay: ping-pong now even on both sides, new PONG-PING mode, the right side at its own time (3/4, 2/3, 1/2 … 2x), and a MONO switch – on the fader page and the DELAY page

## 0.2.3
- New: VCM (the programs menu): every voice gets its own small, fixed character - a few cents off, a filter a little brighter or darker, a touch louder or quieter - like a real instrument built from voice cards. OFF by default, so existing sounds stay as they are
- New: CLAP version in every download (Windows: put the .clap into C:\Program Files\Common Files\CLAP, Linux: ~/.clap; the Mac installer does it for you)
<!-- no-announce -->

## 0.2.2
- Fader page tidied up: the display sits big in the first row (as large as on the panel), the LED switches stacked in pairs, longer faders, larger print; the help key no longer covers the display
- The display behind glass: a soft reflection of the studio's ceiling lamp and a little dust; every fader cap sits and wears a little differently; light wear and dust over the whole surface

## 0.2.1
- Panel light: a softbox up on the left - soft shadows falling down to the right, no longer cut off under the big knobs; the knob names sit a little lower; more room at the bottom of the CONTROL section; the swtdr34mz tag now sits over the EFFECTS
- The swtdr34mz mark larger, printed in black; the SD/OASE logo smaller and aged like a 30-year-old sticker (flat colours, dull chrome, rubbed through, chipped edges); the cup ring, pedal feet and pen marks are gone, the metal round it just scuffed and lightly scratched

## 0.2.0
 New look: silver metal with neon fields grown round the controls, in the spirit of the original's panel - NEON CYAN, or NEON ORANGE with the new ORANGE key. Knobs as on the original (deep flutes, flat white caps, a white dot as pointer), larger print everywhere, a 90s logo, one 16:9 window with the ribbon long along the bottom.
- Mod matrix on the display: click a slot's SRC or DST for its list, drag its AMT up and down (Shift: fine, double-click: none). A click on the matrix no longer opens the programs - only the display's top line does there. (Thanks Emiliohlz22!)

## 0.1.6
- Fix: turning the chorus mix up from zero no longer clicks: its line keeps taking the sound while it is out.
- Tests: a click test (wave, the effects in and out, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 0.1.5
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 0.1.4
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 0.1.3
- Fix: your own patches stay selected. After WRITE (or loading one of yours) the panel no longer jumps back to the last factory patch, and a project or DAW preset now remembers which patch was open, yours included (Cubase). (Thanks for the reports on Discord!)
- The release now follows each merge by itself (as in the other plugins). <!-- no-announce -->
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 0.1.2
- EFFECTS: the LEDs now show which effects are on (lit = its MIX is up and the effects are on), clearly - before, the open page lit and an effect in use only glowed faintly. The key of the open effect page stays held down.
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 0.1.1
The display sharp at every window size: its dots sit on whole screen pixels, no more stripes over the text and the lit bars.

## 0.1.0
First release: a big analog-style polysynth, a desktop instrument without keys.
Two oscillators per voice: SQR, SAW, TRI and SINE switched in together, pulse width and PWM, semitone, cents, fine, OSC 2 FM, hard or soft sync.
SOURCES: both oscillators, a sub under each, ring mod, white / pink / red noise and FEEDBACK.
FILTER 1 (2-pole: low, high and band pass at once) and FILTER 2 (4-pole), fed from the mix, FILTER 1's notch or its band pass; filter bypass.
OUTPUT mix with band pass invert and an unfiltered DIRECT signal.
Three seven-stage envelopes (delay, attack, decay 1, D2 level, decay 2, sustain, release 1, R2 level, release 2) with LOOP and DYNAMICS.
Three LFOs and a sample & hold, an eight-slot modulation matrix, the ribbon.
POLY, MONO and UNISON (2 to 16 voices a key), portamento, the arpeggiator, up to 32 voices, MPE.
Analog distortion, phaser, chorus / flanger, delay and reverb.
The graphic display with eight soft knobs, in yellow-green or blue.
The panel in champagne brushed aluminium or graphite, as the long top or compact (three rows, fits 1920 x 1080); the fader page with every parameter.
Ten factory programs of our own, your own programs, phone remote, tooltips and the ? manual.
