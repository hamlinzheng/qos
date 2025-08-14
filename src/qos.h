#ifndef QOS_H
#define QOS_H

#include <QMetaType>

/**
 * @file qos.h
 * @brief Main header file for the QOS (Qt Object System) framework
 * 
 * This file provides a convenient way to include all QOS components.
 * The QOS framework provides ROS-like publish-subscribe functionality
 * built on top of Qt's signal-slot mechanism.
 * 
 * Core concepts:
 * - Master: Global singleton that manages all publishers and subscribers
 * - Node: Container for publishers and subscribers (not globally unique)
 * - Publisher: Publishes messages to topics
 * - Subscriber: Subscribes to topics and receives messages
 * - Message: Base class for all publishable data
 */

// Core components
#include "message.h"
#include "master.h"
#include "node.h"
#include "publisher.h"
#include "subscriber.h"

// Note: node.h already includes node_impl.hpp for template implementations

namespace qos {

/**
 * @brief Initialize the QOS system
 * 
 * This function should be called once at the start of your application
 * to ensure proper initialization of the QOS framework.
 */
inline void init()
{
    // Register meta types for Qt's signal-slot system
    qRegisterMetaType<std::shared_ptr<qos::Message>>("std::shared_ptr<qos::Message>");
    
    // Initialize the master instance
    Master::instance();
}

/**
 * @brief Shutdown the QOS system
 * 
 * This function performs cleanup of the QOS system.
 * All nodes, publishers, and subscribers should be properly
 * shut down before calling this function.
 */
inline void shutdown()
{
    // The Master singleton will clean up automatically
    // when the application exits
}

/**
 * @brief Get information about the current QOS system state
 */
inline void printSystemInfo()
{
    Master& master = Master::instance();
    
    qDebug() << "=== QOS System Information ===";
    qDebug() << "Registered nodes:" << master.getNodeNames();
    qDebug() << "Active topics:" << master.getAllTopics();
    qDebug() << "Published topics:" << master.getTopicsForPublishers();
    qDebug() << "Subscribed topics:" << master.getTopicsForSubscribers();
    qDebug() << "==============================";
}

} // namespace qos

#endif // QOS_H
