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

#ifndef NAPISY24DOWNLOADENGINE_H
#define NAPISY24DOWNLOADENGINE_H

#include "config/engineconfig.h"
#include "config/staticconfig.h"
#include "engines/subtitledownloadengine.h"
#include "utils/p7zipdecoder.h"
#include "utils/synchttp.h"

#include <QSharedPointer>

class Napisy24DownloadEngine : public SubtitleDownloadEngine {
 public:
  Napisy24DownloadEngine(const QString& tmpPath, const EngineConfig& config,
                         const QSharedPointer<const P7ZipDecoder>& p7zipDecoder,
                         const QStringList& subtitleExtensions);
  ~Napisy24DownloadEngine() override;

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

 private:
  QPair<QString, QString> getCredentials() const;

  EngineConfig engineConfig;
  QSharedPointer<const P7ZipDecoder> p7zipDecoder;
  QStringList subtitleExtensions;

  quint64 fileSize;
};

#endif  // NAPISY24DOWNLOADENGINE_H
