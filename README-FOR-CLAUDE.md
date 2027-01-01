# Foreign Body: source

Allebale's level + mod for the Super Mario Sunshine PC port, made the way Hell's Reckoning was (its README's rules hold here too: short plain answers,
ask before any push or release, own designs only, sounds are recordings with a free licence, say what is not tested in the real game).
Mario was swallowed and the body takes him for a virus: stomach, gullet, artery, heart, lung, windpipe, throat, nose, out with a sneeze.

- `tools/carve.py` the hollows (distance field; its own numbers, `OFF` moves all of it at the end), `level.py` what stands where, light, models, `props.py`, `textures.py`,
  `creatures.py` (makes mod/models/body.bin), `data.py` (makes src/level_data.h), `export.py` (makes levels/foreign-body.smsworld), `walk.py` / `recs.py` / `sheet.py` pictures.
- `python3 tools/creatures.py`, then `./build-level.sh`: all of it again, then where he can get to on foot, then the whole level played in a made-up game (tests/play.cpp).
- `src/body.cpp` the mod. `src/weapon_hits.h` kOwner is 0x46000000. Names looked for in the level: "Foreign Body" (invisible coin), "Body Shine".
- Windows: `cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=$PWD/working-files/mingw64.cmake -DCMAKE_BUILD_TYPE=Release && cmake --build build-win`
- `working-files/chk.js` runs the launcher's own reader over the .smsworld (set the launcher's path in it).
- Music: mod/music/README.txt (none is shipped).
