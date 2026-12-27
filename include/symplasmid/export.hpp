#pragma once

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(SYMPLASMID_BUILD_SHARED)
#if defined(SYMPLASMID_EXPORTS)
#define SYMPLASMID_EXPORT __declspec(dllexport)
#else
#define SYMPLASMID_EXPORT __declspec(dllimport)
#endif
#else
#define SYMPLASMID_EXPORT
#endif
#elif defined(__GNUC__) || defined(__clang__)
#if defined(SYMPLASMID_BUILD_SHARED)
#define SYMPLASMID_EXPORT __attribute__((visibility("default")))
#else
#define SYMPLASMID_EXPORT
#endif
#else
#define SYMPLASMID_EXPORT
#endif