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

#include "subtitlematcher.h"
#include "subtitlelanguage.h"
#include <QDir>

SubtitleMatcher::SubtitleMatcher(
    bool _noBackup, bool _isPostProcessingEnabled, QString _ppSubFormat,
    QString _ppSubExtension, bool _changePermissions,
    QString _changePermissionsTo, bool _languageTagEnabled,
    const QSharedPointer<const SubtitleFormatsRegistry>&
        subtitleFormatsRegistry,
    const QSharedPointer<const SubtitleConverter>& subtitleConverter)
    : noBackup(_noBackup),
      isPostProcessingEnabled(_isPostProcessingEnabled),
      ppSubFormat(_ppSubFormat),
      ppSubExtension(_ppSubExtension),
      changePermissions(_changePermissions),
      changePermissionsTo(_changePermissionsTo),
      languageTagEnabled(_languageTagEnabled),
      subtitleFormatsRegistry(subtitleFormatsRegistry),
      subtitleConverter(subtitleConverter) {}

bool SubtitleMatcher::matchSubtitles(QString subtitlesTmpFilePath,
                                     QString targetMovieFilePath,
                                     QString language) const {
  QFileInfo subtitlesTmpFileInfo(subtitlesTmpFilePath);

  if (!subtitlesTmpFileInfo.exists()) return false;

  QString targetExtension = selectTargetExtension(subtitlesTmpFileInfo);

  QString languageTag =
      languageTagEnabled ? SubtitleLanguage(language).toFileNameTag() : "";

  QString targetSubtitlesFilePath =
      constructSubtitlePath(targetMovieFilePath, targetExtension, languageTag);

  if (!isWritablePath(targetSubtitlesFilePath)) return false;

  removeOrCopy(targetMovieFilePath, targetSubtitlesFilePath, languageTag);

  bool result = false;

#ifdef Q_OS_WIN
  // Pod windowsem, aby "wyczyscic" atrybuty pliku, tworzymy go na nowo
  result = dryCopy(subtitlesTmpFilePath, targetSubtitlesFilePath);
#else
  // pod innymi OS-ami wystarczy skopiowac plik
  result = QFile::copy(subtitlesTmpFilePath, targetSubtitlesFilePath);
#endif

  if (changePermissions) {
    fixFilePermissions(targetSubtitlesFilePath, changePermissionsTo);
  }

  return result;
}

QString SubtitleMatcher::selectTargetExtension(
    QFileInfo subtitlesTmpFileInfo) const {
  if (isPostProcessingEnabled) {
    if (!ppSubExtension.isEmpty()) return ppSubExtension;
    if (!ppSubFormat.isEmpty()) {
      return subtitleFormatsRegistry->select(ppSubFormat)->defaultExtension();
    }
  }

  // some services deliver SubRip subtitles as .txt files
  QString detectedFormat =
      subtitleConverter->detectFormat(subtitlesTmpFileInfo.filePath());
  if (detectedFormat == "SRT") {
    return subtitleFormatsRegistry->select(detectedFormat)->defaultExtension();
  }

  return subtitlesTmpFileInfo.suffix();
}

QString SubtitleMatcher::constructSubtitlePath(QString targetMovieFilePath,
                                               QString targetExtension,
                                               QString languageTag,
                                               QString baseSuffix) const {
  QFileInfo targetMovieFileInfo(targetMovieFilePath);
  QString tagSuffix = languageTag.isEmpty() ? "" : "." + languageTag;
  return targetMovieFileInfo.path() + QDir::separator() +
         targetMovieFileInfo.completeBaseName() + baseSuffix + tagSuffix + "." +
         targetExtension;
}

bool SubtitleMatcher::isWritablePath(QString path) const {
  QFileInfo pathFileInfo(path);
  return QFileInfo(pathFileInfo.absolutePath()).isWritable();
}

void SubtitleMatcher::removeOrCopy(QString targetMoviefilePath,
                                   QString targetSubtitlesFilePath,
                                   QString languageTag) const {
  if (QFile::exists(targetSubtitlesFilePath)) {
    if (!noBackup) {
      QFileInfo targetSubtitlesFileInfo(targetSubtitlesFilePath);
      QString newName = constructSubtitlePath(
          targetMoviefilePath, targetSubtitlesFileInfo.suffix(), languageTag,
          tr("_copy"));

      if (QFile::exists(newName)) QFile::remove(newName);

      QFile::rename(targetSubtitlesFilePath, newName);
    } else
      QFile::remove(targetSubtitlesFilePath);
  }
}

bool SubtitleMatcher::dryCopy(QString srcFilePath, QString dstFilePath) const {
  QFile dstFile(dstFilePath), srcFile(srcFilePath);
  bool result = false;

  if (!dstFile.open(QIODevice::WriteOnly) ||
      !srcFile.open(QIODevice::ReadOnly)) {
    dstFile.close();
  } else {
    result = dstFile.write(srcFile.readAll()) > 0;
    srcFile.close();
    dstFile.close();
  }

  return result;
}

void SubtitleMatcher::fixFilePermissions(QString targetSubtitlesFilePath,
                                         QString changePermissionsTo) const {
  bool validPermissions;
  int permInt = changePermissionsTo.toInt(&validPermissions, 8);

  if (validPermissions) {
    int perm = 0;
    perm |= (permInt & 0700) << 2;
    perm |= (permInt & 0070) << 1;
    perm |= (permInt & 0007);
    QFile::setPermissions(targetSubtitlesFilePath, QFile::Permissions(perm));
  }
}
