add_library(hazard_ptr_lib STATIC HazardPointer.cpp)
target_include_directories(hazard_ptr_lib PUBLIC ${INCLUDE_DIR})
