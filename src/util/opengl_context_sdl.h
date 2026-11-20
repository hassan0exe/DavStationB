// SPDX-FileCopyrightText: 2026 djparentx
// SPDX-License-Identifier: GPL-3.0

#pragma once

#include "opengl_context.h"

#include <SDL3/SDL.h>

// OpenGL/GLES context on a window owned by the frontend (WindowInfo::Type::SDL).
// window_handle is the SDL_Window*. The window must be created with SDL_WINDOW_OPENGL,
// and the GL profile attributes must be set before the window is created, since on
// KMSDRM SDL picks the EGL config at window creation time.
class OpenGLContextSDL final : public OpenGLContext
{
public:
  OpenGLContextSDL(const WindowInfo& wi);
  ~OpenGLContextSDL() override;

  static std::unique_ptr<OpenGLContext> Create(const WindowInfo& wi, std::span<const Version> versions_to_try,
                                               Error* error);

  void* GetProcAddress(const char* name) override;
  bool ChangeSurface(const WindowInfo& new_wi) override;
  void ResizeSurface(u32 new_surface_width = 0, u32 new_surface_height = 0) override;
  bool SwapBuffers() override;
  bool IsCurrent() const override;
  bool MakeCurrent() override;
  bool DoneCurrent() override;
  bool MakeCurrentSurfaceless() override;
  bool SupportsNegativeSwapInterval() const override;
  bool SetSwapInterval(s32 interval) override;
  std::unique_ptr<OpenGLContext> CreateSharedContext(const WindowInfo& wi, Error* error) override;

private:
  ALWAYS_INLINE SDL_Window* GetWindow() const { return static_cast<SDL_Window*>(m_wi.window_handle); }

  bool Initialize(std::span<const Version> versions_to_try, bool share_with_current, Error* error);
  bool CreateContext(const Version& version, bool share_with_current, Error* error);
  void UpdateSurfaceSize();

  SDL_GLContext m_context = nullptr;
  bool m_supports_negative_swap_interval = false;
};
