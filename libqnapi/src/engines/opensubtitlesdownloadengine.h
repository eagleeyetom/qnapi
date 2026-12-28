/*****************************************************************************
** QNapi
** Copyright (C) 2008-2017 Piotr Krzemiński <pio.krzeminski@gmail.com>
** Copyright (C) 2026 Mikołaj Stańczak <6730023+MikoWhy91@users.noreply.github.com>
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

#ifndef OPENSUBTITLESDOWNLOADENGINE_H
#define OPENSUBTITLESDOWNLOADENGINE_H

#include "config/engineconfig.h"
#include "engines/subtitledownloadengine.h"
#include "utils/p7zipdecoder.h"

#include <QByteArray>
#include <QEventLoop>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QSet>
#include <QUrlQuery>

#include <atomic>

class OpenSubtitlesDownloadEngine : public SubtitleDownloadEngine {
 public:
  OpenSubtitlesDownloadEngine(
      const QString& tmpPath, const EngineConfig& config,
      const QSharedPointer<const P7ZipDecoder>& p7zipDecoder,
      const QString& qnapiDisplayableVersion, const QString& language);
  ~OpenSubtitlesDownloadEngine() override;

  static SubtitleDownloadEngineMetadata metadata;
  static const char* const pixmapData[];
  static const QUrl apiKeyUrl;

  SubtitleDownloadEngineMetadata meta() const override;
  const char* const* enginePixmapData() const override;

  QString checksum(QString filename = "") override;
  bool lookForSubtitles(QString lang) override;
  QList<SubtitleInfo> listSubtitles() override;
  bool download(QUuid id) override;
  bool unpack(QUuid id) override;
  void cleanup() override;
  QString lastError() const override;

  static QString toApiLanguage(const QString& lang);
  static QString fromApiLanguage(const QString& apiLang);

  // defaults to the opensubtitles.com API; changed by tests to a local server
  void setApiBaseUrl(const QString& url);
  void setRequestTimeout(int timeoutMs);

 private:
  struct Response {
    int status;
    bool timedOut;
    QString reason;
    QJsonObject json;
    QByteArray body;
    QString networkError;
  };

  static std::atomic<bool> missingApiKeyReported;
  static std::atomic<bool> missingSslReported;

  EngineConfig engineConfig;
  QString userAgent;
  QString apiBaseUrl;
  int requestTimeoutMs;
  QString token;
  bool loginFailed;
  QString error;

  quint64 fileSize;
  QString subFileName;

  QNetworkAccessManager manager;
  QEventLoop loop;

  bool isLogged() const { return !token.isEmpty(); }
  bool login();
  void logout();

  QNetworkRequest apiRequest(const QString& path,
                             const QUrlQuery& query = QUrlQuery()) const;
  Response send(const QNetworkRequest& req, const QByteArray& verb,
                const QByteArray& data = QByteArray(), int timeoutMs = 0);
  QString errorFor(const Response& r) const;
};

#endif
