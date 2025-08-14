#ifndef MASTER_H
#define MASTER_H

#include <QObject>
#include <QString>
#include <QHash>
#include <QSet>
#include <QMutex>
#include <memory>

namespace qos {

class Node;
class Publisher;
class Subscriber;

/**
 * @brief Master node that manages all publishers and subscribers
 * 
 * The Master is a singleton that maintains global state of the QOS system:
 * - Keeps track of all nodes
 * - Maintains topic-to-publisher/subscriber mappings
 * - Handles connection establishment between publishers and subscribers
 */
class Master : public QObject
{
    Q_OBJECT

public:
    static Master& instance();
    
    // Node management
    void registerNode(const QString& nodeName, Node* node);
    void unregisterNode(const QString& nodeName);
    Node* getNode(const QString& nodeName) const;
    QStringList getNodeNames() const;

    // Publisher management
    void registerPublisher(const QString& topic, const QString& messageType, Publisher* publisher);
    void unregisterPublisher(const QString& topic, Publisher* publisher);
    QList<Publisher*> getPublishers(const QString& topic) const;
    QStringList getTopicsForPublishers() const;

    // Subscriber management  
    void registerSubscriber(const QString& topic, const QString& messageType, Subscriber* subscriber);
    void unregisterSubscriber(const QString& topic, Subscriber* subscriber);
    QList<Subscriber*> getSubscribers(const QString& topic) const;
    QStringList getTopicsForSubscribers() const;

    // Connection management
    void establishConnections(const QString& topic);
    void removeConnections(const QString& topic, Publisher* publisher = nullptr, Subscriber* subscriber = nullptr);

    // Information queries
    bool isTopicPublished(const QString& topic) const;
    bool isTopicSubscribed(const QString& topic) const;
    QStringList getAllTopics() const;

signals:
    void nodeRegistered(const QString& nodeName);
    void nodeUnregistered(const QString& nodeName);
    void topicAdvertised(const QString& topic, const QString& messageType);
    void topicUnadvertised(const QString& topic);

private:
    explicit Master(QObject* parent = nullptr);
    ~Master() = default;
    Master(const Master&) = delete;
    Master& operator=(const Master&) = delete;

    struct TopicInfo {
        QString messageType;
        QSet<Publisher*> publishers;
        QSet<Subscriber*> subscribers;
    };

    mutable QMutex m_mutex;
    QHash<QString, Node*> m_nodes;
    QHash<QString, TopicInfo> m_topics;
    
    void connectPublisherToSubscribers(Publisher* publisher, const QSet<Subscriber*>& subscribers);
    void disconnectPublisherFromSubscribers(Publisher* publisher, const QSet<Subscriber*>& subscribers);
};

} // namespace qos

#endif // MASTER_H
