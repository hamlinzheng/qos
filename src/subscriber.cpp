#include "subscriber.h"
#include "message.h"
#include "master.h"
#include <QMutexLocker>
#include <QDebug>

namespace qos {

Subscriber::Subscriber(const QString& topic, const QString& messageType, 
                      int queueSize, QObject* parent)
    : QObject(parent)
    , m_topic(topic)
    , m_messageType(messageType)
    , m_queueSize(queueSize)
    , m_active(true)
{
    // Register with master
    Master::instance().registerSubscriber(m_topic, m_messageType, this);
    
    qDebug() << "Subscriber created for topic:" << m_topic << "message type:" << m_messageType;
}

Subscriber::~Subscriber()
{
    shutdown();
    qDebug() << "Subscriber destroyed for topic:" << m_topic;
}

QString Subscriber::getTopic() const
{
    return m_topic;
}

QString Subscriber::getMessageType() const
{
    return m_messageType;
}

int Subscriber::getQueueSize() const
{
    return m_queueSize;
}

int Subscriber::getNumPublishers() const
{
    return Master::instance().getPublishers(m_topic).size();
}

void Subscriber::setRawCallback(const std::function<void(std::shared_ptr<Message>)>& callback)
{
    m_callback = callback;
}

void Subscriber::clearCallback()
{
    m_callback = nullptr;
}

void Subscriber::setQueueSize(int size)
{
    QMutexLocker locker(&m_queueMutex);
    m_queueSize = size;
    
    // Trim queue if needed
    while (m_messageQueue.size() > m_queueSize) {
        m_messageQueue.dequeue();
    }
}

int Subscriber::getQueuedMessageCount() const
{
    QMutexLocker locker(&m_queueMutex);
    return m_messageQueue.size();
}

void Subscriber::clearQueue()
{
    QMutexLocker locker(&m_queueMutex);
    m_messageQueue.clear();
}

std::shared_ptr<Message> Subscriber::getNextMessage()
{
    QMutexLocker locker(&m_queueMutex);
    
    if (m_messageQueue.isEmpty()) {
        return nullptr;
    }
    
    return m_messageQueue.dequeue();
}

QList<std::shared_ptr<Message>> Subscriber::getAllMessages()
{
    QMutexLocker locker(&m_queueMutex);
    
    QList<std::shared_ptr<Message>> messages;
    while (!m_messageQueue.isEmpty()) {
        messages.append(m_messageQueue.dequeue());
    }
    
    return messages;
}

bool Subscriber::isActive() const
{
    return m_active;
}

void Subscriber::shutdown()
{
    if (!m_active) {
        return;
    }
    
    m_active = false;
    
    // Unregister from master
    Master::instance().unregisterSubscriber(m_topic, this);
    
    // Clear queue and callback
    clearQueue();
    clearCallback();
    
    emit subscriberShutdown();
    qDebug() << "Subscriber shutdown for topic:" << m_topic;
}

void Subscriber::onMessageReceived(std::shared_ptr<Message> message)
{
    if (!m_active || !message) {
        return;
    }
    
    // Verify message type
    if (message->getMessageType() != m_messageType) {
        qWarning() << "Message type mismatch: expected" << m_messageType 
                   << "got" << message->getMessageType();
        return;
    }
    
    processMessage(message);
}

void Subscriber::enqueueMessage(std::shared_ptr<Message> message)
{
    QMutexLocker locker(&m_queueMutex);
    
    // Add to queue
    m_messageQueue.enqueue(message);
    
    // Trim queue if it exceeds size limit
    while (m_messageQueue.size() > m_queueSize) {
        m_messageQueue.dequeue();
    }
}

void Subscriber::processMessage(std::shared_ptr<Message> message)
{
    // If there's a callback, use it immediately
    if (m_callback) {
        m_callback(message);
    } else {
        // Otherwise, enqueue the message for later retrieval
        enqueueMessage(message);
    }
    
    // Always emit the signal for other components that might be listening
    emit messageReceived(message);
}

} // namespace qos
