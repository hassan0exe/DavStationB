// SPDX-FileCopyrightText: 2019-2024 Connor McLaughlin <stenzek@gmail.com>
// SPDX-License-Identifier: (GPL-3.0 OR CC-BY-NC-ND-4.0)

// DavStation does not support RetroAchievements. This keeps the Achievements interface so the rest of the core
// builds unchanged: achievements are never active, hardcore mode is never on, and nothing is downloaded.

#include "achievements.h"

#include "util/state_wrapper.h"

namespace Achievements {
static std::recursive_mutex s_achievements_mutex;
static const std::string s_empty_string;
} // namespace Achievements

std::unique_lock<std::recursive_mutex> Achievements::GetLock()
{
  return std::unique_lock(s_achievements_mutex);
}

rc_client_t* Achievements::GetClient()
{
  return nullptr;
}

bool Achievements::Initialize()
{
  return false;
}

void Achievements::UpdateSettings(const Settings& old_config)
{
}

void Achievements::ResetClient()
{
}

bool Achievements::ConfirmSystemReset()
{
  return true;
}

bool Achievements::Shutdown(bool allow_cancel)
{
  return true;
}

void Achievements::OnSystemPaused(bool paused)
{
}

void Achievements::FrameUpdate()
{
}

void Achievements::IdleUpdate()
{
}

bool Achievements::NeedsIdleUpdate()
{
  return false;
}

bool Achievements::DoState(StateWrapper& sw)
{
  // Save states keep a (now always empty) achievements block. Skip any data from states made with achievements on.
  u32 data_size = 0;
  sw.Do(&data_size);
  if (data_size > 0)
    sw.SkipBytes(data_size);

  return !sw.HasError();
}

bool Achievements::Login(const char* username, const char* password, Error* error)
{
  return false;
}

void Achievements::Logout()
{
}

void Achievements::GameChanged(const std::string& path, CDImage* image)
{
}

bool Achievements::ResetHardcoreMode(bool is_booting)
{
  return false;
}

void Achievements::DisableHardcoreMode()
{
}

bool Achievements::ConfirmHardcoreModeDisable(const char* trigger)
{
  return true;
}

void Achievements::ConfirmHardcoreModeDisableAsync(const char* trigger, std::function<void(bool)> callback)
{
  callback(true);
}

bool Achievements::IsHardcoreModeActive()
{
  return false;
}

bool Achievements::IsUsingRAIntegration()
{
  return false;
}

bool Achievements::IsActive()
{
  return false;
}

bool Achievements::HasActiveGame()
{
  return false;
}

u32 Achievements::GetGameID()
{
  return 0;
}

bool Achievements::HasAchievementsOrLeaderboards()
{
  return false;
}

bool Achievements::HasAchievements()
{
  return false;
}

bool Achievements::HasLeaderboards()
{
  return false;
}

bool Achievements::HasRichPresence()
{
  return false;
}

const std::string& Achievements::GetRichPresenceString()
{
  return s_empty_string;
}

const std::string& Achievements::GetGameTitle()
{
  return s_empty_string;
}

const char* Achievements::GetLoggedInUserName()
{
  return nullptr;
}

std::string Achievements::GetLoggedInUserBadgePath()
{
  return {};
}

void Achievements::ClearUIState()
{
}

void Achievements::DrawGameOverlays()
{
}

void Achievements::DrawPauseMenuOverlays()
{
}

#ifndef __ANDROID__

bool Achievements::PrepareAchievementsWindow()
{
  return false;
}

void Achievements::DrawAchievementsWindow()
{
}

bool Achievements::PrepareLeaderboardsWindow()
{
  return false;
}

void Achievements::DrawLeaderboardsWindow()
{
}

#endif // __ANDROID__
