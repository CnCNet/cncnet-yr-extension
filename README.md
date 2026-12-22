# CnCNet-YR-Extension

[![Nightly Build](https://github.com/CnCRAZER/cncnet-yr-extension/actions/workflows/nightly.yml/badge.svg?branch=main)](https://github.com/CnCRAZER/cncnet-yr-extension/actions/workflows/nightly.yml)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue.svg)](LICENSE.md)

...is an engine extension for Yuri's Revenge, based on [YRpp](https://github.com/Phobos-developers/YRpp) and [SyringeEx](https://github.com/Phobos-developers/SyringeEx) to allow injecting code. It is built as `CnCNet-YR-Extension.dll` and is meant to be loaded alongside [Ares](https://github.com/Ares-Developers/Ares), [Phobos](https://github.com/Phobos-developers/Phobos) and the [CnCNet Spawner](https://github.com/CnCNet/yrpp-spawner) rather than to replace them.

> **Note**
> This is an early version. [CREDITS.md](CREDITS.md) lists the features it borrows from newer Phobos versions and the code that comes from the CnCNet Spawner.

EA has not endorsed and does not support this product.

Downloads
---------

You can choose one of the following:
- [Releases](https://github.com/CnCRAZER/cncnet-yr-extension/releases) (none published yet)
- [Latest nightly build](https://github.com/CnCRAZER/cncnet-yr-extension/actions/workflows/nightly.yml?query=branch%3Amain) of the `main` branch
- Nightly builds of individual changes, from the checks of their [pull request](https://github.com/CnCRAZER/cncnet-yr-extension/pulls)

### Note on nightly builds

Nightly builds are for testing, so please don't redistribute them. Their version shows the commit and branch they were built from. GitHub builds one for every pull request and every push to `main`: open the workflow run and download the artifact at the bottom of the page. You need to be signed in to GitHub.

Installation and Usage
----------------------

0. Set up the game folder with Ares, Phobos and the CnCNet Spawner. Phobos requires [SyringeEx](https://github.com/Phobos-developers/SyringeEx/releases) (v0.1.0.2 or newer), so use its `Syringe.exe`.
1. Obtain `CnCNet-YR-Extension.dll` and `CnCNet-YR-Extension.pdb` from one of the [downloads](#downloads) above.
2. Place both files in the game folder, where your `gamemd.exe` is located. The PDB is optional and makes crash dumps readable.
3. Launch the game as usual, through your client or with `Syringe.exe "gamemd.exe" [command line arguments for gamemd.exe]`. Syringe loads every compatible DLL in the folder.

If your launcher passes `-i=` options to Syringe, only the DLLs it names are loaded, in that order. Put `-i=CnCNet-YR-Extension.dll` after the Spawner and before Phobos: `-i=Ares.dll -i=CnCNet-Spawner.dll -i=CnCNet-YR-Extension.dll -i=Phobos.dll`. That is also the order without `-i=` options. Everyone in a multiplayer game needs the same version of the DLL.

### How to check that it is loaded

- `syringe.log` contains `Recognized DLL: "CnCNet-YR-Extension.dll"`.
- If you start the game with `-LOG`, the version also appears in the log that Ares writes to the `debug` folder.

Building manually
-----------------

0. Install **Visual Studio** (2022 is minimum) with the dependencies listed in `.vsconfig`. It prompts you to install missing ones when you open the project. **VS Build Tools** with the same dependencies are enough if you only use the command line scripts.
1. Clone this repo recursively, which also clones YRpp: `git clone --recurse-submodules https://github.com/CnCRAZER/cncnet-yr-extension.git`. If you already cloned without recursion, run `git submodule update --init --recursive`.
2. To build the extension:
   - in Visual Studio: open `CnCNet-YR-Extension.sln` and build it (`Debug` build config is recommended);
   - barebones: run `scripts\build_debug.bat`.
3. Upon build completion the resulting `CnCNet-YR-Extension.dll` and `CnCNet-YR-Extension.pdb` are placed in the subfolder named after the build config.

| Build config | Script | Use |
| --- | --- | --- |
| `Debug` | `scripts\build_debug.bat` | Local development, not optimized |
| `Nightly` | `scripts\build_nightly.bat` | Test builds, marked with the commit they were built from |
| `Release` | `scripts\build_release.bat` | Published versions |

### Publishing a release

Run `python .agents/skills/import-from-phobos/check_imports.py` to see whether an import has to go first. Set the version in `src/CnCNetYRExtension.version.h`, then publish a release on GitHub. The Release configuration is built and attached to it as a zip, together with the license and the credits. If the release notes mention an imported feature, name Phobos and its authors there too.

Contributing
------------

[AGENTS.md](AGENTS.md) describes the project layout, how to write hooks, the code format and what a pull request needs. It is written for AI coding agents, which pick it up automatically, and is just as useful to people who are new to the code.

Ares, Phobos and the Spawner change the same game code, so check every new hook against theirs:

```
python .agents/skills/check-hooks/check_hooks.py
python .agents/skills/check-hooks/check_hooks.py --client-package
```

The [check-hooks guide](.agents/skills/check-hooks/SKILL.md) explains the results.

### Features from newer Phobos versions

The [CnCNet YR client package](https://github.com/CnCNet/cncnet-yr-client-package) decides which Phobos players get. A feature that upstream Phobos has and that version lacks may be imported here until the package catches up. Every import is marked with a TODO and credits its authors. GitHub compares them with the client package every day and opens an issue when it is time to remove them. The [import guide](.agents/skills/import-from-phobos/SKILL.md) has the details.

### Code from the CnCNet Spawner

CnCNet's own build of the Spawner has fixes and features that the public version lacks. Some of those that do not depend on the Spawner move here. [SPAWNER-TODO.md](SPAWNER-TODO.md) lists what the Spawner can drop in return, and [AGENTS.md](AGENTS.md#code-from-the-spawner) has the rules.

Credits
-------

CnCNet-YR-Extension builds on the work of the [Phobos](https://github.com/Phobos-developers/Phobos), [CnCNet Spawner](https://github.com/CnCNet/yrpp-spawner) and [Ares](https://github.com/Ares-Developers) contributors. [CREDITS.md](CREDITS.md) names the authors of everything that comes from another project, including each feature imported from Phobos.

Legal and License
-----------------

[![GPL v3](https://www.gnu.org/graphics/gplv3-127x51.png)](https://opensource.org/license/GPL-3.0)

CnCNet-YR-Extension is an unofficial community project to extend the Red Alert 2 Yuri's Revenge engine. It is licensed under the [GNU General Public License v3](LICENSE.md), like the projects it is based on.

As a modification, the project complies with [EA C&C modding guidelines](https://www.ea.com/games/command-and-conquer/command-and-conquer-remastered/news/modding-faq). Should there be a conflict between the project's license and the modding guidelines, the guidelines take precedence.

This project has no direct affiliation with Electronic Arts Inc. Command & Conquer, Command & Conquer Red Alert 2, Command & Conquer Yuri's Revenge are registered trademarks of Electronic Arts Inc. All Rights Reserved.
