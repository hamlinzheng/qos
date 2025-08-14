#ifndef NODE_IMPL_HPP
#define NODE_IMPL_HPP

#include "node.h"
#include "subscriber.h"
#include "message.h"

namespace qos {

// Template implementation
template<typename MessageType>
Publisher* Node::advertise(const QString& topic, int queueSize)
{
    static_assert(std::is_base_of_v<Message, MessageType>, 
                  "MessageType must inherit from qos::Message");
    
    MessageType dummy;
    return createPublisher(topic, dummy.getMessageType(), queueSize);
}

template<typename MessageType>
Subscriber* Node::subscribe(const QString& topic, int queueSize,
                           const std::function<void(std::shared_ptr<MessageType>)>& callback)
{
    static_assert(std::is_base_of_v<Message, MessageType>, 
                  "MessageType must inherit from qos::Message");
    
    MessageType dummy;
    Subscriber* subscriber = createSubscriber(topic, dummy.getMessageType(), queueSize);
    
    if (callback && subscriber) {
        // Set the callback directly on the subscriber
        subscriber->setCallback<MessageType>(callback);
    }
    
    return subscriber;
}

} // namespace qos

#endif // NODE_IMPL_HPP
