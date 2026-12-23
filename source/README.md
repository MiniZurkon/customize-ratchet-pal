# Source of Customize Ratchet (PAL) since 0.5.0

- `csrc/`: the C code of the armors, headgear, weapons and the Wardrobe. `bash csrc/build.sh` compiles it (gcc on Linux, against the
  OpenRAC SDK's headers) into one block of code.
- `patch.py`: links that block into the 0.5.0 build of the plugin, `customize_ratchet.dll`.
- `../assets/setup/`: the Python that prepares the player's own models at the first start.

The models and pictures (`assets/original`) are in the release archive. All of them were made for this mod; none is from a game.
