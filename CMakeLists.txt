# Parrot FM: A synth, sampler and drum machine for the ColecoVision.
#
#   cmake -B build -G Ninja -DPICO_SDK_PATH=$HOME/pico-sdk
#   ninja -C build                     -> build/PARROTFM.CVP
#
# and copy the .CVP into the card's /PLUGINS folder (docs/getting-started.md).
# Made by tools/new-plugin.py.
cmake_minimum_required(VERSION 3.13)
include(cmake/parrotcart.cmake)
project(parrotfm C CXX ASM)
parrotcart_init()

# The same source makes the same file, whenever and wherever it's built (your
# Mac today, GitHub's release build tomorrow): __DATE__ and __TIME__ come from
# SOURCE_DATE_EPOCH, fixed here (2026-12-05).
set(BUILD_EPOCH 1796428800)
set(CMAKE_C_COMPILER_LAUNCHER ${CMAKE_COMMAND} -E env SOURCE_DATE_EPOCH=${BUILD_EPOCH})
set(CMAKE_CXX_COMPILER_LAUNCHER ${CMAKE_COMMAND} -E env SOURCE_DATE_EPOCH=${BUILD_EPOCH})

add_executable(parrotfm src/main.c src/app.c src/sq.c src/song.c src/dac.c src/fm6.c src/card.c src/rec.c)
# the sound is made for speed, and its floats needn't be exact
set_source_files_properties(src/sq.c src/dac.c src/fm6.c PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math;-fno-data-sections")
set_source_files_properties(src/song.c PROPERTIES COMPILE_OPTIONS "-Os;-ffast-math;-fno-data-sections")
# the rest is for size (the plugin runs from RAM, all of it): app.c's few functions that run every list say so (HOT)
set_source_files_properties(src/app.c PROPERTIES COMPILE_OPTIONS "-Os;-ffast-math;-fno-data-sections")
set_source_files_properties(src/rec.c src/card.c src/main.c PROPERTIES COMPILE_OPTIONS "-Os")

# the console's program: samples at an even rate, and the screen between them
set(SYNTHK ${CMAKE_CURRENT_BINARY_DIR}/synthkernel)
file(MAKE_DIRECTORY ${SYNTHK})
add_custom_command(
    OUTPUT ${SYNTHK}/synthkernel.h
    COMMAND sjasmplus --nologo ${CMAKE_CURRENT_SOURCE_DIR}/src/kernel/synthkernel.asm
    COMMAND python3 ${PARROTCART_SDK}/sdplayer/bin2c.py ${SYNTHK}/synthkernel.bin synthkernel_bin ${SYNTHK}/synthkernel.h
    WORKING_DIRECTORY ${SYNTHK}
    DEPENDS src/kernel/synthkernel.asm)
target_sources(parrotfm PRIVATE ${SYNTHK}/synthkernel.h)
target_include_directories(parrotfm PRIVATE ${SYNTHK})
parrotcart_frames(parrotfm CONTROLLER2)   # a whole picture every TV frame: the frame kernel,
                                  # reading the console's controller 2 too (cvf_input2)

# The features (docs/features.md). Each one links its code, sets up the
# USB port with only what it needs, and puts its flag in the .CVP's USES:
#   PADS KEYBOARD MOUSE MIDI_IN   the USB port as a host, through a powered hub
#   MIDI_OUT                      the USB port as a MIDI device, on a computer
#   PSRAM                         the 8 MB PSRAM
#   CARD                          the card: files and saves (a plugin with
#                                 OPENS needs it to read its file)
# To add one later, add its word here and its code to src/main.c.
cvcart_features(parrotfm PADS MIDI_IN MIDI_OUT PSRAM CARD)
# MIDI_OUT is for MIDI from a computer: Parrot FM sends none back, so its
# queue is small. The pad messages print no floats or long longs.
target_compile_definitions(parrotfm PRIVATE CVUSB_MIDI_OUT_QUEUE=64
    PICO_PRINTF_SUPPORT_FLOAT=0 PICO_PRINTF_SUPPORT_EXPONENTIAL=0 PICO_PRINTF_SUPPORT_LONG_LONG=0)

# The plugin (docs/plugin-rules.md): the ID is yours for good; the version
# is the release's tag without its v.
cvcart_plugin(parrotfm ID parrotcart.parrotfm NAME "Parrot FM" VERSION 0.2.1 BY "Parrot Cart"
              HOME /PARROTFM OPENS .syx .pfm USES standalone
              ICON src/icon.txt README README.md FILE PARROTFM.CVP)
# On a computer the MIDI port is "Parrot Cart MIDI", as the SCUMM plugin's is (cvcart_plugin names it after the plugin)
get_target_property(defs parrotfm COMPILE_DEFINITIONS)
list(FILTER defs EXCLUDE REGEX "^CVUSB_DEVICE_NAME=")
list(APPEND defs "CVUSB_DEVICE_NAME=\"Parrot Cart MIDI\"")
set_property(TARGET parrotfm PROPERTY COMPILE_DEFINITIONS "${defs}")
