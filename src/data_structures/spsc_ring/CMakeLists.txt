add_executable(spsc_ring spsc_ring.cpp)

target_link_libraries(spsc_ring PRIVATE project_options)
target_link_libraries(spsc_ring PRIVATE project_features)
