#include "Protocol.h"

#include <QJsonDocument>
#include <QJsonParseError>

namespace ChatProtocol {

QByteArray encode(const QJsonObject &packet)
{
    return QJsonDocument(packet).toJson(QJsonDocument::Compact) + '\n';
}

QJsonObject packet(const QString &type)
{
    QJsonObject result;
    result.insert(QStringLiteral("type"), type);
    return result;
}

bool JsonLineParser::feed(const QByteArray &bytes, QList<QJsonObject> *packets,
                          QString *errorMessage)
{
    if (!packets || !errorMessage)
        return false;

    m_buffer.append(bytes);
    while (true) {
        const int newline = m_buffer.indexOf('\n');
        if (newline < 0) {
            if (m_buffer.size() > MaxFrameBytes) {
                *errorMessage = QStringLiteral("消息帧超过 %1 字节")
                                    .arg(MaxFrameBytes);
                reset();
                return false;
            }
            break;
        }
        if (newline > MaxFrameBytes) {
            *errorMessage = QStringLiteral("消息帧超过 %1 字节")
                                .arg(MaxFrameBytes);
            reset();
            return false;
        }

        QByteArray line = m_buffer.left(newline);
        m_buffer.remove(0, newline + 1);
        if (line.endsWith('\r'))
            line.chop(1);
        if (line.trimmed().isEmpty())
            continue;

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            *errorMessage = QStringLiteral("无效的 JSON 消息：%1")
                                .arg(parseError.errorString());
            reset();
            return false;
        }
        packets->append(document.object());
    }
    return true;
}

void JsonLineParser::reset()
{
    m_buffer.clear();
}

} // namespace ChatProtocol
