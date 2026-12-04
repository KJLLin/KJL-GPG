/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "KJLProxyStyle.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace GpgFrontend::UI {

namespace {

const QList<int> kGlyphSizes = {16, 20, 24, 32};

auto draw_cross(QPainter* p, const QRectF& r, const QColor& color,
                qreal stroke) -> void {
  QPen pen(color, stroke);
  pen.setCapStyle(Qt::RoundCap);
  p->setPen(pen);
  const auto inset = r.adjusted(0.5, 0.5, -0.5, -0.5);
  p->drawLine(inset.topLeft(), inset.bottomRight());
  p->drawLine(inset.topRight(), inset.bottomLeft());
}

auto draw_ring_cross(QPainter* p, const QRectF& r, const QColor& color,
                     qreal stroke) -> void {
  QPen pen(color, stroke);
  pen.setCapStyle(Qt::RoundCap);
  p->setPen(pen);
  p->setBrush(Qt::NoBrush);
  p->drawEllipse(r);

  const auto inner = r.adjusted(r.width() * 0.28, r.height() * 0.28,
                                -r.width() * 0.28, -r.height() * 0.28);
  QPen inner_pen(color, stroke);
  inner_pen.setCapStyle(Qt::RoundCap);
  p->setPen(inner_pen);
  p->drawLine(inner.topLeft(), inner.bottomRight());
  p->drawLine(inner.topRight(), inner.bottomLeft());
}

auto draw_restore(QPainter* p, const QRectF& r, const QColor& color,
                  qreal stroke) -> void {
  QPen pen(color, stroke);
  pen.setJoinStyle(Qt::RoundJoin);
  p->setPen(pen);
  p->setBrush(Qt::NoBrush);

  const auto offset = r.width() * 0.22;
  QRectF front(r.left(), r.top() + offset, r.width() - offset,
               r.height() - offset);
  QRectF back(r.left() + offset, r.top(), r.width() - offset,
              r.height() - offset);
  p->drawRoundedRect(front, 1.5, 1.5);
  p->drawRoundedRect(back, 1.5, 1.5);
}

auto draw_square(QPainter* p, const QRectF& r, const QColor& color,
                 qreal stroke) -> void {
  QPen pen(color, stroke);
  pen.setJoinStyle(Qt::RoundJoin);
  p->setPen(pen);
  p->setBrush(Qt::NoBrush);
  p->drawRoundedRect(r, 1.5, 1.5);
}

auto draw_bar(QPainter* p, const QRectF& r, const QColor& color,
              qreal stroke) -> void {
  QPen pen(color, stroke);
  pen.setCapStyle(Qt::RoundCap);
  p->setPen(pen);
  p->drawLine(QPointF(r.left(), r.center().y()),
              QPointF(r.right(), r.center().y()));
}

}  // namespace

KJLProxyStyle::KJLProxyStyle(const QColor& glyph_color,
                             const QColor& accent_color, bool dark,
                             QStyle* base)
    : QProxyStyle(base),
      glyph_color_(glyph_color),
      accent_color_(accent_color),
      dark_(dark) {}

auto KJLProxyStyle::make_pixmap(int size, StandardPixmap sp) const -> QPixmap {
  QPixmap pixmap(size, size);
  pixmap.fill(Qt::transparent);

  QPainter p(&pixmap);
  p.setRenderHint(QPainter::Antialiasing, true);

  const qreal stroke = size <= 16 ? 1.4 : (size <= 20 ? 1.6 : 2.0);
  const QRectF box(0, 0, size, size);

  switch (sp) {
    case SP_TitleBarCloseButton:
    case SP_DockWidgetCloseButton:
    case SP_DialogCloseButton:
      draw_cross(&p, box.adjusted(size * 0.26, size * 0.26, -size * 0.26,
                                  -size * 0.26),
                 glyph_color_, stroke);
      break;

    case SP_LineEditClearButton: {
      auto color = glyph_color_;
      color.setAlpha(dark_ ? 170 : 150);
      draw_ring_cross(&p, box.adjusted(size * 0.16, size * 0.16, -size * 0.16,
                                       -size * 0.16),
                      color, stroke * 0.85);
      break;
    }

    case SP_TitleBarNormalButton:
      draw_restore(&p, box.adjusted(size * 0.2, size * 0.2, -size * 0.2,
                                    -size * 0.2),
                   glyph_color_, stroke);
      break;

    case SP_TitleBarMaxButton:
      draw_square(&p, box.adjusted(size * 0.24, size * 0.24, -size * 0.24,
                                   -size * 0.24),
                  glyph_color_, stroke);
      break;

    case SP_TitleBarMinButton:
      draw_bar(&p, box.adjusted(size * 0.24, size * 0.3, -size * 0.24,
                                -size * 0.3),
               glyph_color_, stroke);
      break;

    default:
      break;
  }

  return pixmap;
}

auto KJLProxyStyle::glyph(StandardPixmap sp) const -> QIcon {
  const int key = static_cast<int>(sp);
  const auto it = cache_.constFind(key);
  if (it != cache_.constEnd()) return it.value();

  QIcon icon;
  for (const int size : kGlyphSizes) {
    icon.addPixmap(make_pixmap(size, sp));
  }
  cache_.insert(key, icon);
  return icon;
}

auto KJLProxyStyle::standardIcon(StandardPixmap sp, const QStyleOption* opt,
                                 const QWidget* widget) const -> QIcon {
  switch (sp) {
    case SP_TitleBarCloseButton:
    case SP_DockWidgetCloseButton:
    case SP_DialogCloseButton:
    case SP_LineEditClearButton:
    case SP_TitleBarNormalButton:
    case SP_TitleBarMaxButton:
    case SP_TitleBarMinButton:
      return glyph(sp);
    default:
      break;
  }
  return QProxyStyle::standardIcon(sp, opt, widget);
}

void KJLProxyStyle::drawPrimitive(PrimitiveElement pe, const QStyleOption* opt,
                                 QPainter* p,
                                 const QWidget* widget) const {
  if (pe == PE_IndicatorTabClose && opt != nullptr && p != nullptr) {
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);

    const QRect rect = opt->rect;
    const int size = qMin(rect.width(), rect.height());
    QRectF box(0, 0, size, size);
    box.moveCenter(QRectF(rect).center());

    auto color = glyph_color_;
    if (!(opt->state & State_Enabled)) {
      color.setAlpha(110);
    } else if (opt->state & State_MouseOver) {
      color = accent_color_;
    }

    const qreal stroke = size <= 16 ? 1.5 : 1.8;
    const qreal inset = size * 0.26;
    draw_cross(p, box.adjusted(inset, inset, -inset, -inset), color, stroke);

    p->restore();
    return;
  }

  // Fusion draws both of these as a grid of grey dots, which reads as a
  // leftover artefact next to flat buttons and cards. A faint hairline says
  // the same thing without the texture.
  // PE_IndicatorToolBarHandle is the grip Qt puts at the leading edge of a
  // movable toolbar; drawn as a hairline it doubles as a divider between the
  // toolbar groups, which is what it looks like it should be.
  if ((pe == PE_IndicatorToolBarSeparator ||
       pe == PE_IndicatorDockWidgetResizeHandle ||
       pe == PE_IndicatorToolBarHandle) &&
      opt != nullptr && p != nullptr) {
    p->save();

    const QRect rect = opt->rect;
    auto color = opt->palette.color(QPalette::WindowText);

    // A draggable divider needs more presence than a group separator: a short
    // rounded pill marks "you can resize here" without drawing attention.
    if (pe == PE_IndicatorDockWidgetResizeHandle) {
      color.setAlpha(115);
      p->setRenderHint(QPainter::Antialiasing, true);
      p->setPen(Qt::NoPen);
      p->setBrush(color);

      // Keep the grip short and centred: a grip that runs the whole divider
      // looks like a scrollbar that belongs to neither side.
      const qreal kThickness = 3;
      const qreal kLength = 48;
      if (rect.width() <= rect.height()) {
        const qreal len = qMin(kLength, rect.height() - 16.0);
        const qreal x = (rect.left() + rect.right()) / 2.0 - kThickness / 2 + 1;
        p->drawRoundedRect(QRectF(x, rect.center().y() - len / 2.0, kThickness,
                                  len),
                           kThickness / 2, kThickness / 2);
      } else {
        const qreal len = qMin(kLength, rect.width() - 16.0);
        const qreal y = (rect.top() + rect.bottom()) / 2.0 - kThickness / 2 + 1;
        p->drawRoundedRect(QRectF(rect.center().x() - len / 2.0, y, len,
                                  kThickness),
                           kThickness / 2, kThickness / 2);
      }

      p->setBrush(Qt::NoBrush);
      p->restore();
      return;
    }

    color.setAlpha(55);
    p->setPen(QPen(color, 1));
    if (rect.width() <= rect.height()) {
      const int x = rect.center().x();
      p->drawLine(x, rect.top() + 6, x, rect.bottom() - 5);
    } else {
      const int y = rect.center().y();
      p->drawLine(rect.left() + 6, y, rect.right() - 5, y);
    }

    p->restore();
    return;
  }

  QProxyStyle::drawPrimitive(pe, opt, p, widget);
}

}  // namespace GpgFrontend::UI
