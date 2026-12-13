/*  Copyright (C) 2026 cpp-knowledge-base project
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the Apache License Version 2.0.
 */

#include "spsc_ring.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <thread>

using namespace cpp_knowledge_base::spsc_ring;

int main()
{
    constexpr uint64_t count = 1000;
    // On the heap, because the elements are stored inline.
    const auto ring = std::make_unique<SpscRing<uint64_t, 64>>();

    std::thread producer([&ring]() {
        for (uint64_t value = 1; value <= count; ++value) {
            while (!ring->try_push(value)) {
                std::this_thread::yield();
            }
        }
    });

    uint64_t sum = 0;
    uint64_t received = 0;
    uint64_t value = 0;
    while (received < count) {
        if (ring->try_pop(value)) {
            sum += value;
            ++received;
        } else {
            std::this_thread::yield();
        }
    }
    producer.join();

    std::cout << "Received " << received << " values, sum " << sum << '\n';

    return 0;
}
