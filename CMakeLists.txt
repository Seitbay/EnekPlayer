cmake_minimum_required(VERSION 3.10)

# --- C++ стандарт ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Пути к библиотекам ---
set(SDL2_ROOT         "${CMAKE_SOURCE_DIR}/lib/SDL2/x86_64-w64-mingw32")
set(FFMPEG_ROOT       "${CMAKE_SOURCE_DIR}/lib/ffmpeg_dev")

project(MediaPlayer)


add_executable(MediaPlayer src/main.cpp)

target_compile_definitions(MediaPlayer PRIVATE SDL_MAIN_HANDLED)

# --- Исходники проекта ---
target_sources(MediaPlayer PRIVATE
    src/AudioPlayer.cpp

    src/core/Demuxer.cpp
    src/core/AudioDecoder.cpp
    src/core/AudioResampler.cpp
    src/core/AudioOutput.cpp

    src/Player/Player.cpp
)

# --- Подключение библиотек ---
target_include_directories(MediaPlayer PRIVATE
    src
    src/core
    src/Player
    ${SDL2_ROOT}/include/SDL2
    ${FFMPEG_ROOT}/include
)

target_link_directories(MediaPlayer PRIVATE
    ${FFMPEG_ROOT}/lib
    ${SDL2_ROOT}/lib
)

target_link_libraries(MediaPlayer PRIVATE
    avcodec
    avformat
    avutil
    swscale
    swresample
    SDL2
)

if (WIN32)

    if (CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(STATUS "Configuring for Windows x64")

        set(SDL2_BIN_DIR   "${CMAKE_SOURCE_DIR}/lib/SDL2/x86_64-w64-mingw32/bin")
        set(FFMPEG_BIN_DIR "${CMAKE_SOURCE_DIR}/lib/ffmpeg_dev/bin")
    else()
        message(STATUS "Configuring for Windows x86")

        set(SDL2_BIN_DIR   "${CMAKE_SOURCE_DIR}/lib/SDL2/x86-w64-mingw32/bin")
        set(FFMPEG_BIN_DIR "${CMAKE_SOURCE_DIR}/lib/ffmpeg_dev/bin")
    endif()

    add_custom_command(TARGET MediaPlayer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${SDL2_BIN_DIR}
            $<TARGET_FILE_DIR:MediaPlayer>
    )

    add_custom_command(TARGET MediaPlayer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${FFMPEG_BIN_DIR}
            $<TARGET_FILE_DIR:MediaPlayer>
    )

endif()
