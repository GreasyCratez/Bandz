// Bandz.cpp - Bandz: one of the eight tools of the GreasyCratez Lab set. Insert effect for standalone MPCs.
//
// SPDX-License-Identifier: MIT
//
// The sound, every control and the factory programs are in src/bnd_engine.h (signal flow in its header).
// The plugin itself is the shell shared by the Lab set, src/lab_shell.h: Level first, then the engine's controls, then
// Mix, Glide (a preset pick morphs into the new preset) and Wander (slow random drift of the XY pad's two controls).
// MIDI: the MPC gives effects none.

#include "mpc_plugin.h"
#include "gc_preset_report.h"   // the MPC's knobs follow a preset pick
#include "bnd_engine.h"
#include "lab_shell.h"

struct BandzId
{
    static constexpr const char* kName = "Bandz";
    static constexpr int32_t kUid = MPC_FOURCC('B', 'n', 'd', 'z');   // == "uid" in plugin.json
    static constexpr int kVersion = 2010;
};

class Bandz : public lab::Shell<bnd::Engine, BandzId>
{
};

GC_PLUGIN_ENTRY(Bandz)
