# QOS - Qt Object System

Qt-based framework that brings ROS-like publish-subscribe functionality to Qt applications.

## Overview

QOS (Qt Object System) is a lightweight framework that provides ROS-like publish-subscribe messaging built on top of Qt's signal-slot mechanism. It allows for decoupled communication between different components of your Qt application.

## Core Concepts

### Master
- **Global singleton** that manages the entire QOS system
- Maintains registry of all nodes, publishers, and subscribers
- Handles connection establishment between publishers and subscribers
- Once connections are established, nodes communicate directly (bypassing master)

### Message
- Base class for all data types that can be published/subscribed
- Provides serialization support and metadata (timestamps, message types)
- Custom message types must inherit from `qos::Message`

### Node
- Container for publishers and subscribers
- **Not globally unique** - multiple nodes can have the same name
- Manages lifecycle of its publishers and subscribers
- Provides convenient API for creating publishers and subscribers

### Publisher
- Publishes messages to specific topics
- Uses Qt's signal mechanism internally
- Supports message queuing and different queue sizes
- Template-based API for type safety

### Subscriber
- Subscribes to specific topics to receive messages
- Supports callback-based and polling-based message handling
- Uses Qt's slot mechanism internally
- Template-based API for type safety

## Quick Start

### 1. Include the framework
```cpp
#include "src/qos.h"
```

### 2. Create a custom message type
```cpp
class StringMessage : public qos::Message
{
    Q_OBJECT
public:
    StringMessage(const QString& content = "") : m_content(content) {
        setMessageType("StringMessage");
    }
    
    QString getContent() const { return m_content; }
    void setContent(const QString& content) { m_content = content; }
    
    // Required overrides
    QVariant toVariant() const override { return m_content; }
    void fromVariant(const QVariant& data) override { m_content = data.toString(); }
    std::shared_ptr<qos::Message> clone() const override { 
        return std::make_shared<StringMessage>(m_content); 
    }
    
private:
    QString m_content;
};
```

### 3. Create nodes and communication
```cpp
// Initialize QOS
qos::init();

// Create nodes
auto publisherNode = std::make_unique<qos::Node>("publisher_node");
auto subscriberNode = std::make_unique<qos::Node>("subscriber_node");

// Create publisher
auto publisher = publisherNode->createPublisher("chatter", "StringMessage");

// Create subscriber with callback
auto subscriber = subscriberNode->createSubscriber("chatter", "StringMessage");
subscriber->setCallback<StringMessage>([](std::shared_ptr<StringMessage> msg) {
    qDebug() << "Received:" << msg->getContent();
});

// Publish messages
auto message = std::make_shared<StringMessage>("Hello World!");
publisher->publish(message);
```

## API Reference

### qos::Node
```cpp
// Create publishers
Publisher* createPublisher(const QString& topic, const QString& messageType, int queueSize = 10);
template<typename MessageType>
Publisher* advertise(const QString& topic, int queueSize = 10);

// Create subscribers
Subscriber* createSubscriber(const QString& topic, const QString& messageType, int queueSize = 10);
template<typename MessageType>
Subscriber* subscribe(const QString& topic, int queueSize = 10, 
                     const std::function<void(std::shared_ptr<MessageType>)>& callback = nullptr);
```

### qos::Publisher
```cpp
// Publishing
template<typename MessageType>
void publish(std::shared_ptr<MessageType> message);
void publish(std::shared_ptr<Message> message);

// Information
QString getTopic() const;
QString getMessageType() const;
int getNumSubscribers() const;
```

### qos::Subscriber
```cpp
// Callback-based
template<typename MessageType>
void setCallback(const std::function<void(std::shared_ptr<MessageType>)>& callback);

// Polling-based
std::shared_ptr<Message> getNextMessage();
QList<std::shared_ptr<Message>> getAllMessages();

// Information
QString getTopic() const;
QString getMessageType() const;
int getNumPublishers() const;
```

## Building

### Requirements
- Qt5 or Qt6
- CMake 3.16+
- C++17 compiler

### Build Steps
```bash
mkdir build
cd build
cmake ..
make
```

### Running the Example
```bash
./qos
```

## Features

- ✅ ROS-like publish-subscribe architecture
- ✅ Built on Qt's signal-slot mechanism
- ✅ Thread-safe communication
- ✅ Message queuing support
- ✅ Type-safe template API
- ✅ Automatic connection management
- ✅ Node lifecycle management
- ✅ Topic introspection
- ✅ Message timestamping

## Examples

See `main.cpp` for a complete working example that demonstrates:
- Creating nodes
- Publishing and subscribing to messages
- Callback-based message handling
- Periodic publishing

## License

This project is licensed under the terms specified in the LICENSE file.
