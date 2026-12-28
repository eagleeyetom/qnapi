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

#ifndef CLIARGPARSER_H
#define CLIARGPARSER_H

#include <QStringList>
#include <optional>
#include <variant>

#include "config/qnapiconfig.h"
#include "qnapicommand.h"

class CliArgParser {
 public:
  struct ParseError {
    QString errorMessage;
  };

  struct NothingParsed {};

  struct ParsedModifier {
    QNapiConfig refinedConfig;
  };

  struct ParsedCommand {
    QNapiConfig refinedConfig;
    QNapiCommand::Command command;
  };

  struct HelpInfo {
    QString shortSwitch;
    QString longSwitch;
    QString argName;
    QString description;
  };

  using ParseResult =
      std::variant<NothingParsed, ParseError, ParsedModifier, ParsedCommand>;

  virtual ~CliArgParser();

  virtual ParseResult parse(const QStringList& args,
                            const QNapiConfig& config) const = 0;

  virtual std::optional<HelpInfo> helpInfo() const { return std::nullopt; }
};

#endif  // CLIARGPARSER_H
