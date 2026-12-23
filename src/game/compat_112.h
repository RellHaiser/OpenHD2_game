// (Port) The 1.12-compatible build: in a network game it plays by the original's rules, on original servers and with
// original clients. What needs the others to have this build too, or computes the shared game differently, works in single
// player only: the simulation fixes (improved::SimulationFixes) and the host's co-op options (game/host_options.h).
//
// 1 unless the build says otherwise; the harness suites of the co-op features are built with 0.
#pragma once

#ifndef HD2_COMPAT_112
#define HD2_COMPAT_112 1
#endif
