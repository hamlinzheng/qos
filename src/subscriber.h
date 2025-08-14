#ifndef SUBSCRIBER_H
#define SUBSCRIBER_H

#include <QObject>
#include <QString>
#include <QQueue>
#include <QMutex>
#include <QDebug>
#include <functional>
#include <memory>
#include <type_traits>

namespace qos {

class Message;

/**
 * @brief Subscriber class for receiving messages from a topic
 * 
 * Subscribers receive messages from publishers via Qt's signal-slot mechanism.
 * The Master handles the connection establishment between publishers and subscribers.
 */
class Subscriber : public QObject
{
    Q_OBJECT

public:
    explicit Subscriber(const QString& topic, const QString& messageType, 
                       int queueSize = 10, QObject* parent = nullptr);
    virtual ~Subscriber();

    // Subscriber information
    QString getTopic() const;
    QString getMessageType() const;
    int getQueueSize() const;
    int getNumPublishers() const;
    
    // Callback management
    template<typename MessageType>
    void setCallback(const std::function<void(std::shared_ptr<MessageType>)>& callback);
    
    void setRawCallback(const std::function<void(std::shared_ptr<Message>)>& callback);
    void clearCallback();
    
    // Queue management
    void setQueueSize(int size);
    int getQueuedMessageCount() const;
    void clearQueue();
    
    // Message retrieval (alternative to callbacks)
    std::shared_ptr<Message> getNextMessage();
    QList<std::shared_ptr<Message>> getAllMessages();
    
    // State
    bool isActive() const;
    void shutdown();

signals:
    /**
     * @brief Signal emitted when a message is received
     * @param message The received message
     */
    void messageReceived(std::shared_ptr<qos::Message> message);
    
    void subscriberShutdown();

public slots:
    /**
     * @brief Slot called by Master when a message is published to this subscriber's topic
     * @param message The published message
     */
    void onMessageReceived(std::shared_ptr<qos::Message> message);

private:
    QString m_topic;
    QString m_messageType;
    int m_queueSize;
    bool m_active;
    
    mutable QMutex m_queueMutex;
    QQueue<std::shared_ptr<Message>> m_messageQueue;
    
    std::function<void(std::shared_ptr<Message>)> m_callback;
    
    void enqueueMessage(std::shared_ptr<Message> message);
    void processMessage(std::shared_ptr<Message> message);
};

// Template implementation
template<typename MessageType>
void Subscriber::setCallback(const std::function<void(std::shared_ptr<MessageType>)>& callback)
{
    static_assert(std::is_base_of_v<Message, MessageType>, 
                  "MessageType must inherit from qos::Message");
    
    if (callback) {
        m_callback = [callback](std::shared_ptr<Message> msg) {
            auto typedMsg = std::dynamic_pointer_cast<MessageType>(msg);
            if (typedMsg) {
                callback(typedMsg);
            } else {
                qWarning() << "Failed to cast message to expected type in subscriber callback";
            }
        };
    } else {
        m_callback = nullptr;
    }
}

} // namespace qos

#endif // SUBSCRIBER_H
