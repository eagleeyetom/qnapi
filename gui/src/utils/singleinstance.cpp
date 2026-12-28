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

#include "singleinstance.h"

#include <QCryptographicHash>
#include <QDeadlineTimer>
#include <QDir>
#include <QLocalSocket>
#include <QThread>

namespace {

// Hashed, because the name of a Unix socket has to be short.
QString sessionServerName(const QString &appName) {
  QByteArray session = QDir::homePath().toUtf8();
  for (const char *variable : {"DISPLAY", "WAYLAND_DISPLAY", "SESSIONNAME"}) {
    session += '\n' + qgetenv(variable);
  }
  const QByteArray hash =
      QCryptographicHash::hash(session, QCryptographicHash::Sha256).toHex();
  return appName + "-" + QString::fromLatin1(hash.left(16));
}

}  // namespace

SingleInstance::SingleInstance(const QString &appName, QObject *parent)
    : QObject(parent),
      serverName(sessionServerName(appName)),
      lockFile(QDir::temp().filePath(serverName + ".lock")) {
  // the lock is held for as long as the application runs
  lockFile.setStaleLockTime(0);

  // without a usable lock file there is no way to find another copy, and
  // running twice is better than not running at all
  primary =
      lockFile.tryLock() || lockFile.error() != QLockFile::LockFailedError;
  if (!primary) return;

  connect(&server, &QLocalServer::newConnection, this,
          &SingleInstance::acceptConnections);
  server.setSocketOptions(QLocalServer::UserAccessOption);
  // a socket left by a crashed process
  QLocalServer::removeServer(serverName);
  if (!server.listen(serverName)) {
    qWarning("Cannot receive files from other instances: %s",
             qPrintable(server.errorString()));
  }
}

void SingleInstance::acceptConnections() {
  while (QLocalSocket *socket = server.nextPendingConnection()) {
    connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);

    auto readMessage = [this, socket] {
      // a message is one line, so spaces and quotes need no special care
      if (!socket->canReadLine()) return;
      QByteArray message = socket->readLine();
      message.chop(1);
      // closing the connection confirms the message
      socket->disconnectFromServer();
      emit messageReceived(QString::fromUtf8(QByteArray::fromBase64(message)));
    };
    connect(socket, &QLocalSocket::readyRead, this, readMessage);
    readMessage();  // the data can be here already
  }
}

bool SingleInstance::sendToPrimary(const QString &message,
                                   int timeoutMsecs) const {
  const QDeadlineTimer deadline(timeoutMsecs);
  QLocalSocket socket;

  // the primary instance may have only just started and not listen yet
  for (;;) {
    socket.connectToServer(serverName);
    if (socket.waitForConnected(int(deadline.remainingTime()))) break;
    if (deadline.hasExpired()) return false;
    QThread::msleep(50);
  }

  socket.write(message.toUtf8().toBase64() + '\n');
  socket.flush();
  return socket.state() == QLocalSocket::UnconnectedState ||
         socket.waitForDisconnected(int(deadline.remainingTime()));
}
