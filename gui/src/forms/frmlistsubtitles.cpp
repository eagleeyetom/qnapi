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

#include "libqnapi.h"

#include "frmlistsubtitles.h"
#include "subdatawidget.h"
#include "subtitleitemdelegate.h"

#include <QGuiApplication>
#include <QScreen>
#include <QMessageBox>
#include <QtWidgets/QHeaderView>

frmListSubtitles::frmListSubtitles(QWidget *parent, Qt::WindowFlags f)
    : QDialog(parent, f),
      enginesRegistry(LibQNapi::subtitleDownloadEngineRegistry()) {
  ui.setupUi(this);

  ui.twSubtitles->setItemDelegate(new SubtitleItemDelegate(ui.twSubtitles));
  ui.twSubtitles->setMouseTracking(true);

  // the Windows 11 style leaves no space around longer button texts
  for (QPushButton *button : {ui.pbDontDownload, ui.pbDownload}) {
    button->setMinimumWidth(button->sizeHint().width() + 20);
  }

  QRect position = frameGeometry();
  position.moveCenter(
      QGuiApplication::primaryScreen()->availableGeometry().center());
  move(position.topLeft());
}

void frmListSubtitles::setFileName(const QString &name) {
  ui.lbSelectSubtitles->setText(tr("Select the subtitles which you want to "
                                   "download for video file<br><br><b>%1</b>")
                                    .arg(name));
}

void frmListSubtitles::setSubtitlesList(QList<SubtitleInfo> list) {
  ui.twSubtitles->clear();

  int i = 0, goodCount = 0, badCount = 0;
  for (const SubtitleInfo &s : list) {
    bool highlight = (s.resolution != SUBTITLE_UNKNOWN);

    QListWidgetItem *listItem = new QListWidgetItem();

    ui.twSubtitles->addItem(listItem);

    subDataWidget *subData = new subDataWidget();

    listItem->setData(SubtitleItemDelegate::ResolutionRole, s.resolution);

    QString lang_path = QString(":/languages/") + s.lang + ".png";

    if (highlight && (s.resolution == SUBTITLE_GOOD)) {
      ++goodCount;
    } else if (highlight && (s.resolution == SUBTITLE_BAD)) {
      ++badCount;
    }

    subData->setSubData(
        s.name, s.format, QIcon(lang_path),
        QIcon(QPixmap(enginesRegistry->enginePixmapData(s.engine))));

    ui.twSubtitles->setItemWidget(listItem, subData);
    listItem->setSizeHint(subData->sizeHint());

    ++i;
  }

  ui.lbGreenHint->setVisible(goodCount != 0);
  ui.lbRedHint->setVisible(badCount != 0);
}

int frmListSubtitles::getSelectedIndex() {
  QModelIndexList selected =
      ui.twSubtitles->selectionModel()->selectedIndexes();
  return selected.first().row();
}

void frmListSubtitles::accept() {
  if (ui.twSubtitles->selectedItems().size() == 0) {
    QMessageBox::warning(this, tr("No subtitle selected"),
                         tr("You need to select a subtitle from the list!"));
  } else {
    QDialog::accept();
  }
}
