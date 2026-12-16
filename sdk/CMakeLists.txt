# Game Boy / Color (gnuboy) as emulator-SDK cores: gb.core and gbc.core (the
# same emulator; each console's save files keep their names: _gb.sav,
# _gbc.sav), which run on any firmware with the SDK (esp-cpp/emu-sdk). The
# port's own glue (../port, written for the firmwares' BoxEmu) builds
# unchanged on emu-sdk's compat layer (COMPAT).
#
#   cmake -S sdk -B build-sdk -G Ninja -DEMU_SDK_DIR=<emu-sdk> \
#         -DCMAKE_TOOLCHAIN_FILE=<emu-sdk>/cmake/toolchain-<chip>.cmake
#   cmake --build build-sdk        # -> build-sdk/gb.core, build-sdk/gbc.core
cmake_minimum_required(VERSION 3.20)
project(gbc-core C CXX ASM)

if(NOT EMU_SDK_DIR)
  message(FATAL_ERROR "-DEMU_SDK_DIR=<the emu-sdk checkout>")
endif()
include("${EMU_SDK_DIR}/cmake/emu_core.cmake")

set(G "${CMAKE_CURRENT_LIST_DIR}/..")
file(GLOB core_sources "${G}/gnuboy/src/*.c")
file(GLOB port_sources "${G}/port/*.cpp")
execute_process(COMMAND git describe --always --dirty --tags WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
                OUTPUT_VARIABLE version OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)

foreach(console gb gbc)
  emu_sdk_add_core(${console}
    VERSION "${version}"
    COMPAT
    SOURCES ${core_sources} ${port_sources} "${CMAKE_CURRENT_LIST_DIR}/gbc_core.cpp"
    INCLUDE_DIRS "${G}/port/include" "${G}/gnuboy/include"
    # (as the firmwares build it)
    DEFINITIONS "GBC_CORE_VERSION=\"${version}\"" "GBC_CORE_NAME=\"${console}\"" GNUBOY_NO_MINIZIP
                GNUBOY_NO_SCREENSHOT IS_LITTLE_ENDIAN
    OPTIONS -O2 -Wno-misleading-indentation -Wno-implicit-fallthrough -Wno-unused-function -Wno-unused-variable
            $<$<COMPILE_LANGUAGE:C>:-Wno-discarded-qualifiers>
            # the interpreter's opcode dispatch as jump tables (the Tab5's
            # firmware build measured 12% less CPU per frame)
            -fjump-tables -ftree-switch-conversion)
endforeach()
