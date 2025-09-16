add_library(thread_pool_lib STATIC ThreadPool.cpp)
target_link_libraries(thread_pool_lib PRIVATE hazard_ptr_lib)
target_include_directories(thread_pool_lib PUBLIC ${INCLUDE_DIR})
