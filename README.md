# Customize Ratchet (PAL)

Choose Ratchet's armor, headgear and oxygen mask independently. Purchased armor sets damage protection. For Windows x64, Ratchet & Clank 2: Locked and Loaded (PAL), and the OpenRAC Launcher with the PAL game extracted.

## Install

Close the game. In the launcher's RAC2 Mods tab choose **Add a mod**, select the 0.2.7 platform ZIP, and enable **Customize Ratchet (PAL)**. Start the game. The mod uses the launcher's bundled Python to prepare cosmetics from your own PAL extraction. First launch may take longer. Subsequent launches check the cached files and rebuild missing pieces. Generated files live inside the installed mod folder.

Open the overlay with backtick or Start + Select. Choose **Customize Ratchet**. Try Carbonox with Headgear Off, the Barlow biker helmet, or Oxygen mask Always on. In-game choices last for the session. Set your startup choices on the mod's launcher page. Disable the mod and restart to return to stock rendering.

If preparation fails, check the launcher's mod error and the mod folder's assets/setup-error.txt. The Windows launcher must have its bundled openrac/python/python.exe and the game must have data/port/pal/level_04. For a relocated launcher, OPENRAC_INSTALLED_COPY can point to its openrac folder.

## Credits and source build

Uses Slim Cognito's PAL loader addresses and mesh helpers, distributed under the included MIT notice. This is an AI-assisted community mod. The public release contains the plugin and preparation code. Game models and textures are generated locally.

To build from source on Windows x64, configure CMake with -DOPENRAC_SDK pointing to the unpacked SDK and build the Release configuration. Package the manifest, lib/windows-x86_64/customize_ratchet.dll, assets/setup, README and license with the SDK's package_mod.py. Keep generated assets out of release archives.
