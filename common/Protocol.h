#ifndef CHATROOM_PROTOCOL_H
#define CHATROOM_PROTOCOL_H

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace ChatProtocol {

const int MaxFrameBytes = 64 * 1024;
const int MaxMessageChars = 2000;

QByteArray encode(const QJsonObject &packet);
QJsonObject packet(const QString &type);

class JsonLineParser
{
public:
    bool feed(const QByteArray &bytes, QList<QJsonObject> *packets,
              QString *errorMessage);
    void reset();

private:
    QByteArray m_buffer;
};

} // namespace ChatProtocol

#endif // CHATROOM_PROTOCOL_H
