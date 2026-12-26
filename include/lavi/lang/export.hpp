#pragma once

// Marks what the lavi executable exposes to the extensions. The rest is hidden,
// on Linux and on Windows, so a symbol which is missing here is found by the
// specs on both systems.
//
// On Windows, LAVI_EXPORT is defined when Lavi is built and LAVI_IMPORT when an
// extension is built. The programs which embed Lavi are linked to the static
// library, so they need none of them.
#ifdef _WIN32
    #if defined(LAVI_EXPORT)
        #define LAVI_EXPORT_SYMBOL __declspec(dllexport)
    #elif defined(LAVI_IMPORT)
        #define LAVI_EXPORT_SYMBOL __declspec(dllimport)
    #else
        #define LAVI_EXPORT_SYMBOL
    #endif
#else
    #define LAVI_EXPORT_SYMBOL __attribute__((visibility("default")))
#endif
