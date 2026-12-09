# Pendulum problem, as the library app_pendulum.
add_library(app_pendulum STATIC src/Learn/pendulum.cpp src/Learn/pendulum.h)
target_include_directories(app_pendulum PUBLIC src/Learn)
target_link_libraries(app_pendulum PUBLIC GEGELATI::GEGELATI)

# *******************************************
# **************** RENDER *******************
# *******************************************
# Pendulum::render shows the pendulum in a window, with SDL2, SDL2_image and SDL2_ttf (see lib/ReadMe.md).
option(PENDULUM_RENDER "Render the pendulum with SDL2 (see Pendulum::render)." ON)

if(PENDULUM_RENDER)
    set(LIBS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib)
    set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${LIBS_DIR}/cmake_modules/")

    if(WIN32)
        # find the SDL2-x.y.z, SDL2_image-x.y.z and SDL2_ttf-x.y.z folders in the lib directory.
        file(GLOB SDL2DIR "${LIBS_DIR}/SDL2-[\\.|0-9]*")
        set(ENV{SDL2DIR} ${SDL2DIR})
        file(GLOB SDL2IMAGEDIR "${LIBS_DIR}/SDL2_image-[\\.|0-9]*")
        set(ENV{SDL2IMAGEDIR} ${SDL2IMAGEDIR})
        file(GLOB SDL2TTFDIR "${LIBS_DIR}/SDL2_ttf-[\\.|0-9]*")
        set(ENV{SDL2TTFDIR} ${SDL2TTFDIR})
    endif()

    # No SDL2main: the main function is the one of the application.
    set(SDL2_BUILDING_LIBRARY ON)

    Find_Package(SDL2)
    if(NOT SDL2_FOUND)
        MESSAGE(FATAL_ERROR "SDL not found ! (see pendulum/lib/ReadMe.md, or set PENDULUM_RENDER to OFF)")
    endif()

    Find_Package(SDL2_image)
    if(NOT SDL2IMAGE_FOUND)
        MESSAGE(FATAL_ERROR "SDL Image not found ! (see pendulum/lib/ReadMe.md, or set PENDULUM_RENDER to OFF)")
    endif()

    Find_Package(SDL2TTF)
    if(NOT SDL2TTF_FOUND)
        MESSAGE(FATAL_ERROR "SDL2TTF not found ! (see pendulum/lib/ReadMe.md, or set PENDULUM_RENDER to OFF)")
    endif()

    if(WIN32)
        file(GLOB
            SDL2_DLL
            ${SDL2DIR}/bin/*.dll
            ${SDL2DIR}/lib/*.dll
            ${SDL2IMAGEDIR}/bin/*.dll
            ${SDL2IMAGEDIR}/lib/*.dll
            ${SDL2TTFDIR}/bin/*.dll
            ${SDL2TTFDIR}/lib/*.dll
        )
        MESSAGE(STATUS "Copy SDL DLLs into ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
        file(COPY ${SDL2_DLL} DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
    endif()

    # Font and images of the render (see dat/download_dat.sh).
    foreach(file DejaVuSans.ttf pendulum.png arrow.png)
        if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/dat/${file})
            MESSAGE(STATUS "Download ${file}")
            file(DOWNLOAD https://preesm.github.io/assets/downloads/${file} ${CMAKE_CURRENT_SOURCE_DIR}/dat/${file})
        endif()
    endforeach()

    target_sources(app_pendulum PRIVATE src/Learn/render.cpp src/Learn/render.h)
    target_include_directories(app_pendulum PRIVATE ${SDL2_INCLUDE_DIR} ${SDL2IMAGE_INCLUDE_DIR} ${SDL2TTF_INCLUDE_DIR})
    target_link_libraries(app_pendulum PRIVATE ${SDL2_LIBRARY} ${SDL2IMAGE_LIBRARY} ${SDL2TTF_LIBRARY})
    target_compile_definitions(app_pendulum PRIVATE PENDULUM_RENDER PROJECT_ROOT_PATH="${CMAKE_CURRENT_SOURCE_DIR}")
endif()
