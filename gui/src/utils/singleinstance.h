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

#ifndef SINGLEINSTANCE_H
#define SINGLEINSTANCE_H

#include <QLocalServer>
#include <QLockFile>
#include <QObject>
#include <QString>

// Lets the first running copy of an application (the primary instance) receive
// messages from the ones started later by the same user in the same session.
//
// The lock file decides which copy is the primary one. The operating system
// need not clean it up: QLockFile takes over the lock of a process that is
// gone.
class SingleInstance : public QObject {
  Q_OBJECT

 public:
  explicit SingleInstance(const QString &appName, QObject *parent = nullptr);

  bool isPrimary() const { return primary; }

  // Returns true when the primary instance has received the message.
  bool sendToPrimary(const QString &message, int timeoutMsecs = 5000) const;

 signals:
  void messageReceived(const QString &message);

 private:
  void acceptConnections();

  const QString serverName;
  QLockFile lockFile;
  QLocalServer server;
  bool primary;
};

#endif  // SINGLEINSTANCE_H
