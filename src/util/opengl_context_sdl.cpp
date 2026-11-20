// SPDX-FileCopyrightText: 2026 djparentx
// SPDX-License-Identifier: GPL-3.0

#include "opengl_context_sdl.h"

#include "common/error.h"
#include "common/log.h"

Log_SetChannel(OpenGLContext);

OpenGLContextSDL::OpenGLContextSDL(const WindowInfo& wi) : OpenGLContext(wi)
{
}

OpenGLContextSDL::~OpenGLContextSDL()
{
  if (!m_context)
    return;

  if (SDL_GL_GetCurrentContext() == m_context)
    SDL_GL_MakeCurrent(GetWindow(), nullptr);

  SDL_GL_DestroyContext(m_context);
}

std::unique_ptr<OpenGLContext> OpenGLContextSDL::Create(const WindowInfo& wi, std::span<const Version> versions_to_try,
                                                        Error* error)
{
  std::unique_ptr<OpenGLContextSDL> context = std::make_unique<OpenGLContextSDL>(wi);
  if (!context->Initialize(versions_to_try, false, error))
    return nullptr;

  return context;
}

bool OpenGLContextSDL::Initialize(std::span<const Version> versions_to_try, bool share_with_current, Error* error)
{
  if (!GetWindow())
  {
    Error::SetStringView(error, "SDL window handle is null.");
    return false;
  }

  // The frontend sets the profile before creating the window. If it asked for ES, only try ES versions,
  // a desktop GL context can't be created on an ES EGL config.
  int window_profile = 0;
  SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &window_profile);

  for (const Version& version : versions_to_try)
  {
    if (window_profile == SDL_GL_CONTEXT_PROFILE_ES && version.profile != Profile::ES)
      continue;
    if (window_profile == SDL_GL_CONTEXT_PROFILE_CORE && version.profile == Profile::ES)
      continue;

    if (CreateContext(version, share_with_current, error))
    {
      UpdateSurfaceSize();
      m_wi.surface_format = GPUTexture::Format::RGBA8;
      return true;
    }
  }

  Error::SetStringFmt(error, "Failed to create any OpenGL context on the SDL window: {}", SDL_GetError());
  return false;
}

bool OpenGLContextSDL::CreateContext(const Version& version, bool share_with_current, Error* error)
{
  int profile_mask = 0;
  if (version.profile == Profile::ES)
    profile_mask = SDL_GL_CONTEXT_PROFILE_ES;
  else if (version.profile == Profile::Core)
    profile_mask = SDL_GL_CONTEXT_PROFILE_CORE;

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile_mask);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, version.major_version);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, version.minor_version);
  SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, share_with_current ? 1 : 0);

  m_context = SDL_GL_CreateContext(GetWindow());
  if (!m_context)
  {
    DEV_LOG("SDL_GL_CreateContext() failed for {} {}.{}: {}", (version.profile == Profile::ES) ? "ES" : "GL",
            version.major_version, version.minor_version, SDL_GetError());
    return false;
  }

  // SDL_GL_CreateContext() makes the new context current.
  m_version = version;
  m_supports_negative_swap_interval = SDL_GL_SetSwapInterval(-1);
  SDL_GL_SetSwapInterval(0);

  INFO_LOG("Created SDL {} {}.{} context", (version.profile == Profile::ES) ? "ES" : "GL", version.major_version,
           version.minor_version);
  return true;
}

void OpenGLContextSDL::UpdateSurfaceSize()
{
  int width = 0, height = 0;
  if (SDL_GetWindowSizeInPixels(GetWindow(), &width, &height) && width > 0 && height > 0)
  {
    m_wi.surface_width = static_cast<u32>(width);
    m_wi.surface_height = static_cast<u32>(height);
  }
  else
  {
    ERROR_LOG("SDL_GetWindowSizeInPixels() failed: {}", SDL_GetError());
  }
}

void* OpenGLContextSDL::GetProcAddress(const char* name)
{
  return reinterpret_cast<void*>(SDL_GL_GetProcAddress(name));
}

bool OpenGLContextSDL::ChangeSurface(const WindowInfo& new_wi)
{
  const bool was_current = IsCurrent();
  if (was_current)
    SDL_GL_MakeCurrent(GetWindow(), nullptr);

  m_wi = new_wi;
  m_wi.surface_format = GPUTexture::Format::RGBA8;
  UpdateSurfaceSize();

  if (was_current && !MakeCurrent())
  {
    ERROR_LOG("Failed to make context current again after surface change: {}", SDL_GetError());
    return false;
  }

  return true;
}

void OpenGLContextSDL::ResizeSurface(u32 new_surface_width /*= 0*/, u32 new_surface_height /*= 0*/)
{
  if (new_surface_width == 0 && new_surface_height == 0)
  {
    UpdateSurfaceSize();
    return;
  }

  m_wi.surface_width = new_surface_width;
  m_wi.surface_height = new_surface_height;
}

bool OpenGLContextSDL::SwapBuffers()
{
  return SDL_GL_SwapWindow(GetWindow());
}

bool OpenGLContextSDL::IsCurrent() const
{
  return (m_context && SDL_GL_GetCurrentContext() == m_context);
}

bool OpenGLContextSDL::MakeCurrent()
{
  return SDL_GL_MakeCurrent(GetWindow(), m_context);
}

bool OpenGLContextSDL::DoneCurrent()
{
  return SDL_GL_MakeCurrent(GetWindow(), nullptr);
}

bool OpenGLContextSDL::MakeCurrentSurfaceless()
{
  // Fails if the EGL driver lacks EGL_KHR_surfaceless_context / GL_OES_surfaceless_context.
  return SDL_GL_MakeCurrent(nullptr, m_context);
}

bool OpenGLContextSDL::SupportsNegativeSwapInterval() const
{
  return m_supports_negative_swap_interval;
}

bool OpenGLContextSDL::SetSwapInterval(s32 interval)
{
  return SDL_GL_SetSwapInterval(interval);
}

std::unique_ptr<OpenGLContext> OpenGLContextSDL::CreateSharedContext(const WindowInfo& wi, Error* error)
{
  std::unique_ptr<OpenGLContextSDL> context = std::make_unique<OpenGLContextSDL>(wi);
  if (!context->Initialize(std::span<const Version>(&m_version, 1), true, error))
    return nullptr;

  return context;
}
