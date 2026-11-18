// SPDX-FileCopyrightText: 2026 djparentx
// SPDX-License-Identifier: GPL-3.0

#pragma once

// Shared between davstation_main.cpp and davstation_host.cpp.
// Everything runs on one thread: SDL, the window, the core and rendering.
namespace DavStationHost {

/// Set from the signal handler (SIGINT/SIGTERM), checked on the main thread.
void RequestShutdownFromSignal();

/// Runs queued Host::RunOnCPUThread() work and handles pending shutdown requests.
void ProcessPendingWork();

/// True once the program should leave the main loop.
bool IsExitRequested();

/// Destroys the SDL window if one exists. Called at shutdown.
void DestroyWindow();

} // namespace DavStationHost
