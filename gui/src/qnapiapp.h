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

#ifndef __QNAPIAPP__H__
#define __QNAPIAPP__H__

#include <QAction>
#include <QApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QEvent>
#include <QFileOpenEvent>
#include <QMenu>
#include <QSharedPointer>
#include <QString>
#include <QSystemTrayIcon>

#include "engines/subtitledownloadenginesregistry.h"
#include "forms/frmabout.h"
#include "forms/frmconvert.h"
#include "forms/frmoptions.h"
#include "forms/frmprogress.h"
#include "forms/frmscan.h"
#include "forms/frmsummary.h"
#include "qnapiopendialog.h"
#include "utils/singleinstance.h"

class QNapiApp : public QApplication {
  Q_OBJECT
 public:
  QNapiApp(int &argc, char **argv, const QString &appName);
  ~QNapiApp() override;

  bool isPrimaryInstance() const { return singleInstance.isPrimary(); }
  void sendToPrimaryInstance(const QString &movieFilePath) const {
    singleInstance.sendToPrimary(movieFilePath);
  }

  void createTrayIcon();
  void showTrayMessage(QString title, QString msg);

  frmProgress *progress();

 public slots:

  bool showOpenDialog(const QNapiConfig &config, QString engine = "");
  bool showScanDialog(const QNapiConfig &config, QString init_dir = "");
  void showConvertDialog();
  void showCreateAccount(const QString &engineName) const;
  void showOSUploadDialog() const;
  void showSettings();
  void showAbout();
  void tryQuit();

 private:
  bool event(QEvent *ev) override;

  SingleInstance singleInstance;

  QSystemTrayIcon *trayIcon = nullptr;

  QMenu *trayIconMenu = nullptr;
  QMenu *napiSubMenu = nullptr;
  QMenu *osSubMenu = nullptr;
  QMenu *napisy24SubMenu = nullptr;

  QAction *getAction = nullptr;
  QAction *scanAction = nullptr;
  QAction *convertAction = nullptr;
  QAction *napiGetAction = nullptr;
  QAction *napiCreateUserAction = nullptr;
  QAction *osGetAction = nullptr;
  QAction *osAddAction = nullptr;
  QAction *osCreateUserAction = nullptr;
  QAction *napisy24GetAction = nullptr;
  QAction *napisy24CreateUserAction = nullptr;
  QAction *settingsAction = nullptr;
  QAction *aboutAction = nullptr;
  QAction *quitAction = nullptr;

  QNapiOpenDialog *openDialog = nullptr;

  frmProgress *f_progress = nullptr;

  frmOptions *f_options = nullptr;

  frmAbout *f_about = nullptr;

  frmScan *f_scan = nullptr;

  frmConvert *f_convert = nullptr;

  QDateTime creationDT;

  QSharedPointer<const SubtitleDownloadEnginesRegistry> enginesRegistry;

 private slots:

  void trayIconActivated(QSystemTrayIcon::ActivationReason reason);
};

#endif
