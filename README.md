# ktechpit-style

The shared look and behaviour of Ktechpit's Qt desktop apps: colour roles, text sizes that
follow the desktop's font, spacing, corners, and the common parts (buttons, fields, lists,
tables, cards, sheets, menus, toasts, empty states, progress) drawn in every state. Each app
supplies its own colour and picks one of two moods; everything else comes from here, so every
app looks and behaves alike.

Qt 6.11, Widgets, C++20. MIT licence.

## What is in it

- `ktechpit_style` (CMake target `ktechpit::style`): the static library, namespace `tk::ui`.
- `ktechpit_style_testing` (`ktechpit::style_testing`): checks an app can run in its own UI
  tests: buttons that do nothing, icon buttons with no tooltip, fields with no name, clipped
  or overlapping parts, overlays with no Close.
- `ktechpit-style-gallery`: a window with every part in every state, with switches for theme,
  mood, app colour and text size.

## Add it to an app

Pulled into each app as a git subtree:

```
git subtree add --prefix src/modules/ktechpit-style git@github.com:keshavbhatt/ktechpit-style.git <tag> --squash
```

Then in the app's CMake:

```cmake
add_subdirectory(src/modules/ktechpit-style)
target_link_libraries(myapp PRIVATE ktechpit::style)
```

The gallery and the tests are built only when this repository is the top-level project.

## Set it up in main

```cpp
#include "tk/ui/ui.h"

int main(int argc, char** argv)
{
    QApplication app(argc, argv);

    tk::ui::Config config;
    config.appName = u"Invoice Desk"_s;
    config.brand.brand = QColor(0x0F7F5F);
    config.mood = tk::ui::Mood::Refined;
    tk::ui::init(app, config);

    MainWindow window;
    window.show();
    return app.exec();
}
```

`init` installs the style, the palette and the fonts, and follows the desktop's light or dark
setting and its text size from then on. Nothing else is needed for the standard look.

### The app's colour

`config.brand.brand` is the one colour an app chooses. The filled button, links, the selected
row, the focus ring and the progress bar are all worked out from it, separately for light and
dark, so that text on them stays readable. Two optional fields:

- `brandOnDark`: a lighter version to start from in dark themes, when the worked-out one is
  not the shade wanted.
- `redBrand`: when the app's colour is close to red, errors are shown in magenta so they are
  never mistaken for it. This is decided from the colour; set it to override.

### The mood

- `Mood::Refined`: calm, at home on the desktop. The default.
- `Mood::Stage`: for media apps: a near-black page in dark, heavier titles, pill-shaped
  buttons and fields.

### Light and dark

The desktop's setting is followed while the app runs. To let the user override it:

```cpp
tk::ui::setTheme(tk::ui::Theme::Dark);   // or Light, or System
```

Parts repaint on their own. Code that keeps a colour of its own listens to
`tk::ui::notifier()`.

## Using the parts

```cpp
using namespace tk::ui;

QPushButton* save = button(u"Save invoice"_s, Kind::Primary);
Field* customer = Field::line(u"Customer"_s, u"Name or company"_s);

auto* row = new QHBoxLayout;
row->setSpacing(gap::related());
```

Sizes and gaps come from `gap::`, `pad::`, `size::` and `scaled()`, never from raw numbers:
they grow with the desktop's text size. `scripts/ui_lint.py <dir>` reports raw numbers.

## Build and try the gallery

```
scripts/dev-build.sh
scripts/dev-run.sh
scripts/dev-run.sh --ctest
```

The gallery reads these for screenshots and checks:

| Variable | Meaning |
|---|---|
| `KSTYLE_DEBUG_THEME` | `light` or `dark` |
| `KSTYLE_DEBUG_MOOD` | `refined` or `stage` |
| `KSTYLE_DEBUG_BRAND` | `invoicedesk`, `pdfsumo`, `omnidict`, `resumedesk`, `nightflap` or `paraphrase` |
| `KSTYLE_DEBUG_FONT_PT` | the desktop text size to pretend |
| `KSTYLE_DEBUG_WINDOW_SIZE` | for example `1024x640` |
| `KSTYLE_DEBUG_OPEN` | `form`, `confirm`, `sheet`, `toast`, `menu` or `list` |
| `KSTYLE_DEBUG_GRAB` | write a PNG of the window to this path and quit |
| `KSTYLE_DEBUG_GRAB_FULL` | `1`: grab the whole page, not only what the window shows |
| `KSTYLE_DEBUG_FAULTS` | `1`: print what the checks find; exit 1 if anything |

With `QT_QPA_PLATFORM=offscreen` no display is needed.
