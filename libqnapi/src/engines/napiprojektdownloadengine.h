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

#ifndef NAPIPROJEKTDOWNLOADENGINE_H
#define NAPIPROJEKTDOWNLOADENGINE_H

#include "config/engineconfig.h"
#include "engines/subtitledownloadengine.h"
#include "utils/p7zipdecoder.h"

#include <QSharedPointer>

class NapiProjektDownloadEngine : public SubtitleDownloadEngine {
 public:
  NapiProjektDownloadEngine(
      const QString& tmpPath, const EngineConfig& config,
      const QSharedPointer<const P7ZipDecoder>& p7zipDecoder);
  ~NapiProjektDownloadEngine() override;

  static SubtitleDownloadEngineMetadata metadata;
  static const char* const pixmapData[];

  SubtitleDownloadEngineMetadata meta() const override;
  const char* const* enginePixmapData() const override;

  QString checksum(QString filename = "") override;
  bool lookForSubtitles(QString lang) override;
  QList<SubtitleInfo> listSubtitles() override;
  bool download(QUuid id) override;
  bool unpack(QUuid id) override;
  void cleanup() override;

  static bool checkUser(const QString& nick, const QString& pass);

  // the "f" request parameter derived from the MD5 checksum
  static QString npFDigest(const QString& input);

 private:
  EngineConfig engineConfig;
  QSharedPointer<const P7ZipDecoder> p7zipDecoder;

  QString checksum(QString filename, bool limit10M);
  std::optional<QString> downloadByLangAndChecksum(QString lang,
                                                   QString checksum) const;
  QString npLangWrapper(QString lang) const;
  QString napiOS() const;
};

#endif
