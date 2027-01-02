# Code by others

| Folder | What | Version | Licence |
|---|---|---|---|
| `thorvg` | ThorVG, which draws the Lottie files of `MovingDrawing` | 1.1.4 (47658a8) | MIT, `thorvg/LICENSE` |
| `thorvg/src/modules/lottie/rapidjson` | RapidJSON, part of ThorVG | as in ThorVG 1.1.4 | MIT, `LICENSE` beside it |

The files are those of the release, with one change: `src/renderer/tvgInitializer.cpp` no longer
replaces the global `operator new` and `operator delete`. Linked into an app, those would take over
the memory of all of it, Qt included, and return null where C++ promises an exception.
`cmake/ThorVG.cmake` stops if they come back with a new version.

Left out: the script engine (`jerryscript`), the
drawing on the graphics card (`gpu_engine`), the other file formats, tools, tests and Meson files.
`cmake/ThorVG.cmake` builds them and `cmake/thorvg/config.h` says with what.
