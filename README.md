# modding

Mods, one folder per game. Everything needed to build a mod is in its own folder: the plugin source, the
scripts that build and install it, and the design record that explains why it works the way it does.

```
satisfactory/
  save-the-trees/        Satisfactory 1.2.5.3 + SML 3.12.1 — plants survive explosions and vehicles
```

Each mod folder is self-contained and has its own README with the toolchain it expects and the commands to run.
They are not standalone projects in the usual sense: a mod is compiled inside a separate engine or mod-loader
checkout (for Satisfactory, an SML clone), and the READMEs say exactly where to put the files.

Nothing here is built in place — `Binaries/`, `Intermediate/` and `Saved/` are generated in that checkout and
are ignored.

## Licence

Copyright (c) 2026 the authors of each mod. Everything in this repository is licensed under the GNU General
Public License v3.0 — see `LICENSE` in this directory. A mod folder may carry its own `LICENSE`, in which case
that file governs that folder. The games and engines this code builds against are not covered by it: the Satisfactory
mods here link against SML, which is itself GPL-3.0, and depend on a proprietary game and a proprietary custom
Unreal Engine build.
