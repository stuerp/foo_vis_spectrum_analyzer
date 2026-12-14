
/** $VER: TestRingBuffer.cpp (2026.12.14) P. Stuer **/

#include "pch.h"

#include "Visuals/Spectrum/RingBuffer.h"

#include <iostream>

int main()
{
    ring_buffer_t<int> buffer(4);

    // Fill the buffer.
    buffer.push_back(10);
    buffer.push_back(20);
    buffer.push_back(30);
    buffer.push_back(40);

    std::cout << "Capacity: " << buffer.capacity() << '\n';

    // Automatically grows from 4 to 8.
    buffer.push_back(50);

    std::cout << "Capacity after growth: " << buffer.capacity() << '\n';

    // Forward iteration, head to tail.
    std::cout << "Forward: ";

    for (const auto & value : buffer)
        std::cout << value << ' ';

    std::cout << '\n';

    // Reverse iteration, tail to head.
    std::cout << "Backward: ";

    for (auto it = buffer.rbegin(); it != buffer.rend(); ++it)
        std::cout << *it << ' ';

    std::cout << '\n';

    // Remove two elements from the head.
    buffer.pop_front();
    buffer.pop_front();

    // Add more elements, exercising wraparound.
    buffer.push_back(60);
    buffer.push_back(70);

    std::cout << "After wraparound: ";

    for (const auto & value : buffer)
        std::cout << value << ' ';

    std::cout << '\n';

    // Shrink to exactly the number of stored elements.
    buffer.shrink();

    std::cout << "Capacity after shrinking: " << buffer.capacity() << '\n';

    // Explicitly resize capacity.
    buffer.resize(16);

    std::cout << "Capacity after resize: " << buffer.capacity() << '\n';

    return 0;
}
