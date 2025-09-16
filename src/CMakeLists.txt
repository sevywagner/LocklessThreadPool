add_subdirectory(hazard_pointer)
add_subdirectory(thread_pool)
add_subdirectory(semaphore)

add_executable(main main.cpp)
target_link_libraries(main PRIVATE hazard_ptr_lib thread_pool_lib semaphore_lib atomic)
