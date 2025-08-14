#include "qos_core.h"
#include <QCoreApplication>
#include <QThread>

namespace qos {

// 静态成员初始化
bool NodeHandle::isRunning_ = true;
Node* Node::instance_ = nullptr;
QMutex Node::instanceMutex_;

// Publisher实现
Publisher::Publisher(const QString& topic, int queueSize, QObject* parent)
    : QObject(parent), topic_(topic), queueSize_(queueSize) {
}

Publisher::~Publisher() {
}

// SubscriberBase实现
void SubscriberBase::onMessageReceived(const QString& topic, const QVariant& message, const QString& messageType) {
    if (topic == topic_ && messageType == messageType_) {
        handleMessage(message);
    }
}

// NodeHandle实现
NodeHandle::NodeHandle(QObject* parent) 
    : QObject(parent), spinTimer_(new QTimer(this)) {
    connect(spinTimer_, &QTimer::timeout, this, &NodeHandle::spinOnce);
}

NodeHandle::~NodeHandle() {
}

void NodeHandle::onMessagePublished(const QString& topic, const QVariant& message, const QString& messageType) {
    emit messageReceived(topic, message, messageType);
}

void NodeHandle::spinOnce() {
    QCoreApplication::processEvents();
}

void NodeHandle::spin() {
    spinTimer_->start(1); // 1ms间隔
    while (ok()) {
        QCoreApplication::processEvents();
        QThread::msleep(1);
    }
    spinTimer_->stop();
}

// Node实现
Node& Node::instance() {
    QMutexLocker locker(&instanceMutex_);
    if (!instance_) {
        instance_ = new Node();
    }
    return *instance_;
}

void Node::init(int argc, char** argv, const QString& nodeName) {
    Q_UNUSED(argc)
    Q_UNUSED(argv)
    
    if (!initialized_) {
        nodeName_ = nodeName;
        nodeHandle_ = new NodeHandle();
        initialized_ = true;
        QOS_INFO("Node initialized: " << nodeName);
    }
}

// Rate实现
Rate::Rate(double frequency, QObject* parent) 
    : QObject(parent), timer_(new QTimer(this)) {
    intervalMs_ = static_cast<int>(1000.0 / frequency);
    timer_->setSingleShot(true);
}

void Rate::sleep() {
    timer_->start(intervalMs_);
    while (timer_->isActive()) {
        QCoreApplication::processEvents();
        QThread::msleep(1);
    }
}

} // namespace qos
