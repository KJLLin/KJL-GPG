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

#ifndef KJL_UI_FUNCTION_KJL_PROXY_STYLE_H_
#define KJL_UI_FUNCTION_KJL_PROXY_STYLE_H_

#include <QColor>
#include <QHash>
#include <QProxyStyle>

namespace GpgFrontend::UI {

/**
 * @brief Fusion based style that replaces the platform's default small icons
 * (tab close, line-edit clear, dock title buttons ...) with vector drawn,
 * theme aware glyphs, so they match the KJL-GPG design system instead of the
 * legacy Fusion/Windows artwork.
 */
class KJLProxyStyle : public QProxyStyle {
 public:
  explicit KJLProxyStyle(const QColor& glyph_color, const QColor& accent_color,
                         bool dark, QStyle* base = nullptr);

  auto standardIcon(StandardPixmap sp, const QStyleOption* opt = nullptr,
                    const QWidget* widget = nullptr) const -> QIcon override;

  void drawPrimitive(PrimitiveElement pe, const QStyleOption* opt,
                     QPainter* p, const QWidget* widget = nullptr)
      const override;

 private:
  auto glyph(StandardPixmap sp) const -> QIcon;
  auto make_pixmap(int size, StandardPixmap sp) const -> QPixmap;

  QColor glyph_color_;
  QColor accent_color_;
  bool dark_;
  mutable QHash<int, QIcon> cache_;
};

}  // namespace GpgFrontend::UI

#endif  // KJL_UI_FUNCTION_KJL_PROXY_STYLE_H_
