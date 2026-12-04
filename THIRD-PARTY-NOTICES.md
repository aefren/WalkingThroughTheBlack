# Third-party components

Walking Through the Black includes or uses the components below. Each keeps its own licence, independently of the licence of the rest of the project (GPL-3.0-or-later, see [LICENSE](LICENSE)).

## Tolk

- File: `plugin/Tolk.dll` (version 1.0.0.0, 64-bit), unmodified. Releases ship it in `mod\`.
- Author: © 2014-2019 Davy Kager.
- Licence: GNU Lesser General Public License, version 3 ([plugin/licenses/LGPL-3.0.txt](plugin/licenses/LGPL-3.0.txt)), which supplements the GNU General Public License, version 3 ([LICENSE](LICENSE)).
- Source code: <https://github.com/dkager/tolk>.
- Use: the mod loads it to send text to the screen reader.

## NVDA controller client

- File: `plugin/nvdaControllerClient64.dll` (64-bit), unmodified. Releases ship it in `mod\`.
- Author: © NV Access Limited.
- Licence: GNU Lesser General Public License, version 2.1 ([plugin/licenses/LGPL-2.1.txt](plugin/licenses/LGPL-2.1.txt)).
- Source code: <https://github.com/nvaccess/nvda> (folder `extras/controllerClient`).
- Use: Tolk loads it to talk to NVDA.

Both libraries are distributed as separate, unmodified files: you can replace them with another compatible version. If you need their exact source code and cannot get it from the addresses above, ask the author of this project.

## RE_Kenshi and KenshiLib

- File: `plugin/RE_Kenshi_v0.3.5/RE_Kenshi_v0.3.5.exe`, the unmodified RE_Kenshi 0.3.5 installer. Releases ship it in `rekenshi\`.
- Author: BFrizzleFoShizzle.
- Licence: GNU General Public License, version 3. Its licence, and those of every component it bundles, are in [plugin/RE_Kenshi_v0.3.5/Licenses](plugin/RE_Kenshi_v0.3.5/Licenses).
- Source code: <https://github.com/BFrizzleFoShizzle/RE_Kenshi> and <https://github.com/BFrizzleFoShizzle/KenshiLib>.
- Use: RE_Kenshi loads the mod's plugin into Kenshi; the plugin is built against KenshiLib, which is not included in this repository.

## Kenshi

Kenshi is © Lo-Fi Games. This project is not affiliated with or endorsed by Lo-Fi Games.

The project **does not include or redistribute game files**. Copies of game assets used during development stay outside the repository.
