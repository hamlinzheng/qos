#ifndef PUBLISHER_H
#define PUBLISHER_H

#include <QObject>
#include <QString>
#include <QQueue>
#include <QMutex>
#include <QDebug>
#include <memory>
#include <type_traits>

namespace qos {

class Message;

/**
 * @brief Publisher class for publishing messages to a topic
 * 
 * Publishers send messages to subscribers via Qt's signal-slot mechanism.
 * The Master handles the connection establishment between publishers and subscribers.
 */
class Publisher : public QObject
{
    Q_OBJECT

public:
    explicit Publisher(const QString& topic, const QString& messageType, 
                      int queueSize = 10, QObject* parent = nullptr);
    virtual ~Publisher();

    // Publisher information
    QString getTopic() const;
    QString getMessageType() const;
    int getQueueSize() const;
    int getNumSubscribers() const;
    
    // Publishing
    template<typename MessageType>
    void publish(std::shared_ptr<MessageType> message);
    
    void publish(std::shared_ptr<Message> message);
    void publishRaw(const QVariant& data);

    // Queue management
    void setQueueSize(int size);
    int getQueuedMessageCount() const;
    void clearQueue();

    // State
    bool isActive() const;
    void shutdown();

signals:
    /**
     * @brief Signal emitted when a message is published
     * @param message The published message
     */
    void messagePublished(std::shared_ptr<qos::Message> message);
    
    void publisherShutdown();

private slots:
    void processQueue();

private:
    QString m_topic;
    QString m_messageType;
    int m_queueSize;
    bool m_active;
    
    mutable QMutex m_queueMutex;
    QQueue<std::shared_ptr<Message>> m_messageQueue;
    
    void enqueueMessage(std::shared_ptr<Message> message);
};

// Template implementation
template<typename MessageType>
void Publisher::publish(std::shared_ptr<MessageType> message)
{
    static_assert(std::is_base_of_v<Message, MessageType>, 
                  "MessageType must inherit from qos::Message");
    
    if (!message) {
        return;
    }
    
    // Ensure the message type matches
    if (message->getMessageType() != m_messageType) {
        qWarning() << "Message type mismatch: expected" << m_messageType 
                   << "got" << message->getMessageType();
        return;
    }
    
    publish(std::static_pointer_cast<Message>(message));
}

} // namespace qos

#endif // PUBLISHER_H
