/*  Copyright (C) 2026 cpp-knowledge-base project
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the Apache License Version 2.0.
 */

#include "csr_matrix.h"

#include <array>
#include <cstddef>
#include <iostream>
#include <string_view>

using namespace cpp_knowledge_base::csr_matrix;

int main()
{
    // A directed graph as an adjacency matrix: row is the source city, column is the destination,
    // value is the distance in km.
    constexpr std::array<std::string_view, 4> cities = { "Berlin", "Prague", "Warsaw", "Vienna" };

    CsrMatrix<int> roads;
    const auto error = roads.build(cities.size(), cities.size(),
        {
            { .row = 0, .column = 2, .value = 575 },
            { .row = 0, .column = 1, .value = 350 },
            { .row = 0, .column = 3, .value = 680 },
            { .row = 1, .column = 0, .value = 350 },
            { .row = 2, .column = 0, .value = 575 },
    });
    if (error) {
        std::cout << "build failed: " << error.message() << '\n';
        return 1;
    }

    // Vienna has no outgoing roads, so its row is empty.
    for (size_t from = 0; from < roads.row_count(); ++from) {
        const auto row = roads.row(from);
        std::cout << cities[from] << ':';
        for (size_t i = 0; i < row.size(); ++i) {
            std::cout << ' ' << cities[row.columns[i]] << " (" << row.values[i] << " km)";
        }
        std::cout << '\n';
    }

    // Two entries in the same cell are rejected, and the matrix keeps its contents.
    const auto duplicate = roads.build(cities.size(), cities.size(),
        {
            { .row = 1, .column = 0, .value = 350 },
            { .row = 1, .column = 0, .value = 351 },
    });
    std::cout << "duplicate cell: " << duplicate.message() << ", " << roads.value_count()
              << " roads kept\n";

    return 0;
}
