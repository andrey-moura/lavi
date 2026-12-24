set(LAVI_ASIO_INCLUDE_DIR
    ${CMAKE_CURRENT_LIST_DIR}/../../../modules/asio/asio/include
)

# asio does not work with emscripten
if(NOT EMSCRIPTEN)
    if(EXISTS "${LAVI_ASIO_INCLUDE_DIR}/asio.hpp")
        set(LAVI_NET_BACKEND "asio")
    else()
        message(WARNING
            "asio was not found, so the net extension will not be available. "
            "To get it, run: git submodule update --init modules/asio"
        )
    endif()
endif()

if(LAVI_NET_BACKEND)
    include_directories(${LAVI_ASIO_INCLUDE_DIR})

    set(LAVI_NET_EXTENSION_SOURCES
        ${CMAKE_CURRENT_LIST_DIR}/../../http.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/http_class.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/net_class.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/net_extension.cpp
        ${CMAKE_CURRENT_LIST_DIR}/src/response_class.cpp
    )

    if(WIN32)
        set(LAVI_NET_LIBRARIES ws2_32)
    endif()
else()
    set(LAVI_NET_EXTENSION_SOURCES
        ${CMAKE_CURRENT_LIST_DIR}/src/net_extension_unavailable.cpp
    )
endif()
