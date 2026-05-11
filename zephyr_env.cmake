# =============================================================================
# Zephyr Environment Configuration
# Include this file BEFORE find_package(Zephyr) in each project's CMakeLists.txt
# =============================================================================

# Zephyr source location. Priority:
#   1. -DZEPHYR_BASE=/path/to/zephyr
#   2. environment ZEPHYR_BASE
#   3. $HOME/zephyrproject/zephyr
if(DEFINED ZEPHYR_BASE AND NOT "${ZEPHYR_BASE}" STREQUAL "")
	set(_ZEPHYR_BASE_DEFAULT "${ZEPHYR_BASE}")
elseif(DEFINED ENV{ZEPHYR_BASE} AND NOT "$ENV{ZEPHYR_BASE}" STREQUAL "")
	set(_ZEPHYR_BASE_DEFAULT "$ENV{ZEPHYR_BASE}")
else()
	set(_ZEPHYR_BASE_DEFAULT "$ENV{HOME}/zephyrproject/zephyr")
endif()

set(ZEPHYR_BASE "${_ZEPHYR_BASE_DEFAULT}" CACHE PATH "Zephyr base directory")

if(NOT EXISTS "${ZEPHYR_BASE}/cmake/app/boilerplate.cmake"
		AND NOT EXISTS "${ZEPHYR_BASE}/share/zephyr-package/cmake/ZephyrConfig.cmake")
	message(FATAL_ERROR
		"ZEPHYR_BASE does not look like a Zephyr tree: ${ZEPHYR_BASE}\n"
		"Pass -DZEPHYR_BASE=/path/to/zephyr or set the ZEPHYR_BASE environment variable.")
endif()

# Zephyr SDK location. Zephyr can usually auto-detect this, but setting a
# cache default makes direct CMake builds deterministic on this lab machine.
if(NOT DEFINED ZEPHYR_SDK_INSTALL_DIR OR "${ZEPHYR_SDK_INSTALL_DIR}" STREQUAL "")
	if(DEFINED ENV{ZEPHYR_SDK_INSTALL_DIR} AND NOT "$ENV{ZEPHYR_SDK_INSTALL_DIR}" STREQUAL "")
		set(_ZEPHYR_SDK_DEFAULT "$ENV{ZEPHYR_SDK_INSTALL_DIR}")
	elseif(EXISTS "$ENV{HOME}/zephyr-sdk-1.0.1")
		set(_ZEPHYR_SDK_DEFAULT "$ENV{HOME}/zephyr-sdk-1.0.1")
	else()
		file(GLOB _ZEPHYR_SDK_CANDIDATES "$ENV{HOME}/zephyr-sdk-*")
		if(_ZEPHYR_SDK_CANDIDATES)
			list(SORT _ZEPHYR_SDK_CANDIDATES COMPARE NATURAL ORDER DESCENDING)
			list(GET _ZEPHYR_SDK_CANDIDATES 0 _ZEPHYR_SDK_DEFAULT)
		endif()
	endif()

	if(DEFINED _ZEPHYR_SDK_DEFAULT AND EXISTS "${_ZEPHYR_SDK_DEFAULT}")
		set(ZEPHYR_SDK_INSTALL_DIR "${_ZEPHYR_SDK_DEFAULT}" CACHE PATH "Zephyr SDK")
	endif()
endif()

# Default board target. Priority:
#   1. -DBOARD=...
#   2. environment BOARD
#   3. nrf52dk/nrf52832
if(NOT DEFINED BOARD OR "${BOARD}" STREQUAL "")
	if(DEFINED ENV{BOARD} AND NOT "$ENV{BOARD}" STREQUAL "")
		set(_BOARD_DEFAULT "$ENV{BOARD}")
	else()
		set(_BOARD_DEFAULT "nrf52dk/nrf52832")
	endif()

	set(BOARD "${_BOARD_DEFAULT}" CACHE STRING "Target board")
endif()

message(STATUS "── Zephyr Labs ──────────────────────────")
message(STATUS "  ZEPHYR_BASE: ${ZEPHYR_BASE}")
if(DEFINED ZEPHYR_SDK_INSTALL_DIR)
	message(STATUS "  ZEPHYR_SDK:  ${ZEPHYR_SDK_INSTALL_DIR}")
endif()
message(STATUS "  BOARD:       ${BOARD}")
message(STATUS "─────────────────────────────────────────")
