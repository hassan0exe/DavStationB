// SPDX-FileCopyrightText: 2026 djparentx
// SPDX-License-Identifier: GPL-3.0

#include "davstation_host.h"

#include "core/bus.h"
#include "core/host.h"
#include "core/settings.h"
#include "core/system.h"

#include "util/gpu_device.h"
#include "util/ini_settings_interface.h"
#include "util/input_manager.h"

#include "common/crash_handler.h"
#include "common/error.h"
#include "common/file_system.h"
#include "common/log.h"
#include "common/path.h"

#include <SDL3/SDL.h>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

Log_SetChannel(DavStation);

static std::unique_ptr<INISettingsInterface> s_base_settings_interface;

static void PrintUsage(const char* progname)
{
  std::fprintf(stderr, "Usage: %s [--] <game path>\n", progname);
}

static bool SetFolders()
{
  const std::string program_path = FileSystem::GetProgramPath();
  EmuFolders::AppRoot = Path::Canonicalize(Path::GetDirectory(program_path));
  EmuFolders::Resources = Path::Combine(EmuFolders::AppRoot, "resources");

  // $XDG_DATA_HOME/davstation, otherwise ~/.local/share/davstation.
  const char* xdg_data_home = std::getenv("XDG_DATA_HOME");
  const char* home_dir = std::getenv("HOME");
  if (xdg_data_home && xdg_data_home[0] == '/')
    EmuFolders::DataRoot = Path::Combine(xdg_data_home, "davstation");
  else if (home_dir && home_dir[0] == '/')
    EmuFolders::DataRoot = Path::Combine(home_dir, ".local/share/davstation");
  else
    EmuFolders::DataRoot = EmuFolders::AppRoot;

  INFO_LOG("AppRoot Directory: {}", EmuFolders::AppRoot);
  INFO_LOG("DataRoot Directory: {}", EmuFolders::DataRoot);
  INFO_LOG("Resources Directory: {}", EmuFolders::Resources);

  if (!FileSystem::EnsureDirectoryExists(EmuFolders::DataRoot.c_str(), true))
  {
    ERROR_LOG("Failed to create data directory '{}'", EmuFolders::DataRoot);
    return false;
  }

  CrashHandler::SetWriteDirectory(EmuFolders::DataRoot);

  if (!FileSystem::DirectoryExists(EmuFolders::Resources.c_str()))
  {
    ERROR_LOG("Resources directory '{}' is missing, the installation is incomplete.", EmuFolders::Resources);
    return false;
  }

  return true;
}

static void SetDefaultSettings(SettingsInterface& si)
{
  System::SetDefaultSettings(si);
  EmuFolders::SetDefaults();
  EmuFolders::Save(si);

  InputManager::SetDefaultSourceConfig(si);
  Settings::SetDefaultControllerConfig(si);
  Settings::SetDefaultHotkeyConfig(si);

  si.SetStringValue("GPU", "Renderer", Settings::GetRendererName(GPURenderer::HardwareVulkan));
  si.SetBoolValue("GPU", "ThreadedPresentation", true);
  si.SetBoolValue("GPU", "TrueColor", false);
  si.SetBoolValue("GPU", "ScaledDithering", true);
  si.SetBoolValue("GPU", "UseSoftwareRendererForReadbacks", true);
  si.SetBoolValue("GPU", "PGXPEnable", false);
  
  // Controller 1, same layout as the Mini settings on the device.
  si.ClearSection("Pad1");
  si.SetStringValue("Pad1", "Type", "AnalogController");
  si.SetBoolValue("Pad1", "AnalogDPadInDigitalMode", false);
  si.SetStringValue("Pad1", "Up", "SDL-0/DPadUp");
  si.SetStringValue("Pad1", "Down", "SDL-0/DPadDown");
  si.SetStringValue("Pad1", "Left", "SDL-0/DPadLeft");
  si.SetStringValue("Pad1", "Right", "SDL-0/DPadRight");
  si.SetStringValue("Pad1", "Cross", "SDL-0/B");
  si.SetStringValue("Pad1", "Circle", "SDL-0/A");
  si.SetStringValue("Pad1", "Square", "SDL-0/Y");
  si.SetStringValue("Pad1", "Triangle", "SDL-0/X");
  si.SetStringValue("Pad1", "Select", "SDL-0/Back");
  si.SetStringValue("Pad1", "Start", "SDL-0/Start");
  si.SetStringValue("Pad1", "L1", "SDL-0/LeftShoulder");
  si.SetStringValue("Pad1", "R1", "SDL-0/RightShoulder");
  si.SetStringValue("Pad1", "L2", "SDL-0/+LeftTrigger");
  si.SetStringValue("Pad1", "R2", "SDL-0/+RightTrigger");
  si.SetStringValue("Pad1", "L3", "SDL-0/LeftStick");
  si.SetStringValue("Pad1", "R3", "SDL-0/RightStick");
  si.SetStringValue("Pad1", "LUp", "SDL-0/-LeftY");
  si.SetStringValue("Pad1", "LDown", "SDL-0/+LeftY");
  si.SetStringValue("Pad1", "LLeft", "SDL-0/-LeftX");
  si.SetStringValue("Pad1", "LRight", "SDL-0/+LeftX");
  si.SetStringValue("Pad1", "RUp", "SDL-0/-RightY");
  si.SetStringValue("Pad1", "RDown", "SDL-0/+RightY");
  si.SetStringValue("Pad1", "RLeft", "SDL-0/-RightX");
  si.SetStringValue("Pad1", "RRight", "SDL-0/+RightX");
  si.SetStringValue("Pad1", "LargeMotor", "SDL-0/LargeMotor");
  si.SetStringValue("Pad1", "SmallMotor", "SDL-0/SmallMotor");

  // Hotkeys: hold Back (Hotkey) and press a second button.
  si.ClearSection("Hotkeys");
  si.SetStringValue("Hotkeys", "OpenPauseMenu", "SDL-0/Back & SDL-0/X");
  // si.SetStringValue("Hotkeys", "PowerOff", "SDL-0/Back & SDL-0/Start");
  si.SetStringValue("Hotkeys", "Reset", "SDL-0/Back & SDL-0/B");
  si.SetStringValue("Hotkeys", "Screenshot", "SDL-0/Back & SDL-0/A");
  si.SetStringValue("Hotkeys", "ToggleWidescreen", "SDL-0/Back & SDL-0/Y");
  si.SetStringValue("Hotkeys", "SelectNextSaveStateSlot", "SDL-0/Back & SDL-0/DPadUp");
  si.SetStringValue("Hotkeys", "SelectPreviousSaveStateSlot", "SDL-0/Back & SDL-0/DPadDown");
  si.SetStringValue("Hotkeys", "Rewind", "SDL-0/Back & SDL-0/DPadLeft");
  si.SetStringValue("Hotkeys", "ToggleFastForward", "SDL-0/Back & SDL-0/DPadRight");
  si.SetStringValue("Hotkeys", "LoadSelectedSaveState", "SDL-0/Back & SDL-0/+LeftTrigger");
  si.SetStringValue("Hotkeys", "SaveSelectedSaveState", "SDL-0/Back & SDL-0/+RightTrigger");
}

static bool InitializeConfig()
{
  std::string settings_filename = Path::Combine(EmuFolders::DataRoot, "settings.ini");
  const bool settings_exists = FileSystem::FileExists(settings_filename.c_str());
  INFO_LOG("Loading config from {}.", settings_filename);

  s_base_settings_interface = std::make_unique<INISettingsInterface>(std::move(settings_filename));
  Host::Internal::SetBaseSettingsLayer(s_base_settings_interface.get());

  if (!settings_exists || !s_base_settings_interface->Load())
  {
    INFO_LOG("Writing default settings.");
    SetDefaultSettings(*s_base_settings_interface);

    Error error;
    if (!s_base_settings_interface->Save(&error))
    {
      ERROR_LOG("Failed to save settings to '{}': {}", s_base_settings_interface->GetFileName(),
                error.GetDescription());
      return false;
    }
  }

  EmuFolders::LoadConfig(*s_base_settings_interface);
  EmuFolders::EnsureFoldersExist();
  return true;
}

static void SignalHandler(int signal)
{
  DavStationHost::RequestShutdownFromSignal();
}

static void HookSignals()
{
  std::signal(SIGINT, SignalHandler);
  std::signal(SIGTERM, SignalHandler);
}

static void RunMainLoop()
{
  while (!DavStationHost::IsExitRequested())
  {
    if (System::IsRunning())
    {
      // Returns when the system is paused or shut down.
      System::Execute();
      continue;
    }

    // Paused (pause menu open) or not started yet.
    DavStationHost::ProcessPendingWork();
    if (DavStationHost::IsExitRequested())
      break;

    System::Internal::IdlePollUpdate();
    if (g_gpu_device)
    {
      System::PresentDisplay(false, false);
      if (!g_gpu_device->IsVSyncModeBlocking())
        g_gpu_device->ThrottlePresentation();
    }
    else
    {
      SDL_Delay(16);
    }
  }
}

int main(int argc, char* argv[])
{
  CrashHandler::Install(&Bus::CleanupMemoryMap);
  Log::SetConsoleOutputParams(true);

  std::string boot_path;
  for (int i = 1; i < argc; i++)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--")
    {
      if (i + 1 < argc)
        boot_path = argv[i + 1];
      break;
    }
    else if (arg == "-help" || arg == "--help" || arg == "-h")
    {
      PrintUsage(argv[0]);
      return EXIT_SUCCESS;
    }
    else
    {
      boot_path = argv[i];
    }
  }

  if (boot_path.empty())
  {
    PrintUsage(argv[0]);
    return EXIT_FAILURE;
  }

  if (!SetFolders() || !InitializeConfig())
    return EXIT_FAILURE;

  // We handle SIGINT/SIGTERM ourselves, otherwise SDL turns them into quit events that nothing reads.
  SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
  if (!SDL_Init(SDL_INIT_VIDEO))
  {
    ERROR_LOG("SDL_Init(SDL_INIT_VIDEO) failed: {}", SDL_GetError());
    return EXIT_FAILURE;
  }

  HookSignals();

  int result = EXIT_FAILURE;
  {
    Error error;
    if (!System::Internal::PerformEarlyHardwareChecks(&error) || !System::Internal::ProcessStartup(&error))
    {
      ERROR_LOG("Startup failed: {}", error.GetDescription());
      SDL_Quit();
      return EXIT_FAILURE;
    }

    if (!System::Internal::CPUThreadInitialize(&error))
    {
      ERROR_LOG("CPUThreadInitialize() failed: {}", error.GetDescription());
      System::Internal::ProcessShutdown();
      SDL_Quit();
      return EXIT_FAILURE;
    }

    INFO_LOG("Booting '{}'...", boot_path);
    SystemBootParameters params(boot_path);
    params.override_fullscreen = true;
    if (System::BootSystem(std::move(params), &error))
    {
      RunMainLoop();
      result = EXIT_SUCCESS;
    }
    else
    {
      ERROR_LOG("Failed to boot system: {}", error.GetDescription());
    }
  }

  if (System::IsValid())
    System::ShutdownSystem(false);

  System::Internal::CPUThreadShutdown();
  System::Internal::ProcessShutdown();
  DavStationHost::DestroyWindow();
  SDL_Quit();
  return result;
}
