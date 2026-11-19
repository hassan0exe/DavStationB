// SPDX-FileCopyrightText: 2026 djparentx
// SPDX-License-Identifier: GPL-3.0

#include "davstation_host.h"

#include "core/achievements.h"
#include "core/fullscreen_ui.h"
#include "core/game_list.h"
#include "core/host.h"
#include "core/settings.h"
#include "core/system.h"

#include "util/gpu_device.h"
#include "util/imgui_fullscreen.h"
#include "util/imgui_manager.h"
#include "util/input_manager.h"
#include "util/platform_misc.h"
#include "util/window_info.h"

#include "common/error.h"
#include "common/file_system.h"
#include "common/log.h"
#include "common/path.h"
#include "common/small_string.h"

#include <SDL3/SDL.h>

#include <atomic>
#include <cstring>
#include <functional>
#include <mutex>
#include <vector>

Log_SetChannel(DavStationHost);

static SDL_Window* s_window = nullptr;
static RenderAPI s_window_api = RenderAPI::None;

static std::atomic_bool s_signal_shutdown{false};
static bool s_shutdown_pending = false;
static bool s_shutdown_save_state = false;
static bool s_exit_requested = false;

// Work queued by Host::RunOnCPUThread(), run from ProcessPendingWork() outside of any frame.
static std::mutex s_cpu_thread_work_lock;
static std::vector<std::function<void()>> s_cpu_thread_work;

//////////////////////////////////////////////////////////////////////////
// DavStationHost
//////////////////////////////////////////////////////////////////////////

void DavStationHost::RequestShutdownFromSignal()
{
  s_signal_shutdown.store(true, std::memory_order_release);
}

void DavStationHost::ProcessPendingWork()
{
  std::vector<std::function<void()>> work;
  {
    std::unique_lock lock(s_cpu_thread_work_lock);
    work.swap(s_cpu_thread_work);
  }
  for (const std::function<void()>& func : work)
    func();
  if (s_signal_shutdown.exchange(false, std::memory_order_acq_rel))
  {
    INFO_LOG("Shutdown requested by signal.");
    if (System::IsValid())
    {
      s_shutdown_pending = true;
      s_shutdown_save_state = g_settings.save_state_on_exit;
    }
    else
    {
      s_exit_requested = true;
    }
  }

  if (s_shutdown_pending)
  {
    s_shutdown_pending = false;
    if (System::IsValid())
      System::ShutdownSystem(s_shutdown_save_state);
    else
      s_exit_requested = true;
  }
}

bool DavStationHost::IsExitRequested()
{
  return s_exit_requested;
}

void DavStationHost::DestroyWindow()
{
  if (!s_window)
    return;

  SDL_DestroyWindow(s_window);
  s_window = nullptr;
  s_window_api = RenderAPI::None;
}

static bool CreateWindowForAPI(RenderAPI api)
{
  const SDL_DisplayID display = SDL_GetPrimaryDisplay();
  const SDL_DisplayMode* mode = display ? SDL_GetDesktopDisplayMode(display) : nullptr;
  if (!mode)
  {
    ERROR_LOG("Failed to get desktop display mode: {}", SDL_GetError());
    return false;
  }

  SDL_WindowFlags flags = SDL_WINDOW_FULLSCREEN;
  if (api == RenderAPI::Vulkan)
  {
    flags |= SDL_WINDOW_VULKAN;
  }
  else if (api == RenderAPI::OpenGL || api == RenderAPI::OpenGLES)
  {
    // On KMSDRM the EGL config is chosen when the window is created, so the profile must be set first.
    SDL_GL_ResetAttributes();
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    flags |= SDL_WINDOW_OPENGL;
  }

  s_window = SDL_CreateWindow("DavStation", mode->w, mode->h, flags);
  if (!s_window)
  {
    ERROR_LOG("SDL_CreateWindow() failed: {}", SDL_GetError());
    return false;
  }

  SDL_HideCursor();
  s_window_api = api;
  INFO_LOG("Created {}x{} window for {}.", mode->w, mode->h, GPUDevice::RenderAPIToString(api));
  return true;
}

static WindowInfo GetWindowInfoForWindow()
{
  WindowInfo wi;
  wi.type = WindowInfo::Type::SDL;
  wi.window_handle = s_window;

  int width = 0, height = 0;
  if (SDL_GetWindowSizeInPixels(s_window, &width, &height))
  {
    wi.surface_width = static_cast<u32>(width);
    wi.surface_height = static_cast<u32>(height);
  }

  wi.surface_refresh_rate = WindowInfo::QueryRefreshRateForWindow(wi).value_or(0.0f);
  return wi;
}

//////////////////////////////////////////////////////////////////////////
// Render window
//////////////////////////////////////////////////////////////////////////

std::optional<WindowInfo> Host::AcquireRenderWindow(bool recreate_window)
{
  const RenderAPI api = g_gpu_device ? g_gpu_device->GetRenderAPI() : RenderAPI::None;
  if (s_window && (recreate_window || !GPUDevice::IsSameRenderAPI(api, s_window_api)))
    DavStationHost::DestroyWindow();

  if (!s_window && !CreateWindowForAPI(api))
    return std::nullopt;

  return GetWindowInfoForWindow();
}

void Host::ReleaseRenderWindow()
{
  DavStationHost::DestroyWindow();
}

std::optional<WindowInfo> Host::GetTopLevelWindowInfo()
{
  if (!s_window)
    return std::nullopt;

  return GetWindowInfoForWindow();
}

void Host::RequestResizeHostDisplay(s32 width, s32 height)
{
  // Fixed panel, nothing to resize.
}

bool Host::IsFullscreen()
{
  return true;
}

void Host::SetFullscreen(bool enabled)
{
  // Always fullscreen.
}

void Host::SetMouseMode(bool relative, bool hide_cursor)
{
  // No mouse.
}

//////////////////////////////////////////////////////////////////////////
// Messages
//////////////////////////////////////////////////////////////////////////

void Host::ReportFatalError(std::string_view title, std::string_view message)
{
  ERROR_LOG("ReportFatalError: {}: {}", title, message);
  std::abort();
}

void Host::ReportErrorAsync(std::string_view title, std::string_view message)
{
  if (!title.empty() && !message.empty())
    ERROR_LOG("ReportErrorAsync: {}: {}", title, message);
  else if (!message.empty())
    ERROR_LOG("ReportErrorAsync: {}", message);

  if (!message.empty())
    Host::AddOSDMessage(std::string(message), Host::OSD_ERROR_DURATION);
}

bool Host::ConfirmMessage(std::string_view title, std::string_view message)
{
  // No dialogs on a handheld, always accept.
  INFO_LOG("ConfirmMessage: {}: {}", title, message);
  return true;
}

void Host::ReportDebuggerMessage(std::string_view message)
{
  INFO_LOG("ReportDebuggerMessage: {}", message);
}

void Host::OpenURL(std::string_view url)
{
  // No browser.
}

bool Host::CopyTextToClipboard(std::string_view text)
{
  return false;
}

//////////////////////////////////////////////////////////////////////////
// Translation (none, English only)
//////////////////////////////////////////////////////////////////////////

std::span<const std::pair<const char*, const char*>> Host::GetAvailableLanguageList()
{
  return {};
}

bool Host::ChangeLanguage(const char* new_language)
{
  return false;
}

s32 Host::Internal::GetTranslatedStringImpl(std::string_view context, std::string_view msg, char* tbuf,
                                            size_t tbuf_space)
{
  if (msg.size() > tbuf_space)
    return -1;
  else if (msg.empty())
    return 0;

  std::memcpy(tbuf, msg.data(), msg.size());
  return static_cast<s32>(msg.size());
}

std::string Host::TranslatePluralToString(const char* context, const char* msg, const char* disambiguation, int count)
{
  const TinyString count_str = TinyString::from_format("{}", count);

  std::string ret(msg);
  for (;;)
  {
    const std::string::size_type pos = ret.find("%n");
    if (pos == std::string::npos)
      break;

    ret.replace(pos, 2, count_str.view());
  }

  return ret;
}

SmallString Host::TranslatePluralToSmallString(const char* context, const char* msg, const char* disambiguation,
                                               int count)
{
  SmallString ret(msg);
  ret.replace("%n", TinyString::from_format("{}", count));
  return ret;
}

//////////////////////////////////////////////////////////////////////////
// Settings
//////////////////////////////////////////////////////////////////////////

void Host::LoadSettings(SettingsInterface& si, std::unique_lock<std::mutex>& lock)
{
  ImGuiManager::SetSwapOKCancel(si.GetBoolValue("Main", "SwapOKCancel", false));
}

void Host::CheckForSettingsChanges(const Settings& old_settings)
{
}

void Host::CommitBaseSettingChanges()
{
  // Single thread: save straight away.
  SettingsInterface* sif = Host::Internal::GetBaseSettingsLayer();
  Error error;
  if (sif && !sif->Save(&error))
    ERROR_LOG("Failed to save settings: {}", error.GetDescription());
}

//////////////////////////////////////////////////////////////////////////
// Resources
//////////////////////////////////////////////////////////////////////////

bool Host::ResourceFileExists(std::string_view filename, bool allow_override)
{
  const std::string path = allow_override ? EmuFolders::GetOverridableResourcePath(filename) :
                                            Path::Combine(EmuFolders::Resources, filename);
  return FileSystem::FileExists(path.c_str());
}

std::optional<DynamicHeapArray<u8>> Host::ReadResourceFile(std::string_view filename, bool allow_override)
{
  const std::string path = allow_override ? EmuFolders::GetOverridableResourcePath(filename) :
                                            Path::Combine(EmuFolders::Resources, filename);
  std::optional<DynamicHeapArray<u8>> ret(FileSystem::ReadBinaryFile(path.c_str()));
  if (!ret.has_value())
    ERROR_LOG("Failed to read resource file '{}'", filename);
  return ret;
}

std::optional<std::string> Host::ReadResourceFileToString(std::string_view filename, bool allow_override)
{
  const std::string path = allow_override ? EmuFolders::GetOverridableResourcePath(filename) :
                                            Path::Combine(EmuFolders::Resources, filename);
  std::optional<std::string> ret(FileSystem::ReadFileToString(path.c_str()));
  if (!ret.has_value())
    ERROR_LOG("Failed to read resource file to string '{}'", filename);
  return ret;
}

std::optional<std::time_t> Host::GetResourceFileTimestamp(std::string_view filename, bool allow_override)
{
  const std::string path = allow_override ? EmuFolders::GetOverridableResourcePath(filename) :
                                            Path::Combine(EmuFolders::Resources, filename);
  FILESYSTEM_STAT_DATA sd;
  if (!FileSystem::StatFile(path.c_str(), &sd))
  {
    ERROR_LOG("Failed to stat resource file '{}'", filename);
    return std::nullopt;
  }

  return sd.ModificationTime;
}

//////////////////////////////////////////////////////////////////////////
// System state
//////////////////////////////////////////////////////////////////////////

void Host::OnSystemStarting()
{
}

void Host::OnSystemStarted()
{
}

void Host::OnSystemDestroyed()
{
  // Batch mode: the game closing ends the program, back to EmulationStation.
  s_exit_requested = true;
}

void Host::OnSystemPaused()
{
}

void Host::OnSystemResumed()
{
}

void Host::OnIdleStateChanged()
{
}

void Host::OnPerformanceCountersUpdated()
{
}

void Host::OnGameChanged(const std::string& disc_path, const std::string& game_serial, const std::string& game_name)
{
  INFO_LOG("Disc Path: {}", disc_path);
  INFO_LOG("Game Serial: {}", game_serial);
  INFO_LOG("Game Name: {}", game_name);
}

void Host::OnMediaCaptureStarted()
{
}

void Host::OnMediaCaptureStopped()
{
}

void Host::PumpMessagesOnCPUThread()
{
  // Input is polled by the core (InputManager::PollSources). This only handles our own requests.
  DavStationHost::ProcessPendingWork();
}

void Host::RunOnCPUThread(std::function<void()> function, bool block /* = false */)
{
  // Everything runs on one thread, so a blocking call can't wait on a queue. Run it now.
  if (block)
  {
    function();
    return;
  }

  // Otherwise queue it. Callers like the fullscreen UI call this in the middle of drawing a frame, and running
  // the work there (e.g. applying settings, which can recompile pipelines and draw a loading screen) re-enters
  // the frame and repeats the same input.
  std::unique_lock lock(s_cpu_thread_work_lock);
  s_cpu_thread_work.push_back(std::move(function));
}

void Host::RequestSystemShutdown(bool allow_confirm, bool save_state)
{
  if (!System::IsValid())
    return;

  // Deferred until we're out of the input callback that asked for it.
  s_shutdown_pending = true;
  s_shutdown_save_state = save_state;
}

void Host::RequestExitApplication(bool allow_confirm)
{
  if (System::IsValid())
  {
    s_shutdown_pending = true;
    s_shutdown_save_state = g_settings.save_state_on_exit;
  }
  else
  {
    s_exit_requested = true;
  }
}

void Host::RequestExitBigPicture()
{
  // No big picture mode, same as exit.
  Host::RequestExitApplication(false);
}

void Host::FrameDone()
{
}

//////////////////////////////////////////////////////////////////////////
// Achievements, game list, file selector (not used)
//////////////////////////////////////////////////////////////////////////

void Host::OnAchievementsLoginRequested(Achievements::LoginRequestReason reason)
{
}

void Host::OnAchievementsLoginSuccess(const char* username, u32 points, u32 sc_points, u32 unread_messages)
{
}

void Host::OnAchievementsRefreshed()
{
}

void Host::OnAchievementsHardcoreModeChanged(bool enabled)
{
}

void Host::OnCoverDownloaderOpenRequested()
{
}

void Host::RefreshGameListAsync(bool invalidate_cache)
{
}

void Host::CancelGameListRefresh()
{
}

bool Host::ShouldPreferHostFileSelector()
{
  return false;
}

void Host::OpenHostFileSelectorAsync(std::string_view title, bool select_directory, FileSelectorCallback callback,
                                     FileSelectorFilters filters /* = FileSelectorFilters() */,
                                     std::string_view initial_directory /* = std::string_view() */)
{
  callback(std::string());
}

//////////////////////////////////////////////////////////////////////////
// Input
//////////////////////////////////////////////////////////////////////////

std::optional<u32> InputManager::ConvertHostKeyboardStringToCode(std::string_view str)
{
  return std::nullopt;
}

std::optional<std::string> InputManager::ConvertHostKeyboardCodeToString(u32 code)
{
  return std::nullopt;
}

const char* InputManager::ConvertHostKeyboardCodeToIcon(u32 code)
{
  return nullptr;
}

void Host::AddFixedInputBindings(SettingsInterface& si)
{
}

void Host::OnInputDeviceConnected(std::string_view identifier, std::string_view device_name)
{
  INFO_LOG("Input device connected: {} ({})", identifier, device_name);
}

void Host::OnInputDeviceDisconnected(InputBindingKey key, std::string_view identifier)
{
  INFO_LOG("Input device disconnected: {}", identifier);
}

BEGIN_HOTKEY_LIST(g_host_hotkeys)
END_HOTKEY_LIST()
