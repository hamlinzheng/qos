#include "master.h"
#include "node.h"
#include "publisher.h"
#include "subscriber.h"
#include <QMutexLocker>
#include <QDebug>

namespace qos {

Master& Master::instance()
{
    static Master instance;
    return instance;
}

Master::Master(QObject* parent)
    : QObject(parent)
{
}

void Master::registerNode(const QString& nodeName, Node* node)
{
    QMutexLocker locker(&m_mutex);
    
    if (m_nodes.contains(nodeName)) {
        qWarning() << "Node" << nodeName << "already registered, replacing existing node";
    }
    
    m_nodes[nodeName] = node;
    emit nodeRegistered(nodeName);
    
    qDebug() << "Node registered:" << nodeName;
}

void Master::unregisterNode(const QString& nodeName)
{
    QMutexLocker locker(&m_mutex);
    
    if (m_nodes.remove(nodeName) > 0) {
        emit nodeUnregistered(nodeName);
        qDebug() << "Node unregistered:" << nodeName;
    }
}

Node* Master::getNode(const QString& nodeName) const
{
    QMutexLocker locker(&m_mutex);
    return m_nodes.value(nodeName, nullptr);
}

QStringList Master::getNodeNames() const
{
    QMutexLocker locker(&m_mutex);
    return m_nodes.keys();
}

void Master::registerPublisher(const QString& topic, const QString& messageType, Publisher* publisher)
{
    QMutexLocker locker(&m_mutex);
    
    TopicInfo& info = m_topics[topic];
    
    // Check message type compatibility
    if (!info.messageType.isEmpty() && info.messageType != messageType) {
        qWarning() << "Message type mismatch for topic" << topic 
                   << ": existing" << info.messageType << "vs new" << messageType;
        return;
    }
    
    info.messageType = messageType;
    info.publishers.insert(publisher);
    
    if (info.publishers.size() == 1 && info.subscribers.isEmpty()) {
        emit topicAdvertised(topic, messageType);
    }
    
    // Establish connections with existing subscribers
    connectPublisherToSubscribers(publisher, info.subscribers);
    
    qDebug() << "Publisher registered for topic:" << topic << "message type:" << messageType;
}

void Master::unregisterPublisher(const QString& topic, Publisher* publisher)
{
    QMutexLocker locker(&m_mutex);
    
    if (!m_topics.contains(topic)) {
        return;
    }
    
    TopicInfo& info = m_topics[topic];
    if (info.publishers.remove(publisher)) {
        // Disconnect from all subscribers
        disconnectPublisherFromSubscribers(publisher, info.subscribers);
        
        // Remove topic if no publishers or subscribers remain
        if (info.publishers.isEmpty() && info.subscribers.isEmpty()) {
            m_topics.remove(topic);
            emit topicUnadvertised(topic);
        }
        
        qDebug() << "Publisher unregistered for topic:" << topic;
    }
}

QList<Publisher*> Master::getPublishers(const QString& topic) const
{
    QMutexLocker locker(&m_mutex);
    
    if (m_topics.contains(topic)) {
        return m_topics[topic].publishers.values();
    }
    return {};
}

QStringList Master::getTopicsForPublishers() const
{
    QMutexLocker locker(&m_mutex);
    
    QStringList topics;
    for (auto it = m_topics.begin(); it != m_topics.end(); ++it) {
        if (!it.value().publishers.isEmpty()) {
            topics.append(it.key());
        }
    }
    return topics;
}

void Master::registerSubscriber(const QString& topic, const QString& messageType, Subscriber* subscriber)
{
    QMutexLocker locker(&m_mutex);
    
    TopicInfo& info = m_topics[topic];
    
    // Check message type compatibility
    if (!info.messageType.isEmpty() && info.messageType != messageType) {
        qWarning() << "Message type mismatch for topic" << topic 
                   << ": existing" << info.messageType << "vs new" << messageType;
        return;
    }
    
    info.messageType = messageType;
    info.subscribers.insert(subscriber);
    
    // Connect to all existing publishers
    for (Publisher* publisher : info.publishers) {
        connectPublisherToSubscribers(publisher, {subscriber});
    }
    
    qDebug() << "Subscriber registered for topic:" << topic << "message type:" << messageType;
}

void Master::unregisterSubscriber(const QString& topic, Subscriber* subscriber)
{
    QMutexLocker locker(&m_mutex);
    
    if (!m_topics.contains(topic)) {
        return;
    }
    
    TopicInfo& info = m_topics[topic];
    if (info.subscribers.remove(subscriber)) {
        // Disconnect from all publishers
        for (Publisher* publisher : info.publishers) {
            disconnectPublisherFromSubscribers(publisher, {subscriber});
        }
        
        // Remove topic if no publishers or subscribers remain
        if (info.publishers.isEmpty() && info.subscribers.isEmpty()) {
            m_topics.remove(topic);
            emit topicUnadvertised(topic);
        }
        
        qDebug() << "Subscriber unregistered for topic:" << topic;
    }
}

QList<Subscriber*> Master::getSubscribers(const QString& topic) const
{
    QMutexLocker locker(&m_mutex);
    
    if (m_topics.contains(topic)) {
        return m_topics[topic].subscribers.values();
    }
    return {};
}

QStringList Master::getTopicsForSubscribers() const
{
    QMutexLocker locker(&m_mutex);
    
    QStringList topics;
    for (auto it = m_topics.begin(); it != m_topics.end(); ++it) {
        if (!it.value().subscribers.isEmpty()) {
            topics.append(it.key());
        }
    }
    return topics;
}

void Master::establishConnections(const QString& topic)
{
    QMutexLocker locker(&m_mutex);
    
    if (!m_topics.contains(topic)) {
        return;
    }
    
    const TopicInfo& info = m_topics[topic];
    for (Publisher* publisher : info.publishers) {
        connectPublisherToSubscribers(publisher, info.subscribers);
    }
}

void Master::removeConnections(const QString& topic, Publisher* publisher, Subscriber* subscriber)
{
    QMutexLocker locker(&m_mutex);
    
    if (!m_topics.contains(topic)) {
        return;
    }
    
    const TopicInfo& info = m_topics[topic];
    
    if (publisher && subscriber) {
        // Remove specific connection
        disconnectPublisherFromSubscribers(publisher, {subscriber});
    } else if (publisher) {
        // Remove all connections for this publisher
        disconnectPublisherFromSubscribers(publisher, info.subscribers);
    } else if (subscriber) {
        // Remove all connections for this subscriber
        for (Publisher* pub : info.publishers) {
            disconnectPublisherFromSubscribers(pub, {subscriber});
        }
    } else {
        // Remove all connections for this topic
        for (Publisher* pub : info.publishers) {
            disconnectPublisherFromSubscribers(pub, info.subscribers);
        }
    }
}

bool Master::isTopicPublished(const QString& topic) const
{
    QMutexLocker locker(&m_mutex);
    return m_topics.contains(topic) && !m_topics[topic].publishers.isEmpty();
}

bool Master::isTopicSubscribed(const QString& topic) const
{
    QMutexLocker locker(&m_mutex);
    return m_topics.contains(topic) && !m_topics[topic].subscribers.isEmpty();
}

QStringList Master::getAllTopics() const
{
    QMutexLocker locker(&m_mutex);
    return m_topics.keys();
}

void Master::connectPublisherToSubscribers(Publisher* publisher, const QSet<Subscriber*>& subscribers)
{
    for (Subscriber* subscriber : subscribers) {
        // Use Qt's signal-slot mechanism to connect publisher to subscriber
        QObject::connect(publisher, SIGNAL(messagePublished(std::shared_ptr<qos::Message>)),
                        subscriber, SLOT(onMessageReceived(std::shared_ptr<qos::Message>)),
                        Qt::QueuedConnection);
    }
}

void Master::disconnectPublisherFromSubscribers(Publisher* publisher, const QSet<Subscriber*>& subscribers)
{
    for (Subscriber* subscriber : subscribers) {
        QObject::disconnect(publisher, SIGNAL(messagePublished(std::shared_ptr<qos::Message>)),
                           subscriber, SLOT(onMessageReceived(std::shared_ptr<qos::Message>)));
    }
}

} // namespace qos
