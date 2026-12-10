// SPDX-License-Identifier: MIT
#include "internal.h"
#include "paint.h"
#include "tk/ui/buttons.h"
#include "tk/ui/icons.h"
#include "tk/ui/style.h"

#include <QAction>
#include <QCheckBox>
#include <QMenu>
#include <QEvent>
#include <QPainter>
#include <QProxyStyle>
#include <QPushButton>
#include <QRadioButton>
#include <QStyleFactory>
#include <QStyleOptionButton>
#include <QStyleOptionMenuItem>
#include <QStyleOptionToolButton>
#include <QToolButton>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace tk::ui::internal {

namespace {

constexpr int kSubmenuGap = 4;

int menuInset()
{
    return gap::small();
}

const QAction* actionOf(const QStyleOptionMenuItem& item, const QWidget* widget)
{
    const auto* menu = qobject_cast<const QMenu*>(widget);
    return menu != nullptr ? menu->actionAt(item.rect.center()) : nullptr;
}

bool hasEndColumn(const QStyleOptionMenuItem& item)
{
    return item.menuItemType == QStyleOptionMenuItem::SubMenu;
}

QSize menuItemSize(const QStyleOptionMenuItem& item, const QSize& contents, const QWidget* widget)
{
    if (item.menuItemType == QStyleOptionMenuItem::Separator) {
        return {contents.width(), 1 + (2 * gap::small())};
    }
    int width = (2 * (menuInset() + pad::row())) + contents.width() + size::icon() + gap::items();
    if (item.reservedShortcutWidth > 0) {
        width += gap::sections();
    }
    if (hasEndColumn(item)) {
        width += size::icon() + gap::items();
    }
    const QAction* action = actionOf(item, widget);
    if (action != nullptr && action->property("pro").toBool()) {
        width += gap::related() + paint::proSize().width();
    }
    if (item.checkType != QStyleOptionMenuItem::NotCheckable && item.checked) {
        const QString words = item.text.section(u'\t', 0, 0);
        width += QFontMetrics(ui::font(Role::BodyStrong)).horizontalAdvance(words) -
                 QFontMetrics(ui::font(Role::Body)).horizontalAdvance(words) + 1;
    }
    // A menu is never narrower than 220 px, and its rows are as wide as it is.
    return {std::max(width, scaled(220) - 2), size::control() + gap::tight()};
}

void drawMenuItem(const QStyleOptionMenuItem& item, QPainter* painter, const QWidget* widget)
{
    const Tokens& t = tokens();
    const QRect outer = item.rect.adjusted(menuInset(), 0, -menuInset(), 0);
    if (item.menuItemType == QStyleOptionMenuItem::Separator) {
        painter->fillRect(QRect(outer.left() + gap::small(), outer.center().y(), outer.width() - (2 * gap::small()), 1),
                          t.border);
        return;
    }
    if (item.menuItemType != QStyleOptionMenuItem::Normal && item.menuItemType != QStyleOptionMenuItem::SubMenu &&
        item.menuItemType != QStyleOptionMenuItem::DefaultItem) {
        return;
    }
    const QAction* action = actionOf(item, widget);
    const bool enabled = item.state.testFlag(QStyle::State_Enabled);
    const bool checked = item.checkType != QStyleOptionMenuItem::NotCheckable && item.checked;
    const bool danger = action != nullptr && action->property("danger").toBool();
    const int half = gap::tight() / 2;
    const QRect row = outer.adjusted(0, half, 0, -(gap::tight() - half));
    const qreal dpr = widget != nullptr ? widget->devicePixelRatioF() : 1.0;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    if (enabled && item.state.testFlag(QStyle::State_Selected)) {
        paint::fillRounded(painter, row, radius::control, t.hover);
    }
    if (!enabled) {
        painter->setOpacity(0.7);
    }
    const QColor fore = !enabled ? t.faint : danger ? t.danger : t.text;
    const int icon = size::icon();
    int left = row.left() + pad::row();
    int right = row.right() + 1 - pad::row();
    const int middle = row.center().y() + 1;
    if (checked) {
        painter->drawPixmap(left, middle - (icon / 2), icons::pixmap(u"check"_s, enabled ? t.accent : t.faint, icon, dpr));
    } else if (!item.icon.isNull()) {
        painter->drawPixmap(left, middle - (icon / 2),
                            item.icon.pixmap(QSize(icon, icon), dpr, enabled ? QIcon::Normal : QIcon::Disabled));
    }
    left += icon + gap::items();
    if (hasEndColumn(item)) {
        painter->drawPixmap(right - icon, middle - (icon / 2),
                            icons::pixmap(u"chevron-right"_s, enabled ? t.muted : t.faint, icon, dpr));
        right -= icon + gap::items();
    }
    QString text = item.text;
    QString shortcut;
    if (const qsizetype tab = text.indexOf(u'\t'); tab >= 0) {
        shortcut = action != nullptr && !action->shortcut().isEmpty() ? keyText(action->shortcut()) : text.mid(tab + 1);
        text = text.left(tab);
    }
    const QRect area(left, row.top(), right - left, row.height());
    constexpr int kFlags = Qt::AlignVCenter | Qt::TextHideMnemonic | Qt::TextSingleLine;
    if (!shortcut.isEmpty()) {
        painter->setFont(ui::font(Role::Small));
        painter->setPen(t.faint);
        painter->drawText(area, kFlags | Qt::AlignRight, shortcut);
    }
    QFont f = item.font;
    if (checked) {
        f.setWeight(ui::font(Role::BodyStrong).weight());
    }
    painter->setFont(f);
    painter->setPen(fore);
    QRect drawn;
    painter->drawText(area, kFlags | Qt::AlignLeft, text, &drawn);
    if (action != nullptr && action->property("pro").toBool()) {
        const QSize mark = paint::proSize();
        paint::proMark(painter, QRectF(drawn.right() + 1 + gap::related(), middle - (mark.height() / 2.0), mark.width(),
                                       mark.height()));
    }
    painter->restore();
}

void placeSubmenu(QMenu* menu)
{
    const QMenu* parent = nullptr;
    const auto owners = menu->menuAction()->associatedObjects();
    for (QObject* owner : owners) {
        if (const auto* m = qobject_cast<const QMenu*>(owner); m != nullptr && m != menu && m->isVisible()) {
            parent = m;
        }
    }
    if (parent == nullptr || !menu->isWindow()) {
        return;
    }
    const QRect outer = parent->geometry();
    QRect placed = menu->geometry();
    if (placed.left() > outer.right() || placed.right() < outer.left()) {
        return;
    }
    if (placed.center().x() < outer.center().x()) {
        placed.moveRight(outer.left() - kSubmenuGap - 1);
    } else {
        placed.moveLeft(outer.right() + kSubmenuGap + 1);
    }
    menu->move(placed.topLeft());
}

bool isOurToolButton(const QWidget* widget)
{
    return widget != nullptr && widget->property("kind").isValid();
}

class KStyle : public QProxyStyle
{
public:
    KStyle()
        : QProxyStyle(QStyleFactory::create(u"Fusion"_s))
    {}

    int styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget,
                  QStyleHintReturn* returnData) const override
    {
        switch (hint) {
        case SH_Slider_AbsoluteSetButtons:
            return Qt::LeftButton;
        case SH_ComboBox_Popup:
            return 0;
        case SH_ComboBox_PopupFrameStyle:
            return QFrame::NoFrame;
        case SH_ToolTip_WakeUpDelay:
            return 500;
        case SH_LineEdit_PasswordCharacter:
            return 0x2022;
        case SH_Menu_Scrollable:
            return 1;
        default:
            return QProxyStyle::styleHint(hint, option, widget, returnData);
        }
    }

    void polish(QWidget* widget) override
    {
        if (qobject_cast<QMenu*>(widget) != nullptr) {
            widget->setAttribute(Qt::WA_TranslucentBackground);
            widget->installEventFilter(this);
        } else if (widget->inherits("QTipLabel")) {
            widget->setAttribute(Qt::WA_TranslucentBackground);
        }
        QProxyStyle::polish(widget);
    }
    using QProxyStyle::polish;

    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() == QEvent::Show) {
            if (auto* menu = qobject_cast<QMenu*>(watched)) {
                placeSubmenu(menu);
            }
        }
        return QProxyStyle::eventFilter(watched, event);
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                       const QWidget* widget) const override
    {
        const Tokens& t = tokens();
        switch (element) {
        case PE_FrameFocusRect:
            return;
        case PE_PanelMenu:
            paint::fillRounded(painter, QRectF(widget != nullptr ? widget->rect() : option->rect), radius::card(),
                               t.elevated);
            return;
        case PE_FrameMenu:
            paint::strokeRounded(painter, QRectF(widget != nullptr ? widget->rect() : option->rect), radius::card(),
                                 t.border, 1.0);
            return;
        case PE_PanelTipLabel: {
            const QRectF box(option->rect);
            paint::fillRounded(painter, box, radius::control, t.elevated);
            paint::strokeRounded(painter, box, radius::control, t.border, 1.0);
            return;
        }
        case PE_IndicatorCheckBox:
        case PE_IndicatorRadioButton: {
            const QString frozen = paint::forced(widget);
            const Qt::CheckState state = option->state.testFlag(State_NoChange) ? Qt::PartiallyChecked
                                         : option->state.testFlag(State_On)     ? Qt::Checked
                                                                                : Qt::Unchecked;
            paint::indicator(painter, QRectF(option->rect), element == PE_IndicatorRadioButton, state,
                             option->state.testFlag(State_MouseOver) || frozen == u"hover",
                             option->state.testFlag(State_Enabled));
            return;
        }
        default:
            QProxyStyle::drawPrimitive(element, option, painter, widget);
        }
    }

    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget) const override
    {
        if (element == CE_MenuItem) {
            if (const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option)) {
                drawMenuItem(*item, painter, widget);
                return;
            }
        }
        if (element == CE_PushButton && qobject_cast<const QPushButton*>(widget) != nullptr) {
            if (const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option)) {
                paint::button(painter, option, widget, button->text);
                return;
            }
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex* option, QPainter* painter,
                            const QWidget* widget) const override
    {
        if (control == CC_ToolButton && isOurToolButton(widget)) {
            if (const auto* button = qstyleoption_cast<const QStyleOptionToolButton*>(option)) {
                paint::button(painter, option, widget, button->text);
                return;
            }
        }
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& contents,
                           const QWidget* widget) const override
    {
        switch (type) {
        case CT_MenuItem:
            if (const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option)) {
                return menuItemSize(*item, contents, widget);
            }
            break;
        case CT_PushButton:
            if (const auto* button = qobject_cast<const QPushButton*>(widget)) {
                return paint::buttonSize(widget, button->text());
            }
            break;
        case CT_ToolButton:
            if (isOurToolButton(widget)) {
                const auto* button = qobject_cast<const QToolButton*>(widget);
                return paint::buttonSize(widget, button != nullptr ? button->text() : QString());
            }
            break;
        default:
            break;
        }
        return QProxyStyle::sizeFromContents(type, option, contents, widget);
    }

    int pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const override
    {
        switch (metric) {
        case PM_MenuPanelWidth:
            return 1;
        case PM_MenuHMargin:
            return 0;
        case PM_MenuVMargin:
            return std::max(0, gap::small() - (gap::tight() / 2) - 1);
        case PM_SubMenuOverlap:
            return 1 + kSubmenuGap;
        case PM_IndicatorWidth:
        case PM_IndicatorHeight:
        case PM_ExclusiveIndicatorWidth:
        case PM_ExclusiveIndicatorHeight:
            return scaled(18);
        case PM_CheckBoxLabelSpacing:
        case PM_RadioButtonLabelSpacing:
            return scaled(10);
        case PM_SmallIconSize:
        case PM_ButtonIconSize:
            return size::icon();
        case PM_LayoutHorizontalSpacing:
        case PM_LayoutVerticalSpacing:
            return gap::related();
        case PM_LayoutLeftMargin:
        case PM_LayoutTopMargin:
        case PM_LayoutRightMargin:
        case PM_LayoutBottomMargin:
            return gap::groups();
        case PM_ToolTipLabelFrameWidth:
            return scaled(6);
        case PM_ScrollView_ScrollBarSpacing:
            return 0;
        default:
            return QProxyStyle::pixelMetric(metric, option, widget);
        }
    }
};

} // namespace

QStyle* createStyle()
{
    return new KStyle;
}

} // namespace tk::ui::internal
