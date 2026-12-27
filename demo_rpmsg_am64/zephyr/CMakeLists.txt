cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(demo_rpmsg_am64)

target_include_directories(app PRIVATE
	${LIBMETAL_INCLUDE_DIR}
	${OPENAMP_INCLUDE_DIR}
	${PLATFORM_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/../../coreM7/src/openamp
)
target_sources(app PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/../../coreM7/src/openamp/lib_rpmsg.cpp
	src/lib_irq_throttler.cpp
	src/lib_tisci.cpp
	src/log_backend_trace.c
	src/main.cpp
)
