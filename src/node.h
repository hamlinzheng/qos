#ifndef NODE_H
#define NODE_H

#include <QObject>
#include <QString>
#include <QList>
#include <functional>
#include <memory>
#include <type_traits>

namespace qos {

class Publisher;
class Subscriber;
class Message;

/**
 * @brief A node in the QOS system
 * 
 * A node represents a component that can contain multiple publishers and subscribers.
 * Nodes are not globally unique and can have the same name.
 * Each node manages its own publishers and subscribers.
 */
class Node : public QObject
{
    Q_OBJECT

public:
    explicit Node(const QString& name, QObject* parent = nullptr);
    virtual ~Node();

    // Node information
    QString getName() const;
    
    // Publisher management
    template<typename MessageType>
    Publisher* advertise(const QString& topic, int queueSize = 10);
    
    Publisher* createPublisher(const QString& topic, const QString& messageType, int queueSize = 10);
    void removePublisher(Publisher* publisher);
    QList<Publisher*> getPublishers() const;

    // Subscriber management
    template<typename MessageType>
    Subscriber* subscribe(const QString& topic, int queueSize = 10, 
                         const std::function<void(std::shared_ptr<MessageType>)>& callback = nullptr);
    
    Subscriber* createSubscriber(const QString& topic, const QString& messageType, int queueSize = 10);
    void removeSubscriber(Subscriber* subscriber);
    QList<Subscriber*> getSubscribers() const;

    // Utility methods
    void shutdown();
    bool isShutdown() const;

signals:
    void publisherCreated(Publisher* publisher);
    void subscriberCreated(Subscriber* subscriber);
    void publisherRemoved(Publisher* publisher);
    void subscriberRemoved(Subscriber* subscriber);
    void nodeShutdown();

private slots:
    void onPublisherDestroyed(QObject* publisher);
    void onSubscriberDestroyed(QObject* subscriber);

private:
    QString m_name;
    QList<Publisher*> m_publishers;
    QList<Subscriber*> m_subscribers;
    bool m_shutdown;
};

} // namespace qos

// Include template implementation
#include "node_impl.hpp"

#endif // NODE_H
