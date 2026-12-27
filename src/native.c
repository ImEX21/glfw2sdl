/*
 * GLFW support layer on top of SDL3 -- native access functions.
 *
 * Every native handle getter is a stub.  The shim is completely SDL-backed:
 * windows, contexts, monitors and cursors live inside SDL, so there is no
 * X11/Wayland/EGL/Cocoa handle we can hand back, and SDL3 provides no
 * window-system-info escape hatch (SDL_GetWindowWMInfo was removed).
 *
 * All functions therefore validate initialization and then raise
 * GLFW_PLATFORM_UNAVAILABLE, returning NULL / 0 as appropriate.  The
 * platform typedefs below are ABI-compatible stand-ins for the real ones
 * (they are all pointers or 64-bit integers), so code that links against
 * the real glfw3native.h signatures will resolve and behave like a GLFW
 * build that lacks the requested backend.
 *
 * SPDX-License-Identifier: Zlib
 */

/*
 * Expose every native function group so the shared library exports the
 * full GLFW 3.5 native symbol set, whatever the application requests.
 * GLFW_NATIVE_INCLUDE_NONE keeps the real system headers (X11, EGL, ...)
 * out of this translation unit; the typedefs below stand in for them.
 */
#define GLFW_EXPOSE_NATIVE_WIN32
#define GLFW_EXPOSE_NATIVE_WGL
#define GLFW_EXPOSE_NATIVE_COCOA
#define GLFW_EXPOSE_NATIVE_NSGL
#define GLFW_EXPOSE_NATIVE_X11
#define GLFW_EXPOSE_NATIVE_GLX
#define GLFW_EXPOSE_NATIVE_WAYLAND
#define GLFW_EXPOSE_NATIVE_EGL
#define GLFW_EXPOSE_NATIVE_OSMESA
#define GLFW_NATIVE_INCLUDE_NONE

#include "internal.h"

/* ------------------------------------------------------------------ */
/* ABI-compatible stand-in types (see file comment).  These must be    */
/* declared before glfw3native.h so its prototypes compile (it does    */
/* not include any system headers thanks to GLFW_NATIVE_INCLUDE_NONE). */
/* ------------------------------------------------------------------ */

#include <stdint.h>

/* Win32 */
typedef void *HWND;
typedef void *HGLRC;

/* Cocoa / NSGL.  `id` is a pointer to an Objective-C object; we never
 * dereference it, and CGDirectDisplayID is a 32-bit integer. */
typedef void *id;
typedef uint32_t CGDirectDisplayID;

/* X11 (Xlib/Xrandr) */
typedef struct _XDisplay Display;
typedef unsigned long Window;
typedef unsigned long RRCrtc;
typedef unsigned long RROutput;

/* GLX */
typedef void *GLXContext;
typedef unsigned long GLXWindow;
typedef void *GLXFBConfig;

/* Wayland (opaque structs only) */
struct wl_display;
struct wl_output;
struct wl_surface;

/* EGL */
typedef void *EGLDisplay;
typedef void *EGLContext;
typedef void *EGLSurface;
typedef void *EGLConfig;

/* OSMesa */
typedef void *OSMesaContext;

#include <GLFW/glfw3native.h>

/* ------------------------------------------------------------------ */
/* helpers                                                             */
/* ------------------------------------------------------------------ */

static void nativeUnavailable(void)
{
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE,
                    "Native window-system access is not available through "
                    "the SDL-backed GLFW shim");
}

/* SDL3 exposes native window/display handles as window/display properties.
 * Return the first live window's property set for window-less getters. */
static SDL_PropertiesID firstWindowProperties(void)
{
    for (_GLFWwindow *w = _glfw.windowList; w; w = w->next)
    {
        if (w->sdlWindow)
        {
            const SDL_PropertiesID props = SDL_GetWindowProperties(w->sdlWindow);
            if (props)
                return props;
        }
    }
    return 0;
}

static void *windowPointerProperty(GLFWwindow *handle, const char *name)
{
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return NULL;
    }
    _GLFWwindow *window = (_GLFWwindow *)handle;
    if (!window || !window->sdlWindow)
    {
        _glfwInputError(GLFW_INVALID_VALUE, "Invalid window handle");
        return NULL;
    }
    const SDL_PropertiesID props = SDL_GetWindowProperties(window->sdlWindow);
    void *value = props ? SDL_GetPointerProperty(props, name, NULL) : NULL;
    if (!value)
    {
        nativeUnavailable();
        return NULL;
    }
    return value;
}

#define NATIVE_ENTER()               \
    do {                             \
        if (!_glfw.initialized)      \
        {                            \
            _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized"); \
            return NULL;             \
        }                            \
        nativeUnavailable();         \
        return NULL;                 \
    } while (0)

#define NATIVE_ENTER_ZERO()          \
    do {                             \
        if (!_glfw.initialized)      \
        {                            \
            _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized"); \
            return 0;                \
        }                            \
        nativeUnavailable();         \
        return 0;                    \
    } while (0)

#define NATIVE_ENTER_FALSE()         \
    do {                             \
        if (!_glfw.initialized)      \
        {                            \
            _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized"); \
            return GLFW_FALSE;       \
        }                            \
        nativeUnavailable();         \
        return GLFW_FALSE;           \
    } while (0)

#define NATIVE_ENTER_VOID()          \
    do {                             \
        if (!_glfw.initialized)      \
        {                            \
            _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized"); \
            return;                  \
        }                            \
        nativeUnavailable();         \
    } while (0)

/* ------------------------------------------------------------------ */
/* Win32                                                               */
/* ------------------------------------------------------------------ */

GLFWAPI const char *glfwGetWin32Adapter(GLFWmonitor *monitor)
{
    _GLFW_UNUSED(monitor);
    NATIVE_ENTER();
}

GLFWAPI const char *glfwGetWin32Monitor(GLFWmonitor *monitor)
{
    _GLFW_UNUSED(monitor);
    NATIVE_ENTER();
}

GLFWAPI HWND glfwGetWin32Window(GLFWwindow *window)
{
    return (HWND)windowPointerProperty(window,
                                       SDL_PROP_WINDOW_WIN32_HWND_POINTER);
}

/* ------------------------------------------------------------------ */
/* WGL                                                                 */
/* ------------------------------------------------------------------ */

GLFWAPI HGLRC glfwGetWGLContext(GLFWwindow *window)
{
    _GLFW_UNUSED(window);
    NATIVE_ENTER();
}

/* ------------------------------------------------------------------ */
/* Cocoa                                                               */
/* ------------------------------------------------------------------ */

GLFWAPI CGDirectDisplayID glfwGetCocoaMonitor(GLFWmonitor *monitor)
{
    _GLFW_UNUSED(monitor);
    NATIVE_ENTER_ZERO();
}

GLFWAPI id glfwGetCocoaWindow(GLFWwindow *window)
{
    return (id)windowPointerProperty(window,
                                     SDL_PROP_WINDOW_COCOA_WINDOW_POINTER);
}

GLFWAPI id glfwGetCocoaView(GLFWwindow *window)
{
    _GLFW_UNUSED(window);
    NATIVE_ENTER();
}

/* ------------------------------------------------------------------ */
/* NSGL                                                                */
/* ------------------------------------------------------------------ */

GLFWAPI id glfwGetNSGLContext(GLFWwindow *window)
{
    _GLFW_UNUSED(window);
    NATIVE_ENTER();
}

/* ------------------------------------------------------------------ */
/* X11                                                                 */
/* ------------------------------------------------------------------ */

GLFWAPI Display *glfwGetX11Display(void)
{
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return NULL;
    }
    const SDL_PropertiesID props = firstWindowProperties();
    void *display = props
        ? SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL)
        : NULL;
    if (!display)
    {
        nativeUnavailable();
        return NULL;
    }
    return (Display *)display;
}

GLFWAPI RRCrtc glfwGetX11Adapter(GLFWmonitor *monitor)
{
    _GLFW_UNUSED(monitor);
    NATIVE_ENTER_ZERO();
}

GLFWAPI RROutput glfwGetX11Monitor(GLFWmonitor *monitor)
{
    _GLFW_UNUSED(monitor);
    NATIVE_ENTER_ZERO();
}

GLFWAPI Window glfwGetX11Window(GLFWwindow *window)
{
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return 0;
    }
    _GLFWwindow *w = (_GLFWwindow *)window;
    if (!w || !w->sdlWindow)
    {
        _glfwInputError(GLFW_INVALID_VALUE, "Invalid window handle");
        return 0;
    }
    const SDL_PropertiesID props = SDL_GetWindowProperties(w->sdlWindow);
    const Sint64 xid = props
        ? SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0)
        : 0;
    if (!xid)
    {
        nativeUnavailable();
        return 0;
    }
    return (Window)xid;
}

/* Primary-selection access has no parallel in SDL; raise the platform
 * error like the other stubs.  The string is ignored. */
GLFWAPI void glfwSetX11SelectionString(const char *string)
{
    _GLFW_UNUSED(string);
    NATIVE_ENTER_VOID();
}

GLFWAPI const char *glfwGetX11SelectionString(void)
{
    NATIVE_ENTER();
}

/* ------------------------------------------------------------------ */
/* GLX                                                                 */
/* ------------------------------------------------------------------ */

GLFWAPI GLXContext glfwGetGLXContext(GLFWwindow *window)
{
    _GLFW_UNUSED(window);
    NATIVE_ENTER();
}

GLFWAPI GLXWindow glfwGetGLXWindow(GLFWwindow *window)
{
    _GLFW_UNUSED(window);
    NATIVE_ENTER_ZERO();
}

GLFWAPI int glfwGetGLXFBConfig(GLFWwindow *window, GLXFBConfig *config)
{
    _GLFW_UNUSED(window);
    _GLFW_UNUSED(config);
    NATIVE_ENTER_FALSE();
}

/* ------------------------------------------------------------------ */
/* Wayland                                                             */
/* ------------------------------------------------------------------ */

GLFWAPI struct wl_display *glfwGetWaylandDisplay(void)
{
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return NULL;
    }
    void *display = SDL_GetPointerProperty(
        SDL_GetGlobalProperties(),
        SDL_PROP_GLOBAL_VIDEO_WAYLAND_WL_DISPLAY_POINTER, NULL);
    const SDL_PropertiesID props = display ? 0 : firstWindowProperties();
    if (!display && props)
        display = SDL_GetPointerProperty(props,
                                         SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER,
                                         NULL);
    if (!display)
    {
        nativeUnavailable();
        return NULL;
    }
    return (struct wl_display *)display;
}

GLFWAPI struct wl_output *glfwGetWaylandMonitor(GLFWmonitor *monitor)
{
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return NULL;
    }
    _GLFWmonitor *m = (_GLFWmonitor *)monitor;
    if (!m)
    {
        _glfwInputError(GLFW_INVALID_VALUE, "Invalid monitor handle");
        return NULL;
    }
    const SDL_PropertiesID props = SDL_GetDisplayProperties(m->displayID);
    void *output = props
        ? SDL_GetPointerProperty(props,
                                 SDL_PROP_DISPLAY_WAYLAND_WL_OUTPUT_POINTER,
                                 NULL)
        : NULL;
    if (!output)
    {
        nativeUnavailable();
        return NULL;
    }
    return (struct wl_output *)output;
}

GLFWAPI struct wl_surface *glfwGetWaylandWindow(GLFWwindow *window)
{
    return (struct wl_surface *)windowPointerProperty(
        window, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER);
}

/* ------------------------------------------------------------------ */
/* EGL                                                                 */
/* ------------------------------------------------------------------ */

GLFWAPI EGLDisplay glfwGetEGLDisplay(void)
{
    NATIVE_ENTER();
}

GLFWAPI EGLContext glfwGetEGLContext(GLFWwindow *window)
{
    _GLFW_UNUSED(window);
    NATIVE_ENTER();
}

GLFWAPI EGLSurface glfwGetEGLSurface(GLFWwindow *window)
{
    _GLFW_UNUSED(window);
    NATIVE_ENTER();
}

GLFWAPI int glfwGetEGLConfig(GLFWwindow *window, EGLConfig *config)
{
    _GLFW_UNUSED(window);
    _GLFW_UNUSED(config);
    NATIVE_ENTER_FALSE();
}

/* ------------------------------------------------------------------ */
/* OSMesa                                                              */
/* ------------------------------------------------------------------ */

GLFWAPI int glfwGetOSMesaColorBuffer(GLFWwindow *window, int *width,
                                     int *height, int *format, void **buffer)
{
    _GLFW_UNUSED(window);
    _GLFW_UNUSED(width);
    _GLFW_UNUSED(height);
    _GLFW_UNUSED(format);
    _GLFW_UNUSED(buffer);
    NATIVE_ENTER_FALSE();
}

GLFWAPI int glfwGetOSMesaDepthBuffer(GLFWwindow *window, int *width,
                                     int *height, int *bytesPerValue,
                                     void **buffer)
{
    _GLFW_UNUSED(window);
    _GLFW_UNUSED(width);
    _GLFW_UNUSED(height);
    _GLFW_UNUSED(bytesPerValue);
    _GLFW_UNUSED(buffer);
    NATIVE_ENTER_FALSE();
}

GLFWAPI OSMesaContext glfwGetOSMesaContext(GLFWwindow *window)
{
    _GLFW_UNUSED(window);
    NATIVE_ENTER();
}