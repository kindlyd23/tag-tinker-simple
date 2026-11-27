# TagTinker Lite

A simplified build of i12bp8's TagTinker (GPL-3.0), made for sending images to
infrared ESL tags **that you own**. All protocol, IR and image code is the
original, untouched. Only the menus changed.

## What changed
- Opens straight to **My Tags** (no main menu).
- Removed from the menus: NFC scan, broadcast, text, WiFi plugins, rename,
  settings, about.
- Tag screen: **Send Image**, Flash Tag LED (test), Tag Info, Delete Tag.
- Tapping an image sends it right away (no options page). It uses the page
  from the filename, default 1.
- Startup animation (`splash/`): the mask fades in, its eyes flicker on, it
  slides right and the title types out (about 3 seconds). Any key skips it.
  Speed is `SPLASH_FRAME_MS` in `splash/tagtinker_splash.c`.
- The original startup warning is kept (it shows after the animation).
- The app ID is still `tagtinker`, so it shares saved tags and the
  `apps_data/tagtinker/dropped/` folder with the original and replaces it
  if installed.

## Build (needs a computer with Python 3)
    pip install --upgrade ufbt
    ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json --channel=release
    cd TagTinker-main
    ufbt            # builds dist/tagtinker.fap
    ufbt launch     # optional: install + run over USB

Copy `dist/tagtinker.fap` to `SD:/apps/Infrared/` if you'd rather not use USB.
Build against the same Momentum release your Flipper runs.

## Send an image
1. Open `web-image-prep/index.html` in a browser, pick your tag profile, drop an
   image, and download the BMP. (The app needs a 1-bit or 2-bit BMP.)
2. Copy the BMP to `SD:/apps_data/tagtinker/dropped/`.
3. On the Flipper: **+ Add Tag (barcode)**, then **Send Image**, pick the BMP.
   Point the Flipper's IR LED at the tag's sensor.

IR tags only. Radio (2.4 GHz/Bluetooth) labels will not respond.
Do not remove or drain a tag's battery: many tags lose their programming.
Use only on tags you own or may test. Not for store labels.

## Files changed
See `lite.patch`.
