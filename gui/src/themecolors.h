/*****************************************************************************
** QNapi
** Copyright (C) 2008-2017 Piotr Krzemiński <pio.krzeminski@gmail.com>
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
*****************************************************************************/

#ifndef __THEMECOLORS__H__
#define __THEMECOLORS__H__

#include <QColor>
#include <QPalette>

// Colors with a meaning (match, mismatch, error) that stay readable with both
// light and dark system themes.
namespace ThemeColors {

inline bool isDark(const QPalette &palette) {
  return palette.color(QPalette::Base).lightness() <
         palette.color(QPalette::Text).lightness();
}

inline QColor good(const QPalette &palette) {
  return isDark(palette) ? QColor(0x5c, 0xc9, 0x7a) : QColor(0x1b, 0x87, 0x3f);
}

inline QColor bad(const QPalette &palette) {
  return isDark(palette) ? QColor(0xff, 0x80, 0x78) : QColor(0xc6, 0x28, 0x28);
}

inline QColor blend(const QColor &base, const QColor &accent, qreal amount) {
  return QColor::fromRgbF(
      base.redF() + (accent.redF() - base.redF()) * amount,
      base.greenF() + (accent.greenF() - base.greenF()) * amount,
      base.blueF() + (accent.blueF() - base.blueF()) * amount);
}

}  // namespace ThemeColors

#endif
