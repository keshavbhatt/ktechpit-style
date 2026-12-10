// SPDX-License-Identifier: MIT
#pragma once

#include "tk/ui/style.h"

#include <QKeySequence>
#include <QString>

class QAbstractButton;
class QPushButton;
class QToolButton;
class QWidget;

namespace tk::ui {

class StatusLine;

enum class Kind
{
    Default,     ///< every other action
    Primary,     ///< the one action the screen or sheet exists for; at most one visible at a time
    Flat,        ///< toolbars, Back, actions inside rows, Close
    Link,        ///< going somewhere
    Destructive, ///< only as the confirming button of a sheet that deletes for good
};

enum class Size
{
    Small,   ///< inside rows and panel sections
    Default,
    Large,   ///< the one main button at the foot of a tool
};

/// `text` for a button, whose "&" would otherwise mark a shortcut letter.
[[nodiscard]] QString buttonText(QString text);
/// A key as it is written on the keyboard: "Ctrl+P", "Enter", "Delete".
[[nodiscard]] QString keyText(const QKeySequence& key);
/// "Print (Ctrl+P)": an action's name and its key, as tooltips write it.
[[nodiscard]] QString tipWithKey(const QString& name, const QKeySequence& key);

/// A button with words: a verb, or verb and object, that says what happens. `icon` is a Lucide
/// name drawn before the words. The button grows to fit its label and never cuts it.
QPushButton* button(const QString& text, Kind kind = Kind::Default, Size size = Size::Default,
                    const QString& icon = {}, QWidget* parent = nullptr);
/// A button with an icon alone, for actions known by their icon (close, copy, search, more,
/// remove). The tooltip is required: it names the action, gives the accessible name, and shows
/// `key`, which is also set as the button's shortcut.
QToolButton* iconButton(const QString& icon, const QString& tooltip, const QKeySequence& key = {},
                        Kind kind = Kind::Flat, Size size = Size::Default, QWidget* parent = nullptr);
/// A chevron after the words of a button that opens a menu.
void setOpensMenu(QPushButton* button);
/// The quiet Pro mark after the words of a control whose feature needs a paid plan.
void setProMark(QAbstractButton* button, bool shown);

/// The one main button of a screen or sheet, with the line that explains it when it is grey.
struct MainButton
{
    QPushButton* button;
    StatusLine* reason;
};
MainButton mainButton(const QString& text, QWidget* parent, Size size = Size::Default);
/// Greys the main button out and says why beside it; an empty reason makes it available again.
void setUnavailable(const MainButton& main, const QString& reason);
/// Shows a ring in place of the icon and `busyText` ("Saving...") in place of the label; the
/// button cannot be pressed again. An empty text ends it.
void setBusy(QAbstractButton* button, const QString& busyText);
/// Reserves room for `busyText`, so the button's width does not jump when it turns busy.
void setBusyWords(QAbstractButton* button, const QString& busyText);

} // namespace tk::ui
