#ifndef MESSAGE_H
#define MESSAGE_H

#include <QObject>
#include <QVariant>
#include <QDateTime>
#include <QMetaType>
#include <memory>

namespace qos {

/**
 * @brief Base class for all messages in the QOS system
 * 
 * All messages that can be published and subscribed must inherit from this class.
 * This provides a common interface and metadata for message handling.
 */
class Message : public QObject
{
    Q_OBJECT

public:
    explicit Message(QObject* parent = nullptr);
    virtual ~Message() = default;

    // Message metadata
    QString getMessageType() const;
    QDateTime getTimestamp() const;
    void setTimestamp(const QDateTime& timestamp);

    // Serialization support
    virtual QVariant toVariant() const = 0;
    virtual void fromVariant(const QVariant& data) = 0;

    // Clone support
    virtual std::shared_ptr<Message> clone() const = 0;

protected:
    void setMessageType(const QString& type);

private:
    QString m_messageType;
    QDateTime m_timestamp;
};

} // namespace qos

// Register the shared_ptr<Message> type with Qt's meta-object system
Q_DECLARE_METATYPE(std::shared_ptr<qos::Message>)

#endif // MESSAGE_H
