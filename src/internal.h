// SPDX-License-Identifier: MIT
#pragma once

#include "paint.h"

#include <QMargins>
#include <QString>

class QApplication;
class QStyle;
class QWidget;

namespace tk::ui::internal {

[[nodiscard]] QStyle* createStyle();
[[nodiscard]] QString buildSheet();
void installFocusRing(QApplication& app);
/// Turns the busy rings and slides off (grabs and tests) or back on.
void setStill(bool still);
[[nodiscard]] bool isStill();

/// Whether this desktop can show a window with see-through parts.
[[nodiscard]] bool translucentPopups();
/// Decides once whether `popup` (hidden still) gets a shadow of its own, and sets it up for one.
bool liftPopup(QWidget* popup);
[[nodiscard]] bool isLifted(const QWidget* popup);
/// The room around a lifted popup's box; none for one that is not lifted.
[[nodiscard]] QMargins popupMargins(const QWidget* popup, paint::Lift lift);
/// Moves a tooltip so its box, not its shadow, sits where Qt put the window.
void settleTip(QWidget* tip);
/// Brings every layout and fixed size made at the old text scale to the new one.
void rescaleLayouts(qreal from, qreal to);
/// Has every layout ask its parts for their sizes again.
void relayoutAll();

} // namespace tk::ui::internal
