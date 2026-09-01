# Walking Through the Black

**An accessibility mod for blind players of *Kenshi*.**

**Version 0.2.0**

*Kenshi* is an open-ended squad-based RPG set in a vast sandbox: you start as
nobody, and everything from limbs to reputations can be lost. Its interface is
drawn with MyGUI inside the game's own renderer, and a screen reader cannot see
any of it.

This mod runs **inside the game process** and speaks through your screen reader
(NVDA, or a SAPI voice if none is running). There is no companion app and
nothing extra to launch: you start Kenshi from Steam exactly as always.

It is the fourth mod in an accessibility series, after *Fear & Hunger 1*,
*Graveyard Keeper* and *The Unseen Banner* (Battle Brothers), from which it
inherits its speech and localization patterns.

---

## What it does today, honestly

**It says its name and version when the game starts, and nothing else yet.**

That one sentence is not a placeholder: it is how you know the mod loaded and
which build you are running when you report something. Everything underneath it
is built and working -- two speech channels, a queue, de-duplication, text
cleanup, translations, settings -- but nothing yet reads Kenshi's screens.

If you are looking for a mod that reads the game, this is not it **yet**.

---

## Requirements

- Windows, and *Kenshi* on Steam, version **1.0.65** or **1.0.68**.
- A screen reader. NVDA is what this is tested with; without any reader running,
  it falls back to a SAPI voice.
- About 250 MB of free disk space, most of it RE_Kenshi's.

---

## Installing

1. Extract the whole download somewhere -- keep the folders together.
2. Run **`install.bat`**. Windows will ask for administrator permission, because
   Kenshi lives under `Program Files`.
3. Turn your screen reader on and start Kenshi from Steam.

You should hear: *"Walking Through the Black, version 0.2.0"*, a few seconds
after the game window appears.

The installer also installs **RE_Kenshi**, which is what loads this mod, unless
you already have it. You will see a **SmartScreen warning** when it runs:
RE_Kenshi's installer is not digitally signed, which is normal for a hobby
project. The exact file this release ships is verified by SHA-256 before it is
run, and its licences are in the `rekenshi` folder.

RE_Kenshi is based on Kenshi 1.0.65. On 1.0.68 its installer creates a separate
downgraded executable; **your own `kenshi_x64.exe` is not modified**.

### If you would rather do it by hand

Copy the contents of `mod\` into
`<Kenshi>\mods\WalkingThroughTheBlack\`, then add a line
`WalkingThroughTheBlack.mod` to `<Kenshi>\data\mods.cfg`. RE_Kenshi has to be
installed first, from `rekenshi\`.

---

## Settings

After installing, this file is yours to edit:

```
<Kenshi>\mods\WalkingThroughTheBlack\WalkingThroughTheBlack.cfg
```

It is plain text, one `key = value` per line, and every setting is explained in
place. The one most people want is `language`. English is built in; Spanish
ships as `lang\es.lang`, and any other language is a copy of that file with the
lines translated.

**Reinstalling never overwrites this file**, and uninstalling keeps a copy of it
in `%LOCALAPPDATA%\WalkingThroughTheBlack\`.

---

## If you hear nothing

Read the log. It is plain text, next to the mod:

```
<Kenshi>\mods\WalkingThroughTheBlack\WalkingThroughTheBlack.log
```

It records whether the mod loaded, which screen reader was found, and what the
speech library answered for every line. That tells apart "the mod never loaded"
from "the mod spoke and nothing came out", which is most of the diagnosis.

If the log does not exist at all, the mod was never loaded: check that
`Plugins_x64.cfg` in the Kenshi folder has a line `Plugin=RE_Kenshi`, and that
`data\mods.cfg` lists `WalkingThroughTheBlack.mod`.

---

## Uninstalling

Run **`uninstall.bat`**. It removes exactly what the installer recorded and
nothing else: our folder, our line in your mod list, and -- only if the
installer put it there, and only after asking you -- RE_Kenshi, through
RE_Kenshi's own uninstaller.

**Your saves are never touched.**

---

## Licence

GPL-3.0-or-later. Not a preference: this mod links against KenshiLib, which
requires its plugins to be GPLv3 as well. The full text is in `LICENSE`.

Bundled third-party components, redistributed unmodified:

- **RE_Kenshi** and **KenshiLib** by BFrizzleFoShizzle. GPLv3; its own licence
  files, and those of everything it bundles, are in `rekenshi\Licenses\`.
- **Tolk** by Davy Kager, and **nvdaControllerClient64** by NV Access, in
  `mod\`. Both are free software under their upstream projects' terms; see
  <https://github.com/dkager/tolk> and <https://github.com/nvaccess/nvda>.
