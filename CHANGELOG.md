# Changelog

## 0.1.0

First release.

### Added
- Runs natively on Windows 10/11, Linux, Steam Deck and Android
- Gamepad support, including Android handhelds' built-in controls and the Steam Deck
- Touch controls on phones and tablets
- Remappable keyboard and gamepad controls
- Save states: quick save and quick load, kept between sessions
- Autosave on Android when the app goes to the background
- Rewind (up to 30 seconds) and fast-forward (2x to 8x)
- Full screen, sharp or smooth scaling, and screen filters (Scanlines, CRT, LCD)
- Option to hide the white border around the play area (hidden by default)
- Music on an emulated OPL3 (Sound Blaster), so no MIDI device is needed, or your own SoundFont
- Separate volume for music and sound effects
- Option to turn on the original's cheat keys, which the game had no way to enable
- Port menu and Port Settings, with an About page
- Android setup screen that imports the game from a zip, files or a folder
- Game files found in any letter case, and folders with any characters in their names
- Uses the original's saved games (MICRO1.GSF) and settings as they are
- Saves and settings go to your user folder when the game folder can't be written to

### Fixed
- No longer needs 16-bit Windows: the original can't run on 64-bit Windows
- The game no longer writes WAVEMIX.INI into the Windows folder
- A ladder could move MicroMan to a random spot (the original read an unset value)
- Reading past the end of tables when drawing, which could crash on modern systems
- A colour could come out random when the palette was mapped to 16 colours
