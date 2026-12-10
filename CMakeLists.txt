cmake_minimum_required(VERSION 3.16)

project(gegelati-apps LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type." FORCE)
endif()

# Executable in <build>/Release (or Debug), next to the gegelati shared library so that it is found at runtime on Windows.
# Visual Studio adds the configuration folder itself.
if(CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
else()
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE})
endif()

if(MSVC)
	add_compile_definitions(_CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
endif()

# *******************************************
# *********** GEGELATI LIBRARY **************
# *******************************************
# In order: the local source tree given with -DGEGELATI_SOURCE_DIR=<path>, built with the applications,
# then the installed library, then the sources fetched from github and built with the applications.
set(GEGELATI_SOURCE_DIR "" CACHE PATH "Local gegelati source tree, built with the applications (the installed library is used if empty).")
set(GEGELATI_GIT_TAG "EvolvedGegelati" CACHE STRING "Branch or tag of gegelati fetched from github when it is not installed.")

set(BUILD_TESTING OFF)
set(SKIP_DOXYGEN_BUILD ON)
set(CODE_GEN OFF)

if(GEGELATI_SOURCE_DIR)
	message(STATUS "GEGELATI: built from ${GEGELATI_SOURCE_DIR}.")
	add_subdirectory(${GEGELATI_SOURCE_DIR} ${CMAKE_BINARY_DIR}/gegelati EXCLUDE_FROM_ALL)
else()
	find_package(GEGELATI QUIET)
	if(GEGELATI_FOUND)
		message(STATUS "GEGELATI: installed library found in ${GEGELATI_DIR}.")
	else()
		message(STATUS "GEGELATI: not installed, fetched from github (${GEGELATI_GIT_TAG}).")
		include(FetchContent)
		FetchContent_Declare(gegelati
			GIT_REPOSITORY https://github.com/gegelati/gegelati.git
			GIT_TAG ${GEGELATI_GIT_TAG}
			GIT_SHALLOW TRUE
		)
		FetchContent_MakeAvailable(gegelati)
	endif()
endif()

# *******************************************
# ************** Executable  ****************
# *******************************************
find_package(Threads REQUIRED)

add_executable(gegelati src/main.cpp)
target_link_libraries(gegelati PRIVATE GEGELATI::GEGELATI Threads::Threads)

# On Windows, the installed gegelati library is copied next to the executable, so that it is found at runtime.
if(WIN32 AND GEGELATI_FOUND)
	add_custom_command(TARGET gegelati POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:GEGELATI::GEGELATI> $<TARGET_FILE_DIR:gegelati>)
endif()

# *******************************************
# ************** Applications ***************
# *******************************************
# Each folder builds its problem as a library app_<folder>, linked to the executable when enabled.
# Only pendulum is enabled by default, APP_ALL enables all of them.
option(APP_ALL "Build all the applications." OFF)
option(APP_PENDULUM "Build the pendulum application." ON)
option(APP_STICKGAME "Build the stickgame application." OFF)
option(APP_MNIST "Build the mnist application." OFF)
option(APP_TIC_TAC_TOE "Build the tic-tac-toe application." OFF)
option(APP_GRIDWORLD "Build the gridworld application." OFF)
option(APP_MOUNTAIN_CAR "Build the mountain car application." OFF)
option(APP_LUNAR_LANDER "Build the lunar lander application (requires Box2D 2.4, see lunar-lander/install_box2d.sh)." OFF)
option(APP_ARCADE_LEARNING_ENVIRONMENT "Build the atari games application (requires the ALE library)." OFF)

foreach(app pendulum stickgame mnist tic-tac-toe gridworld mountain-car lunar-lander arcade-learning-environment)
	string(MAKE_C_IDENTIFIER ${app} appId)
	string(TOUPPER ${appId} APP)
	if(APP_ALL OR APP_${APP})
		message(STATUS "Application ${app}: enabled.")
		add_subdirectory(${app})
		target_link_libraries(gegelati PRIVATE app_${appId})
	endif()
endforeach()
