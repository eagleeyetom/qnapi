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

#ifndef QNAPICOMMAND_H
#define QNAPICOMMAND_H

#include <QStringList>
#include <variant>

namespace QNapiCommand {

struct RunCLIApp {
  QStringList arguments;
};

struct DownloadSubtitles {
  QStringList movieFilePaths;
};

struct ScanDirectory {
  QString directory;
};

// not implemented yet
// struct ConvertSubtitles {
//  QString subtitlesPath;
//};

struct ShowOptions {};

struct ShowHelp {};

struct ShowVersion {};

struct ShowHelpLanguages {};

using Command =
    std::variant<RunCLIApp, DownloadSubtitles, ScanDirectory, ShowOptions,
                 ShowHelp, ShowVersion, ShowHelpLanguages>;

}  // namespace QNapiCommand

#endif  // QNAPICOMMAND_H
