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

#include "showhelpargparser.h"
#include "qnapicommand.h"

ShowHelpArgParser::ShowHelpArgParser() {}

CliArgParser::ParseResult ShowHelpArgParser::parse(
    const QStringList& args, const QNapiConfig& config) const {
  if (args.contains("-h") || args.contains("--help")) {
    return ParsedCommand{config, QNapiCommand::ShowHelp()};
  } else {
    return NothingParsed();
  }
}

std::optional<CliArgParser::HelpInfo> ShowHelpArgParser::helpInfo() const {
  return HelpInfo{"-h", "--help", "", tr("Show help text")};
}
