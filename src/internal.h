// SPDX-License-Identifier: MIT
#pragma once

#include <QString>

class QApplication;
class QStyle;

namespace tk::ui::internal {

[[nodiscard]] QStyle* createStyle();
[[nodiscard]] QString buildSheet();
void installFocusRing(QApplication& app);
/// Turns the busy rings and slides off (grabs and tests) or back on.
void setStill(bool still);
[[nodiscard]] bool isStill();

} // namespace tk::ui::internal
