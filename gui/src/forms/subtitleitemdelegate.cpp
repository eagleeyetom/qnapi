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

#include "subtitleitemdelegate.h"
#include "subtitleinfo.h"
#include "themecolors.h"

#include <QPainter>
#include <QPainterPath>

void SubtitleItemDelegate::paint(QPainter *painter,
                                 const QStyleOptionViewItem &option,
                                 const QModelIndex &index) const {
  const QPalette &palette = option.palette;
  const bool selected = option.state & QStyle::State_Selected;
  const bool hovered = option.state & QStyle::State_MouseOver;
  const int resolution = index.data(ResolutionRole).toInt();

  const QColor base = palette.color(QPalette::Base);
  QColor background = base;
  QColor bar;

  if (resolution == SUBTITLE_GOOD || resolution == SUBTITLE_BAD) {
    bar = resolution == SUBTITLE_GOOD ? ThemeColors::good(palette)
                                      : ThemeColors::bad(palette);
    background = ThemeColors::blend(base, bar, 0.10);
  }

  const QColor accent = palette.color(QPalette::Active, QPalette::Highlight);
  if (selected) {
    background = ThemeColors::blend(base, accent, 0.30);
  } else if (hovered) {
    background =
        ThemeColors::blend(background, palette.color(QPalette::Text), 0.07);
  }

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing);

  const QRectF row = QRectF(option.rect).adjusted(2.5, 1.5, -2.5, -1.5);
  QPainterPath shape;
  shape.addRoundedRect(row, 4, 4);
  painter->fillPath(shape, background);

  if (bar.isValid()) {
    painter->setClipPath(shape);
    painter->fillRect(QRectF(row.left(), row.top(), 4, row.height()), bar);
    painter->setClipping(false);
  }

  if (selected) {
    painter->setPen(QPen(accent, 1.5));
    painter->drawPath(shape);
  }

  painter->restore();
}
