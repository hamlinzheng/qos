#include "node.h"
#include "publisher.h"
#include "subscriber.h"
#include "master.h"
#include <QDebug>

namespace qos {

Node::Node(const QString& name, QObject* parent)
    : QObject(parent)
    , m_name(name)
    , m_shutdown(false)
{
    // Register this node with the master
    Master::instance().registerNode(m_name, this);
    qDebug() << "Node created:" << m_name;
}

Node::~Node()
{
    shutdown();
    qDebug() << "Node destroyed:" << m_name;
}

QString Node::getName() const
{
    return m_name;
}

Publisher* Node::createPublisher(const QString& topic, const QString& messageType, int queueSize)
{
    if (m_shutdown) {
        qWarning() << "Cannot create publisher on shutdown node:" << m_name;
        return nullptr;
    }
    
    Publisher* publisher = new Publisher(topic, messageType, queueSize, this);
    m_publishers.append(publisher);
    
    // Connect destruction signal
    connect(publisher, &QObject::destroyed, this, &Node::onPublisherDestroyed);
    
    emit publisherCreated(publisher);
    qDebug() << "Publisher created for node" << m_name << "topic:" << topic;
    
    return publisher;
}

void Node::removePublisher(Publisher* publisher)
{
    if (m_publishers.removeOne(publisher)) {
        publisher->deleteLater();
        emit publisherRemoved(publisher);
        qDebug() << "Publisher removed from node:" << m_name;
    }
}

QList<Publisher*> Node::getPublishers() const
{
    return m_publishers;
}

Subscriber* Node::createSubscriber(const QString& topic, const QString& messageType, int queueSize)
{
    if (m_shutdown) {
        qWarning() << "Cannot create subscriber on shutdown node:" << m_name;
        return nullptr;
    }
    
    Subscriber* subscriber = new Subscriber(topic, messageType, queueSize, this);
    m_subscribers.append(subscriber);
    
    // Connect destruction signal
    connect(subscriber, &QObject::destroyed, this, &Node::onSubscriberDestroyed);
    
    emit subscriberCreated(subscriber);
    qDebug() << "Subscriber created for node" << m_name << "topic:" << topic;
    
    return subscriber;
}

void Node::removeSubscriber(Subscriber* subscriber)
{
    if (m_subscribers.removeOne(subscriber)) {
        subscriber->deleteLater();
        emit subscriberRemoved(subscriber);
        qDebug() << "Subscriber removed from node:" << m_name;
    }
}

QList<Subscriber*> Node::getSubscribers() const
{
    return m_subscribers;
}

void Node::shutdown()
{
    if (m_shutdown) {
        return;
    }
    
    m_shutdown = true;
    
    // Clean up all publishers
    for (Publisher* publisher : m_publishers) {
        publisher->deleteLater();
    }
    m_publishers.clear();
    
    // Clean up all subscribers
    for (Subscriber* subscriber : m_subscribers) {
        subscriber->deleteLater();
    }
    m_subscribers.clear();
    
    // Unregister from master
    Master::instance().unregisterNode(m_name);
    
    emit nodeShutdown();
    qDebug() << "Node shutdown:" << m_name;
}

bool Node::isShutdown() const
{
    return m_shutdown;
}

void Node::onPublisherDestroyed(QObject* publisher)
{
    m_publishers.removeOne(static_cast<Publisher*>(publisher));
}

void Node::onSubscriberDestroyed(QObject* subscriber)
{
    m_subscribers.removeOne(static_cast<Subscriber*>(subscriber));
}

} // namespace qos
