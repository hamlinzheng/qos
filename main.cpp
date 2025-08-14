#include <QCoreApplication>
#include <QTimer>
#include <QDebug>
#include <QThread>
#include <memory>

#include "src/qos.h"

// Example message type
class StringMessage : public qos::Message
{
    Q_OBJECT

public:
    StringMessage(const QString& content = "", QObject* parent = nullptr)
        : qos::Message(parent), m_content(content)
    {
        setMessageType("StringMessage");
    }

    QString getContent() const { return m_content; }
    void setContent(const QString& content) { m_content = content; }

    QVariant toVariant() const override
    {
        return m_content;
    }

    void fromVariant(const QVariant& data) override
    {
        m_content = data.toString();
    }

    std::shared_ptr<qos::Message> clone() const override
    {
        return std::make_shared<StringMessage>(m_content);
    }

private:
    QString m_content;
};

// Publisher thread worker
class PublisherWorker : public QObject
{
    Q_OBJECT

public:
    PublisherWorker(QObject* parent = nullptr) : QObject(parent) {}

public slots:
    void initialize()
    {
        // Create publisher node and publisher in this thread
        m_publisherNode = std::make_unique<qos::Node>("publisher_node");
        m_publisher = m_publisherNode->advertise<StringMessage>("chatter");

        // Set up periodic publishing timer
        m_publishTimer = new QTimer(this);
        connect(m_publishTimer, &QTimer::timeout, this, &PublisherWorker::publishMessage);
        m_publishTimer->start(1000); // Publish every second

        qDebug() << "Publisher initialized in thread:" << QThread::currentThreadId();
    }

    void cleanup()
    {
        if (m_publishTimer) {
            m_publishTimer->stop();
        }
        m_publisherNode.reset();
        qDebug() << "Publisher cleaned up";
    }

private slots:
    void publishMessage()
    {
        static int counter = 0;
        auto message = std::make_shared<StringMessage>(QString("Hello World %1").arg(++counter));
        m_publisher->publish(message);
        qDebug() << "Published:" << message->getContent() << "in thread:" << QThread::currentThreadId();
    }

private:
    std::unique_ptr<qos::Node> m_publisherNode;
    qos::Publisher* m_publisher = nullptr;
    QTimer* m_publishTimer = nullptr;
};

// Subscriber thread worker
class SubscriberWorker : public QObject
{
    Q_OBJECT

public:
    SubscriberWorker(QObject* parent = nullptr) : QObject(parent) {}

public slots:
    void initialize()
    {
        // Create subscriber node and subscriber in this thread
        m_subscriberNode = std::make_unique<qos::Node>("subscriber_node");
        m_subscriber = m_subscriberNode->subscribe<StringMessage>("chatter", 10, 
            [this](std::shared_ptr<StringMessage> msg) {
                qDebug() << "Received message:" << msg->getContent() << "in thread:" << QThread::currentThreadId();
            });

        qDebug() << "Subscriber initialized in thread:" << QThread::currentThreadId();
    }

    void cleanup()
    {
        m_subscriberNode.reset();
        qDebug() << "Subscriber cleaned up";
    }

private:
    std::unique_ptr<qos::Node> m_subscriberNode;
    qos::Subscriber* m_subscriber = nullptr;
};

class ExampleApp : public QObject
{
    Q_OBJECT

public:
    ExampleApp(QObject* parent = nullptr) : QObject(parent)
    {
        qDebug() << "Main thread:" << QThread::currentThreadId();

        // Create publisher thread
        m_publisherThread = new QThread(this);
        m_publisherWorker = new PublisherWorker();
        m_publisherWorker->moveToThread(m_publisherThread);

        // Connect publisher thread signals
        connect(m_publisherThread, &QThread::started, m_publisherWorker, &PublisherWorker::initialize);
        connect(m_publisherThread, &QThread::finished, m_publisherWorker, &PublisherWorker::cleanup);
        connect(m_publisherThread, &QThread::finished, m_publisherWorker, &QObject::deleteLater);

        // Create subscriber thread
        m_subscriberThread = new QThread(this);
        m_subscriberWorker = new SubscriberWorker();
        m_subscriberWorker->moveToThread(m_subscriberThread);

        // Connect subscriber thread signals
        connect(m_subscriberThread, &QThread::started, m_subscriberWorker, &SubscriberWorker::initialize);
        connect(m_subscriberThread, &QThread::finished, m_subscriberWorker, &SubscriberWorker::cleanup);
        connect(m_subscriberThread, &QThread::finished, m_subscriberWorker, &QObject::deleteLater);

        // Start both threads
        m_publisherThread->start();
        m_subscriberThread->start();

        qDebug() << "QOS Example Application started with multi-threading";
        qDebug() << "Master knows about topics:" << qos::Master::instance().getAllTopics();
    }

    ~ExampleApp()
    {
        // Stop threads gracefully
        if (m_publisherThread && m_publisherThread->isRunning()) {
            m_publisherThread->quit();
            m_publisherThread->wait();
        }
        
        if (m_subscriberThread && m_subscriberThread->isRunning()) {
            m_subscriberThread->quit();
            m_subscriberThread->wait();
        }
    }

private:
    QThread* m_publisherThread = nullptr;
    QThread* m_subscriberThread = nullptr;
    PublisherWorker* m_publisherWorker = nullptr;
    SubscriberWorker* m_subscriberWorker = nullptr;
};

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    qDebug() << "Starting QOS Framework Demo with Multi-Threading";
    
    // Initialize QOS system first
    qos::init();

    // Create and start the example application
    ExampleApp example;

    // Give threads some time to initialize and establish connections
    QTimer::singleShot(500, []() {
        qDebug() << "Threads should be initialized and connected now";
    });

    // Set up a timer to quit after a longer time for demo purposes
    QTimer::singleShot(10000, &app, &QCoreApplication::quit);

    return app.exec();
}

#include "main.moc"
