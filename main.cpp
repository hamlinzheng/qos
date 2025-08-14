#include <QCoreApplication>
#include <QTimer>
#include <QDebug>
#include <QThread>
#include <QObject>
#include "qos_core.h"

// 发布者工作线程类
class PublisherWorker : public QObject {
    Q_OBJECT

public:
    PublisherWorker() : publisher(nullptr), nodeHandle(nullptr), messageCount(0) {}

public slots:
    void initializeAndStart() {
        // 在发布者线程中初始化节点和发布者
        qos::init(0, nullptr, "qos_demo_publisher");
        nodeHandle = qos::getNodeHandle();
        publisher = nodeHandle->advertise<qos::StringMessage>("demo_topic", 10);
        
        QOS_INFO("Publisher node initialized in thread");
        
        QTimer* timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &PublisherWorker::publishMessage);
        timer->start(1000); // 每秒发布一次
        QOS_INFO("Publisher thread started");
    }

    void publishMessage() {
        // 移除了发布次数限制的判断，将持续发布消息
        qos::StringMessage msg;
        msg.data = QString("Hello QOS World! Message #%1 (from publisher thread)").arg(messageCount++);
        
        QOS_INFO("Publishing: " << msg.data);
        if (publisher) {
            publisher->publish(msg);
        }
        
        // 处理消息队列
        qos::spinOnce();
    }

signals:
    // 移除了publishingFinished信号，因为不再需要通知结束

private:
    qos::Publisher* publisher;
    qos::NodeHandle* nodeHandle;
    int messageCount; // 仅用于计数，不再用于控制停止
};

// 订阅者工作线程类
class SubscriberWorker : public QObject {
    Q_OBJECT

public:
    SubscriberWorker() : subscriber(nullptr), nodeHandle(nullptr) {}

public slots:
    void initializeAndStart() {
        // 在订阅者线程中初始化节点和订阅者
        qos::init(0, nullptr, "qos_demo_subscriber");
        nodeHandle = qos::getNodeHandle();
        subscriber = nodeHandle->subscribe<qos::StringMessage>("demo_topic", 10, 
            [this](const qos::StringMessage& msg) {
                QOS_INFO("Received message in subscriber thread: " << msg.data);
            });
        
        QOS_INFO("Subscriber node initialized in thread");
        
        QTimer* spinTimer = new QTimer(this);
        connect(spinTimer, &QTimer::timeout, this, &SubscriberWorker::processMessages);
        spinTimer->start(10); // 每10ms处理一次消息
        QOS_INFO("Subscriber thread started");
    }

    void processMessages() {
        qos::spinOnce();
    }

private:
    qos::Subscriber<qos::StringMessage>* subscriber;
    qos::NodeHandle* nodeHandle;
};

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    QOS_INFO("QOS Demo starting with separate threaded initialization...");
    
    // 创建发布者线程和工作对象
    QThread* publisherThread = new QThread(&app);
    PublisherWorker* publisherWorker = new PublisherWorker();
    publisherWorker->moveToThread(publisherThread);
    
    // 连接发布者线程信号
    QObject::connect(publisherThread, &QThread::started, publisherWorker, &PublisherWorker::initializeAndStart);
    QObject::connect(publisherThread, &QThread::finished, publisherWorker, &QObject::deleteLater);
    
    // 创建订阅者线程和工作对象
    QThread* subscriberThread = new QThread(&app);
    SubscriberWorker* subscriberWorker = new SubscriberWorker();
    subscriberWorker->moveToThread(subscriberThread);
    
    // 连接订阅者线程信号
    QObject::connect(subscriberThread, &QThread::started, subscriberWorker, &SubscriberWorker::initializeAndStart);
    QObject::connect(subscriberThread, &QThread::finished, subscriberWorker, &QObject::deleteLater);
    
    // 启动线程
    publisherThread->start();
    subscriberThread->start();
    
    return app.exec();
}

#include "main.moc"
