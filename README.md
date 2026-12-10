# ktechpit-style

The shared look and behaviour of Ktechpit's Qt desktop apps: colour roles, text sizes that
follow the desktop's font, spacing, corners, and the common parts (buttons, fields, lists,
cards, sheets, toasts, empty states, progress) drawn in every state. Each app supplies its own
brand colour; everything else comes from here, so every app looks and behaves alike.

Qt 6.11, Widgets, C++20. MIT licence.

## Status

Being set up. The first code will come from the style toolkit in PDF Sumo.

## Use in an app

Pulled into each app as a git subtree:

```
git subtree add --prefix src/modules/ktechpit-style git@github.com:keshavbhatt/ktechpit-style.git <tag> --squash
```
