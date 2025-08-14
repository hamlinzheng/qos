#ifndef QOS_CORE_H
#define QOS_CORE_H

#include <QObject>
#include <QTimer>
#include <QDebug>
#include <QVariant>
#include <QHash>
#include <QList>
#include <QSharedPointer>
#include <QMutex>
#include <QMutexLocker>
#include <functional>

namespace qos {

// 前向声明
class Node;
class NodeHandle;
class Publisher;
class SubscriberBase;

// Message基类
class Message {
public:
    Message() = default;
    virtual ~Message() = default;
    virtual QVariant toVariant() const = 0;
    virtual void fromVariant(const QVariant& variant) = 0;
    virtual QString getType() const = 0;
};

// String消息类型
class StringMessage : public Message {
public:
    QString data;
    
    StringMessage() = default;
    StringMessage(const QString& str) : data(str) {}
    
    QVariant toVariant() const override {
        return QVariant(data);
    }
    
    void fromVariant(const QVariant& variant) override {
        data = variant.toString();
    }
    
    QString getType() const override {
        return "qos/String";
    }
};

// 发布者类
class Publisher : public QObject {
    Q_OBJECT
    
public:
    Publisher(const QString& topic, int queueSize, QObject* parent = nullptr);
    ~Publisher();
    
    template<typename T>
    void publish(const T& msg) {
        QVariant variant = msg.toVariant();
        emit messagePublished(topic_, variant, T().getType());
    }
    
    QString getTopic() const { return topic_; }
    int getQueueSize() const { return queueSize_; }

signals:
    void messagePublished(const QString& topic, const QVariant& message, const QString& messageType);

private:
    QString topic_;
    int queueSize_;
};

// 订阅者基类
class SubscriberBase : public QObject {
    Q_OBJECT
    
public:
    SubscriberBase(const QString& topic, int queueSize, const QString& messageType, QObject* parent = nullptr)
        : QObject(parent), topic_(topic), queueSize_(queueSize), messageType_(messageType) {}
    
    virtual ~SubscriberBase() = default;
    
    QString getTopic() const { return topic_; }
    int getQueueSize() const { return queueSize_; }
    QString getMessageType() const { return messageType_; }

public slots:
    void onMessageReceived(const QString& topic, const QVariant& message, const QString& messageType);

protected:
    virtual void handleMessage(const QVariant& variant) = 0;
    
    QString topic_;
    int queueSize_;
    QString messageType_;
};

// 模板Subscriber类声明在qos_subscriber.h中
template<typename T> class Subscriber;
template<typename T>
class Subscriber : public SubscriberBase {
public:
    Subscriber(const QString& topic, int queueSize, 
               std::function<void(const T&)> callback, QObject* parent = nullptr)
        : SubscriberBase(topic, queueSize, T().getType(), parent), callback_(callback) {
    }
    
protected:
    void handleMessage(const QVariant& variant) override {
        if (callback_) {
            T msg;
            msg.fromVariant(variant);
            callback_(msg);
        }
    }
    
private:
    std::function<void(const T&)> callback_;
};


// 节点句柄类
class NodeHandle : public QObject {
    Q_OBJECT
    
public:
    NodeHandle(QObject* parent = nullptr);
    ~NodeHandle();
    
    template<typename T>
    Publisher* advertise(const QString& topic, int queueSize) {
        QMutexLocker locker(&mutex_);
        
        // 检查是否已经存在该topic的发布者
        QString key = topic + "_" + T().getType();
        if (publishers_.contains(key)) {
            return publishers_[key];
        }
        
        // 创建新的发布者
        Publisher* pub = new Publisher(topic, queueSize, this);
        publishers_[key] = pub;
        
        // 连接信号到节点
        connect(pub, &Publisher::messagePublished, 
                this, &NodeHandle::onMessagePublished);
        
        return pub;
    }
    
    template<typename T>
    Subscriber<T>* subscribe(const QString& topic, int queueSize, 
                         std::function<void(const T&)> callback) {
        QMutexLocker locker(&mutex_);
        
        // 创建新的订阅者
        Subscriber<T>* sub = new Subscriber<T>(topic, queueSize, callback, this);
        subscribers_.append(sub);
        
        // 连接信号
        connect(this, &NodeHandle::messageReceived,
                sub, &SubscriberBase::onMessageReceived);
        
        return sub;
    }
    
    static bool ok() { return isRunning_; }
    static void shutdown() { isRunning_ = false; }

signals:
    void messageReceived(const QString& topic, const QVariant& message, const QString& messageType);

public slots:
    void onMessagePublished(const QString& topic, const QVariant& message, const QString& messageType);
    void spinOnce();
    void spin();

private:
    static bool isRunning_;
    QHash<QString, Publisher*> publishers_;
    QList<SubscriberBase*> subscribers_;
    QMutex mutex_;
    QTimer* spinTimer_;
};

// 节点类
class Node : public QObject {
    Q_OBJECT
    
public:
    static Node& instance();
    
    void init(int argc, char** argv, const QString& nodeName);
    NodeHandle* getNodeHandle() { return nodeHandle_; }
    
    QString getNodeName() const { return nodeName_; }
    bool isInitialized() const { return initialized_; }

private:
    Node() : initialized_(false), nodeHandle_(nullptr) {}
    ~Node() = default;
    
    bool initialized_;
    QString nodeName_;
    NodeHandle* nodeHandle_;
    
    static Node* instance_;
    static QMutex instanceMutex_;
};

// Rate类 - 用于控制循环频率
class Rate : public QObject {
    Q_OBJECT
    
public:
    Rate(double frequency, QObject* parent = nullptr);
    void sleep();
    
private:
    QTimer* timer_;
    int intervalMs_;
};

// 便利函数
inline void init(int argc, char** argv, const QString& nodeName) {
    Node::instance().init(argc, argv, nodeName);
}

inline NodeHandle* getNodeHandle() {
    return Node::instance().getNodeHandle();
}

inline bool ok() {
    return NodeHandle::ok();
}

inline void shutdown() {
    NodeHandle::shutdown();
}

inline void spinOnce() {
    if (Node::instance().getNodeHandle()) {
        Node::instance().getNodeHandle()->spinOnce();
    }
}

inline void spin() {
    if (Node::instance().getNodeHandle()) {
        Node::instance().getNodeHandle()->spin();
    }
}

// 宏定义，类似ROS的日志宏
#define QOS_INFO(msg) qDebug() << "[INFO]" << msg
#define QOS_WARN(msg) qWarning() << "[WARN]" << msg
#define QOS_ERROR(msg) qCritical() << "[ERROR]" << msg

} // namespace qos

// 包含模板实现
// #include "qos_subscriber.h"

#endif // QOS_CORE_H
