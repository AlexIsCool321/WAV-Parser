cmake_minimum_required(VERSION 3.10)
project("wav-parser")

file(GLOB_RECURSE SOURCE CONFIGURE_DEPENDS "*.c" "*.h")

add_executable(${PROJECT_NAME} ${SOURCE})

target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_SOURCE_DIR}/Headers")

target_link_libraries(${PROJECT_NAME} PRIVATE m)

set_target_properties(${PROJECT_NAME} PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/../OUT"
)