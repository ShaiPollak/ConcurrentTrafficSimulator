#include <iostream>
#include <random>
#include "TrafficLight.h"

/* Implementation of class "MessageQueue" */


template <typename T>
T MessageQueue<T>::receive()
{
    // TODO: FP.5a : The method receive should use std::unique_lock<std::mutex> and _condition.wait() 
    // to wait for and receive new messages and pull them from the queue using move semantics. 
    // The received object should then be returned by the receive function. 
    std::unique_lock<std::mutex> lock(_mutex);
    _condition.wait(lock, [this] { return !_queue.empty(); });

    T msg = std::move(_queue.back());
    _queue.pop_back();
    
    return msg;


}

template <typename T>
void MessageQueue<T>::send(T &&msg)
{
    // TODO: FP.4a : The method send should use the mechanisms std::lock_guard<std::mutex> 
    // as well as _condition.notify_one() to add a new message to the queue and afterwards send a notification.
    std::lock_guard<std::mutex> lock(_mutex);
    _queue.push_back(std::move(msg));
    _condition.notify_one();
}


 
TrafficLight::TrafficLight()
{
    _currentPhase = TrafficLightPhase::RED;
}

void TrafficLight::waitForGreen()
{
    // TODO:FP.5b : add the implementation of the method waitForGreen, in which an infinite while-loop 
    // runs and repeatedly calls the receive function on the message queue. 
    // Once it receives TrafficLightPhase::green, the method returns.
    while(true){
        if (_messageQueue.receive() == TrafficLightPhase::GREEN) return;
    }

    
}

void TrafficLight::setCurrentPhase(TrafficLightPhase phase)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _currentPhase = phase;
}

TrafficLightPhase TrafficLight::getCurrentPhase()
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _currentPhase;
}

void TrafficLight::simulate()
{
    // TODO: FP.2b : Finally, the private method „cycleThroughPhases“ should be started in a thread when the public method „simulate“ is called. To do this, use the thread queue in the base class.
    threads.emplace_back(&TrafficLight::cycleThroughPhases, this); 
}

void TrafficLight::toggleBetweenPhases()
{
    if (getCurrentPhase() == TrafficLightPhase::GREEN) setCurrentPhase(TrafficLightPhase::RED);
    else setCurrentPhase(TrafficLightPhase::GREEN); 
}

// virtual function which is executed in a thread
void TrafficLight::cycleThroughPhases()
{
    // TODO: FP.2a : Implement the function with an infinite loop that measures the time between two loop cycles 
    // and toggles the current phase of the traffic light between red and green and sends an update method 
    // to the message queue using move semantics. The cycle duration should be a random value between 4 and 6 seconds. 
    // Also, the while-loop should use std::this_thread::sleep_for to wait 1ms between two cycles.

    // Create uniform dist. 
    auto lastUpdate = std::chrono::system_clock::now();
    std::default_random_engine gen(std::random_device{}());
    std::uniform_int_distribution<int> dist(4000, 6000); 
    long cycleDuration = dist(gen);

    while(true){
        // How much time has passed?
        long timeSinceLastUpdate = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now() - lastUpdate).count();

        // When time past, toggle the TrafficLight and add to the que!
        if (timeSinceLastUpdate >= cycleDuration){
            toggleBetweenPhases();
            _messageQueue.send(std::move(getCurrentPhase()));
            lastUpdate = std::chrono::system_clock::now();
            cycleDuration = dist(gen);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        
    }

}

