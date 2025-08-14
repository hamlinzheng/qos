#include "message.h"
#include <QMetaType>

namespace qos {

// Register the meta type on initialization
static int messageMetaType = qRegisterMetaType<std::shared_ptr<qos::Message>>("std::shared_ptr<qos::Message>");

Message::Message(QObject* parent)
    : QObject(parent)
    , m_timestamp(QDateTime::currentDateTime())
{
}

QString Message::getMessageType() const
{
    return m_messageType;
}

QDateTime Message::getTimestamp() const
{
    return m_timestamp;
}

void Message::setTimestamp(const QDateTime& timestamp)
{
    m_timestamp = timestamp;
}

void Message::setMessageType(const QString& type)
{
    m_messageType = type;
}

} // namespace qos
