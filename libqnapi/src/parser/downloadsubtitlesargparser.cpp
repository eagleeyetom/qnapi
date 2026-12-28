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

#include "downloadsubtitlesargparser.h"
#include "qnapicommand.h"

#include <QFileInfo>

DownloadSubtitlesArgParser::DownloadSubtitlesArgParser() {}

CliArgParser::ParseResult DownloadSubtitlesArgParser::parse(
    const QStringList& args, const QNapiConfig& config) const {
  QStringList filePaths;

  for (QString arg : args) {
    if (QFileInfo(arg).isFile()) {
      filePaths << arg;
      continue;
    }

    if (arg.startsWith("file://")) {
      arg.remove(0, 7);
      if (QFileInfo(arg).isFile()) {
        filePaths << arg;
        continue;
      }
    }
  }

  if (filePaths.isEmpty()) {
    return NothingParsed();
  } else {
    return ParsedCommand{config, QNapiCommand::DownloadSubtitles{filePaths}};
  }
}
