function(symplasmid_link_webview2 TARGET_NAME WEBVIEW2_VERSION)
    if(NOT WIN32)
        return()
    endif()

    include(FetchContent)
    if(NOT MSWEBVIEW2_ROOT)
        cmake_policy(SET CMP0135 NEW)

        set(_need_fetch FALSE)
        if(NOT DEFINED MSWEBVIEW2_FETCHED_VERSION OR
           NOT MSWEBVIEW2_FETCHED_VERSION STREQUAL WEBVIEW2_VERSION)
            set(_need_fetch TRUE)
        endif()

        if(_need_fetch)
            FetchContent_Declare(
                microsoft_web_webview2
                URL "https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/${WEBVIEW2_VERSION}"
            )
            FetchContent_MakeAvailable(microsoft_web_webview2)

            set(MSWEBVIEW2_ROOT "${microsoft_web_webview2_SOURCE_DIR}" CACHE INTERNAL "")
            set(MSWEBVIEW2_FETCHED_VERSION "${WEBVIEW2_VERSION}" CACHE INTERNAL "")
            message(STATUS "Fetched WebView2 ${WEBVIEW2_VERSION} -> ${MSWEBVIEW2_ROOT}")
        endif()
    endif()

    target_include_directories(${TARGET_NAME} PRIVATE
        "${MSWEBVIEW2_ROOT}/build/native/include"
    )

    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(WEBVIEW2_ARCH "x64")
    else()
        set(WEBVIEW2_ARCH "x86")
    endif()

    target_link_libraries(${TARGET_NAME} PRIVATE
        "${MSWEBVIEW2_ROOT}/build/native/${WEBVIEW2_ARCH}/WebView2LoaderStatic.lib"
        shlwapi
        version
    )

    if(NOT TARGET WIL::WIL)
        FetchContent_Declare(
            wil
            GIT_REPOSITORY https://github.com/microsoft/wil
            GIT_TAG v1.0.260126.7
            GIT_SHALLOW TRUE
        )
        set(WIL_BUILD_TESTS FALSE CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(wil)
    endif()

    target_link_libraries(${TARGET_NAME} PRIVATE WIL::WIL)
endfunction()