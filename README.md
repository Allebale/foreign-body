# Foreign Body

A level and its mod for the Super Mario Sunshine PC port. Mario was swallowed, and the body takes him for a virus:
fight up from the stomach through the gullet, heart, lung and throat, and out through the nose.

- **Install:** unzip the release's zip, put its `foreign-body` folder into the game's `mods` folder, and install its `foreign-body.smsworld` as a level file in the launcher.
- **Needs:** FLUDD Weapons 1.6.0, Brutal Mario 1.2.0 and First Person 1.3.2.
- **Music:** none is included. Put `body.mp3`, `fight.mp3` and `boss.mp3` into the mod's `music` folder.
- Its settings are in the game's Mods menu (F1).

Build: `cmake -S . -B build -DSMS_MODS_OUT=<the game's mods folder> && cmake --build build`.
How the level is made: `README-FOR-CLAUDE.md`.

## Credits

- **Super Mario Sunshine** and its characters belong to **Nintendo**. This is a fan-made mod, not made or endorsed by Nintendo.
- The enemies' voices are from **Freedoom** (`mod/sounds/freedoom-license.txt`).
- MP3s are played with the decoder in `src/third_party`.
- The level and the mod are by Allebale.
