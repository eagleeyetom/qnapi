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

#include "encodingutils.h"

#include <QFile>
#include <QStringConverter>
#include <algorithm>

EncodingUtils::EncodingUtils() {
  diacritics = QString::fromUtf8(
      "ąćęłńśżźĄĆĘŁŃŚŻŹŠŒŽšœžŸ¥µÀÁÂÃÄÅÆÇÈÉÊËÌÍÎÏÐÑÒÓÔÕÖØÙÚÛÜÝßàáâãäåæçèéêëìíîïð"
      "ñòóôõöøùúûüýÿ");
  replacements << "a"
               << "c"
               << "e"
               << "l"
               << "n"
               << "s"
               << "z"
               << "z"
               << "A"
               << "C"
               << "E"
               << "L"
               << "N"
               << "S"
               << "Z"
               << "Z"
               << "S"
               << "OE"
               << "Z"
               << "s"
               << "oe"
               << "z"
               << "Y"
               << "Y"
               << "u"
               << "A"
               << "A"
               << "A"
               << "A"
               << "A"
               << "A"
               << "AE"
               << "C"
               << "E"
               << "E"
               << "E"
               << "E"
               << "I"
               << "I"
               << "I"
               << "I"
               << "D"
               << "N"
               << "O"
               << "O"
               << "O"
               << "O"
               << "O"
               << "O"
               << "U"
               << "U"
               << "U"
               << "U"
               << "Y"
               << "s"
               << "a"
               << "a"
               << "a"
               << "a"
               << "a"
               << "a"
               << "ae"
               << "c"
               << "e"
               << "e"
               << "e"
               << "e"
               << "i"
               << "i"
               << "i"
               << "i"
               << "o"
               << "n"
               << "o"
               << "o"
               << "o"
               << "o"
               << "o"
               << "o"
               << "u"
               << "u"
               << "u"
               << "u"
               << "y"
               << "y";

  codecs << "windows-1257" << "ISO-8859-13" << "ISO-8859-2" << "windows-1250";
}

QString EncodingUtils::replaceDiacriticsWithASCII(const QString &str) const {
  QString output;
  for (int i = 0; i < str.length(); i++) {
    QChar c = str[i];
    int dIndex = diacritics.indexOf(c);
    if (dIndex < 0) {
      output.append(c);
    } else {
      QString replacement = replacements[dIndex];
      output.append(replacement);
    }
  }
  return output;
}

QString EncodingUtils::detectBufferEncoding(const QByteArray &buffer) const {
  const QChar replacement(QChar::ReplacementCharacter);
  const QString utf8Text = decode(buffer, "UTF-8");

  // the decoder puts U+FFFD in place of invalid bytes, but the text can also
  // contain that character
  const auto invalid =
      utf8Text.count(replacement) - buffer.count("\xEF\xBF\xBD");
  if (invalid <= 0) return "UTF-8";

  // a few damaged bytes do not make a UTF-8 file something else, while text in
  // a single-byte encoding hardly ever forms valid multi-byte sequences
  const auto validNonAscii = std::count_if(
      utf8Text.cbegin(), utf8Text.cend(),
      [&](QChar c) { return c.unicode() > 0x7F && c != replacement; });
  if (validNonAscii > invalid) return "UTF-8";

  int bestMatch = 0;
  QString from;

  for (const QString &codec : codecs) {
    if (!isEncodingAvailable(codec)) continue;
    const QString text = decode(buffer, codec);

    QStringList chars = QString::fromUtf8("ą/ś/ż/ć/ń/ł/ó/ę").split("/");

    int found = 0;

    for (const QString &c : chars) {
      if (text.contains(c, Qt::CaseInsensitive)) {
        ++found;
      }
    }

    if (found >= bestMatch) {
      bestMatch = found;
      from = codec;
    }
  }

  return from;
}

QString EncodingUtils::detectFileEncoding(const QString &filename) const {
  QFile f(filename);
  if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
    QString enc = detectBufferEncoding(f.readAll());
    f.close();
    return enc;
  }
  return "";
}

namespace {

QStringDecoder decoderFor(const QString &encoding) {
  // ICU would take an empty name for the default encoding
  if (encoding.isEmpty()) return QStringDecoder();
  return QStringDecoder(encoding.toLatin1().constData());
}

// Characters that the encoding lacks become question marks. QStringEncoder
// leaves the choice to ICU, which mostly writes a control character.
QByteArray encodeWith(const QString &text, const QString &encoding) {
  const QByteArray name = encoding.toLatin1();
  const auto encodePart = [&](QStringView part) -> QByteArray {
    return QStringEncoder(name.constData()).encode(part);
  };
  const auto isLossless = [&](QStringView part) {
    const QString decoded =
        QStringDecoder(name.constData()).decode(encodePart(part));
    return decoded == part;
  };

  if (isLossless(text)) return encodePart(text);

  QString encodable;
  for (qsizetype i = 0; i < text.size(); ++i) {
    const bool isPair = text.at(i).isHighSurrogate() && i + 1 < text.size();
    const QStringView character = QStringView(text).mid(i, isPair ? 2 : 1);
    if (isLossless(character)) {
      encodable += character;
    } else {
      encodable += '?';
    }
    if (isPair) ++i;
  }
  return encodePart(encodable);
}

}  // namespace

bool EncodingUtils::isEncodingAvailable(const QString &encoding) {
  return decoderFor(encoding).isValid();
}

QStringList EncodingUtils::availableEncodings() {
  // QStringConverter::availableCodecs() needs Qt 6.7 and lists hundreds of
  // aliases, so these are the usual names
  static const QStringList names = {
      "Big5",         "EUC-JP",       "EUC-KR",       "GB18030",
      "GBK",          "IBM850",       "IBM852",       "IBM866",
      "ISO-8859-1",   "ISO-8859-2",   "ISO-8859-3",   "ISO-8859-4",
      "ISO-8859-5",   "ISO-8859-6",   "ISO-8859-7",   "ISO-8859-8",
      "ISO-8859-9",   "ISO-8859-10",  "ISO-8859-13",  "ISO-8859-14",
      "ISO-8859-15",  "KOI8-R",       "KOI8-U",       "Shift_JIS",
      "TIS-620",      "UTF-16",       "UTF-16BE",     "UTF-16LE",
      "UTF-32",       "UTF-32BE",     "UTF-32LE",     "UTF-8",
      "windows-1250", "windows-1251", "windows-1252", "windows-1253",
      "windows-1254", "windows-1255", "windows-1256", "windows-1257",
      "windows-1258", "windows-874"};
  QStringList encodings;
  for (const QString &name : names) {
    if (isEncodingAvailable(name)) encodings << name;
  }
  return encodings;
}

QString EncodingUtils::decode(const QByteArray &data, const QString &encoding) {
  QStringDecoder decoder = decoderFor(encoding);
  if (!decoder.isValid()) return QString();
  QString text = decoder(data);
  // a byte order mark must not survive a change of encoding (upstream #200)
  if (text.startsWith(QChar(0xFEFF))) text.remove(0, 1);
  return text;
}

QByteArray EncodingUtils::encode(const QString &text, const QString &encoding) {
  return isEncodingAvailable(encoding) ? encodeWith(text, encoding)
                                       : QByteArray();
}

QString EncodingUtils::decodeText(const QByteArray &data,
                                  const QString &encoding) {
  if (const auto bomEncoding = QStringConverter::encodingForData(data)) {
    return QStringDecoder(*bomEncoding)(data);
  }
  QStringDecoder decoder = decoderFor(encoding);
  if (!decoder.isValid()) return QString::fromLatin1(data);
  return decoder(data);
}

QByteArray EncodingUtils::encodeText(const QString &text,
                                     const QString &encoding) {
  return isEncodingAvailable(encoding) ? encodeWith(text, encoding)
                                       : text.toLatin1();
}
