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

#include "qnapiapp.h"

#include "engines/opensubtitlesdownloadengine.h"
#include "libqnapi.h"

QNapiApp::QNapiApp(int &argc, char **argv, const QString &appName)
    : QApplication(argc, argv),
      singleInstance(appName),
      creationDT(QDateTime::currentDateTime()),
      enginesRegistry(LibQNapi::subtitleDownloadEngineRegistry()) {
  setApplicationName(appName);

  connect(&singleInstance, &SingleInstance::messageReceived, this,
          [this](const QString &file) { progress()->receiveRequest(file); });
}

QNapiApp::~QNapiApp() {
  delete openDialog;

  delete f_progress;
  delete f_options;
  delete f_about;
  delete f_scan;
  delete f_convert;

  delete getAction;
  delete scanAction;
  delete convertAction;
  delete napiGetAction;
  delete napiCreateUserAction;
  delete osGetAction;
  delete osAddAction;
  delete settingsAction;
  delete aboutAction;
  delete quitAction;

  delete napiSubMenu;
  delete osSubMenu;
  delete napisy24SubMenu;
  delete trayIconMenu;
  delete trayIcon;
}

frmProgress *QNapiApp::progress() {
  if (!f_progress) {
    f_progress = new frmProgress();
  }
  return f_progress;
}

void QNapiApp::createTrayIcon() {
  getAction = new QAction(tr("Download subtitles"), nullptr);
  connect(getAction, &QAction::triggered,
          [this] { showOpenDialog(LibQNapi::loadConfig()); });

  scanAction = new QAction(tr("Scan directories"), nullptr);
  connect(scanAction, &QAction::triggered,
          [this] { showScanDialog(LibQNapi::loadConfig()); });

  convertAction = new QAction(tr("Convert subtitles"), nullptr);
  connect(convertAction, &QAction::triggered, this,
          &QNapiApp::showConvertDialog);

  napiGetAction = new QAction(tr("Download subtitles"), nullptr);
  connect(napiGetAction, &QAction::triggered,
          [this] { showOpenDialog(LibQNapi::loadConfig(), "NapiProjekt"); });

  napiCreateUserAction = new QAction(tr("Create an account"), nullptr);
  connect(napiCreateUserAction, &QAction::triggered,
          [this] { showCreateAccount("NapiProjekt"); });

  osGetAction = new QAction(tr("Download subtitles"), nullptr);
  connect(osGetAction, &QAction::triggered,
          [this] { showOpenDialog(LibQNapi::loadConfig(), "OpenSubtitles"); });

  osAddAction = new QAction(tr("Upload subtitles"), nullptr);
  connect(osAddAction, &QAction::triggered, this,
          &QNapiApp::showOSUploadDialog);

  osCreateUserAction = new QAction(tr("Create an account"), nullptr);
  connect(osCreateUserAction, &QAction::triggered,
          [this] { showCreateAccount("OpenSubtitles"); });

  napisy24GetAction = new QAction(tr("Download subtitles"), nullptr);
  connect(napisy24GetAction, &QAction::triggered,
          [this] { showOpenDialog(LibQNapi::loadConfig(), "Napisy24"); });

  napisy24CreateUserAction = new QAction(tr("Create an account"), nullptr);
  connect(napisy24CreateUserAction, &QAction::triggered,
          [this] { showCreateAccount("Napisy24"); });

  settingsAction = new QAction(tr("Settings"), nullptr);
  connect(settingsAction, &QAction::triggered, this, &QNapiApp::showSettings);

  aboutAction = new QAction(tr("About"), nullptr);
  connect(aboutAction, &QAction::triggered, this, &QNapiApp::showAbout);

  quitAction = new QAction(tr("Quit"), nullptr);
  connect(quitAction, &QAction::triggered, this, &QNapiApp::tryQuit);

  napiSubMenu = new QMenu(nullptr);
  napiSubMenu->setTitle(tr("NapiProjekt"));
  napiSubMenu->addAction(napiGetAction);
  napiSubMenu->addAction(napiCreateUserAction);

  osSubMenu = new QMenu(nullptr);
  osSubMenu->setTitle(tr("OpenSubtitles"));
  osSubMenu->addAction(osGetAction);
  osSubMenu->addAction(osAddAction);
  osSubMenu->addAction(osCreateUserAction);

  napisy24SubMenu = new QMenu(nullptr);
  napisy24SubMenu->setTitle(tr("Napisy24"));
  napisy24SubMenu->addAction(napisy24GetAction);
  napisy24SubMenu->addAction(napisy24CreateUserAction);

  trayIconMenu = new QMenu(nullptr);
  trayIconMenu->addAction(getAction);
  trayIconMenu->addAction(scanAction);
  trayIconMenu->addAction(convertAction);
  trayIconMenu->addSeparator();
  trayIconMenu->addMenu(napiSubMenu);
  trayIconMenu->addMenu(osSubMenu);
  trayIconMenu->addMenu(napisy24SubMenu);
  trayIconMenu->addSeparator();
  trayIconMenu->addAction(settingsAction);
  trayIconMenu->addAction(aboutAction);
  trayIconMenu->addSeparator();
  trayIconMenu->addAction(quitAction);

  trayIcon = new QSystemTrayIcon(nullptr);
  trayIcon->setContextMenu(trayIconMenu);

  trayIcon->setIcon(QIcon::fromTheme("qnapi-panel", QIcon(":/icon/qnapi.png")));

  connect(trayIcon, &QSystemTrayIcon::activated, this,
          &QNapiApp::trayIconActivated);

  trayIcon->show();
}

void QNapiApp::showTrayMessage(QString title, QString msg) {
  trayIcon->showMessage(title, msg);
}

bool QNapiApp::showOpenDialog(const QNapiConfig &config, QString engine) {
  QStringList fileList;

  if (!openDialog) {
    QString initDir = config.lastOpenedDir();

    if (!QFileInfo(initDir).isDir()) {
      initDir = QDir::homePath();
    }

    openDialog = new QNapiOpenDialog(
        nullptr, tr("Select one or more video files to download subtitles for"),
        initDir, QNapiOpenDialog::Movies);
  } else if (openDialog) {
    openDialog->raise();
    return true;
  } else if (f_progress) {
    f_progress->raise();
    return true;
  }

  if (openDialog->selectFiles()) {
    fileList = openDialog->selectedFiles();

    if (!fileList.isEmpty()) {
      QString dialogPath = QFileInfo(fileList.first()).absolutePath();
      LibQNapi::writeConfig(config.setLastOpenedDir(dialogPath));
    }
  }

  delete openDialog;
  openDialog = nullptr;

  if (!fileList.isEmpty()) {
    if (!engine.isEmpty()) {
      progress()->setSpecificEngine(engine);
    } else {
      progress()->clearSpecificEngine();
    }

    progress()->enqueueFiles(fileList);
    progress()->download(config);
  } else if (progress()->isBatchMode()) {
    return false;
  }

  return true;
}

bool QNapiApp::showScanDialog(const QNapiConfig &config, QString init_dir) {
  if (!f_scan) f_scan = new frmScan();

  if (f_scan->isVisible()) {
    f_scan->raise();
    return false;
  }

  f_scan->setInitDir(init_dir);

  bool result = false;

  if (f_scan->exec() == QDialog::Accepted) {
    result = true;
    progress()->enqueueFiles(f_scan->getSelectedFiles());
    progress()->download(config);
  }

  delete f_scan;
  f_scan = nullptr;
  return result;
}

void QNapiApp::showConvertDialog() {
  if (!f_convert) f_convert = new frmConvert();

  if (f_convert->isVisible()) {
    f_convert->raise();
    return;
  }

  f_convert->exec();

  delete f_convert;
  f_convert = nullptr;
}

void QNapiApp::showCreateAccount(const QString &engineName) const {
  std::optional<QUrl> maybeRegistrationUrl =
      enginesRegistry->engineMetadata(engineName).registrationUrl();

  if (maybeRegistrationUrl) {
    QDesktopServices::openUrl(maybeRegistrationUrl.value());
  }
}

void QNapiApp::showOSUploadDialog() const {
  std::optional<QUrl> maybeUploadUrl =
      enginesRegistry
          ->engineMetadata(OpenSubtitlesDownloadEngine::metadata.name())
          .uploadUrl();

  if (maybeUploadUrl) {
    QDesktopServices::openUrl(maybeUploadUrl.value());
  }
}

void QNapiApp::showSettings() {
  if (!f_options) {
    f_options = new frmOptions();
    f_options->readConfig(LibQNapi::loadConfig());
  }

  if (f_options->isVisible()) {
    f_options->raise();
    return;
  }

  if (f_options->exec() == QDialog::Accepted) f_options->writeConfig();

  delete f_options;
  f_options = nullptr;
}

void QNapiApp::showAbout() {
  if (!f_about) f_about = new frmAbout();
  if (f_about->isVisible()) {
    f_about->raise();
    return;
  }
  f_about->exec();
  delete f_about;
  f_about = nullptr;
}

void QNapiApp::tryQuit() {
  if (progress()->isVisible() && !progress()->close()) return;
  quit();
}

void QNapiApp::trayIconActivated(QSystemTrayIcon::ActivationReason reason) {
  if (reason == QSystemTrayIcon::Trigger)
#ifndef Q_OS_MAC
    showOpenDialog(LibQNapi::loadConfig())
#endif
        ;
}

bool QNapiApp::event(QEvent *ev) {
  if (ev->type() == QEvent::FileOpen) {
    bool batchMode = creationDT.secsTo(QDateTime::currentDateTime()) <= 1;
    progress()->setBatchMode(batchMode);
    progress()->receiveRequest(static_cast<QFileOpenEvent *>(ev)->file());
  } else {
    return QApplication::event(ev);
  }

  return true;
}
