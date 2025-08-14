#include "publisher.h"
#include "message.h"
#include "master.h"
#include <QTimer>
#include <QMutexLocker>
#include <QDebug>

namespace qos {

Publisher::Publisher(const QString& topic, const QString& messageType, 
                    int queueSize, QObject* parent)
    : QObject(parent)
    , m_topic(topic)
    , m_messageType(messageType)
    , m_queueSize(queueSize)
    , m_active(true)
{
    // Register with master
    Master::instance().registerPublisher(m_topic, m_messageType, this);
    
    // Set up queue processing timer
    QTimer* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Publisher::processQueue);
    timer->start(1); // Process queue every 1ms
    
    qDebug() << "Publisher created for topic:" << m_topic << "message type:" << m_messageType;
}

Publisher::~Publisher()
{
    shutdown();
    qDebug() << "Publisher destroyed for topic:" << m_topic;
}

QString Publisher::getTopic() const
{
    return m_topic;
}

QString Publisher::getMessageType() const
{
    return m_messageType;
}

int Publisher::getQueueSize() const
{
    return m_queueSize;
}

int Publisher::getNumSubscribers() const
{
    return Master::instance().getSubscribers(m_topic).size();
}

void Publisher::publish(std::shared_ptr<Message> message)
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
    
    // Update timestamp
    message->setTimestamp(QDateTime::currentDateTime());
    
    enqueueMessage(message);
}

void Publisher::publishRaw(const QVariant& data)
{
    // This would need a concrete message type that can handle QVariant
    // For now, we'll just emit a warning
    qWarning() << "publishRaw not implemented - use publish() with a proper Message object";
}

void Publisher::setQueueSize(int size)
{
    QMutexLocker locker(&m_queueMutex);
    m_queueSize = size;
    
    // Trim queue if needed
    while (m_messageQueue.size() > m_queueSize) {
        m_messageQueue.dequeue();
    }
}

int Publisher::getQueuedMessageCount() const
{
    QMutexLocker locker(&m_queueMutex);
    return m_messageQueue.size();
}

void Publisher::clearQueue()
{
    QMutexLocker locker(&m_queueMutex);
    m_messageQueue.clear();
}

bool Publisher::isActive() const
{
    return m_active;
}

void Publisher::shutdown()
{
    if (!m_active) {
        return;
    }
    
    m_active = false;
    
    // Unregister from master
    Master::instance().unregisterPublisher(m_topic, this);
    
    // Clear queue
    clearQueue();
    
    emit publisherShutdown();
    qDebug() << "Publisher shutdown for topic:" << m_topic;
}

void Publisher::enqueueMessage(std::shared_ptr<Message> message)
{
    QMutexLocker locker(&m_queueMutex);
    
    // Add to queue
    m_messageQueue.enqueue(message);
    
    // Trim queue if it exceeds size limit
    while (m_messageQueue.size() > m_queueSize) {
        m_messageQueue.dequeue();
    }
}

void Publisher::processQueue()
{
    if (!m_active) {
        return;
    }
    
    std::shared_ptr<Message> message;
    
    {
        QMutexLocker locker(&m_queueMutex);
        if (m_messageQueue.isEmpty()) {
            return;
        }
        message = m_messageQueue.dequeue();
    }
    
    // Emit signal - this will be connected to subscribers by Master
    emit messagePublished(message);
}

} // namespace qos
