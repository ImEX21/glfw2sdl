/*
 * GLFW support layer on top of SDL3 -- OpenGL contexts and function loading.
 *
 * SPDX-License-Identifier: Zlib
 */

#include "internal.h"

/* Create the GL context for a window (window->clientAPI != GLFW_NO_API).
 * Returns true on success.  A newly created context, like GLFW, is not
 * automatically made current. */
bool _glfwCreateContext(_GLFWwindow *window, _GLFWwindow *share)
{
    if (window->clientAPI == GLFW_NO_API)
        return true;

    if (!window->sdlWindow)
        return false;

    SDL_Window *previousWindow = SDL_GL_GetCurrentWindow();
    SDL_GLContext previousContext = SDL_GL_GetCurrentContext();
    bool shareMadeCurrent = false;

    if (share && share->context)
    {
        /* SDL shares the new context with the *current* one, so make the
         * share window's context current first. */
        if (!SDL_GL_MakeCurrent(share->sdlWindow, share->context))
        {
            _glfwInputError(GLFW_PLATFORM_ERROR,
                            "SDL_GL_MakeCurrent failed: %s", SDL_GetError());
            return false;
        }
        shareMadeCurrent = true;

        if (!SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1))
        {
            _glfwInputError(GLFW_PLATFORM_ERROR,
                            "SDL_GL_SetAttribute failed: %s", SDL_GetError());
            if (previousContext && previousWindow)
                SDL_GL_MakeCurrent(previousWindow, previousContext);
            else
                SDL_GL_MakeCurrent(share->sdlWindow, NULL);
            return false;
        }
    }

    window->context = SDL_GL_CreateContext(window->sdlWindow);
    SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);

    const bool created = window->context != NULL;
    if (!created)
    {
        _glfwInputError(GLFW_API_UNAVAILABLE,
                        "SDL_GL_CreateContext failed: %s", SDL_GetError());
    }

    /* Creating a context must not change which context is current. */
    if (previousContext && previousWindow)
        SDL_GL_MakeCurrent(previousWindow, previousContext);
    else if (shareMadeCurrent)
        SDL_GL_MakeCurrent(share->sdlWindow, NULL);

    return created;
}

GLFWAPI void glfwMakeContextCurrent(GLFWwindow *handle)
{
    _GLFWwindow *window = (_GLFWwindow *)handle;

    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return;
    }

    if (window && (window->clientAPI == GLFW_NO_API || !window->context))
    {
        _glfwInputError(GLFW_NO_WINDOW_CONTEXT,
                        "Window has no client API");
        return;
    }

    if (!window)
    {
        /* Release the current context. */
        SDL_Window *current = SDL_GL_GetCurrentWindow();
        if (current)
            SDL_GL_MakeCurrent(current, NULL);
        else
            SDL_GL_MakeCurrent(NULL, NULL);
        return;
    }

    if (!SDL_GL_MakeCurrent(window->sdlWindow, window->context))
    {
        _glfwInputError(GLFW_PLATFORM_ERROR,
                        "SDL_GL_MakeCurrent failed: %s", SDL_GetError());
    }
}

GLFWAPI GLFWwindow *glfwGetCurrentContext(void)
{
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return NULL;
    }
    SDL_Window *current = SDL_GL_GetCurrentWindow();
    if (!current)
        return NULL;
    return (GLFWwindow *)_glfwFindWindow(current);
}

GLFWAPI void glfwSwapBuffers(GLFWwindow *handle)
{
    _GLFWwindow *window = (_GLFWwindow *)handle;
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return;
    }
    if (!window || !window->context)
    {
        _glfwInputError(GLFW_NO_WINDOW_CONTEXT, "Window has no client API");
        return;
    }
    if (SDL_GL_GetCurrentContext() != window->context)
    {
        _glfwInputError(GLFW_NO_CURRENT_CONTEXT,
                        "The context of the window is not current");
        return;
    }
    if (!SDL_GL_SwapWindow(window->sdlWindow))
    {
        _glfwInputError(GLFW_PLATFORM_ERROR,
                        "SDL_GL_SwapWindow failed: %s", SDL_GetError());
    }
}

GLFWAPI void glfwSwapInterval(int interval)
{
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return;
    }
    if (!SDL_GL_GetCurrentContext())
    {
        _glfwInputError(GLFW_NO_CURRENT_CONTEXT, "No current context");
        return;
    }
    if (!SDL_GL_SetSwapInterval(interval))
    {
        _glfwInputError(GLFW_PLATFORM_ERROR,
                        "SDL_GL_SetSwapInterval(%i) failed: %s",
                        interval, SDL_GetError());
    }
}

GLFWAPI int glfwExtensionSupported(const char *extension)
{
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return GLFW_FALSE;
    }
    if (!extension)
    {
        _glfwInputError(GLFW_INVALID_VALUE, "Extension name is NULL");
        return GLFW_FALSE;
    }
    if (!SDL_GL_GetCurrentContext())
    {
        _glfwInputError(GLFW_NO_CURRENT_CONTEXT, "No current context");
        return GLFW_FALSE;
    }
    return SDL_GL_ExtensionSupported(extension) ? GLFW_TRUE : GLFW_FALSE;
}

GLFWAPI GLFWglproc glfwGetProcAddress(const char *procname)
{
    if (!_glfw.initialized)
    {
        _glfwInputError(GLFW_NOT_INITIALIZED, "GLFW is not initialized");
        return NULL;
    }
    if (!procname)
    {
        _glfwInputError(GLFW_INVALID_VALUE, "Procedure name is NULL");
        return NULL;
    }
    if (!SDL_GL_GetCurrentContext())
    {
        _glfwInputError(GLFW_NO_CURRENT_CONTEXT, "No current context");
        return NULL;
    }
    return (GLFWglproc)SDL_GL_GetProcAddress(procname);
}