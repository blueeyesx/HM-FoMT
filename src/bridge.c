#include <mgba/core/core.h>
#include <mgba/core/cheats.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/cheats.h>
#include <mgba-util/vfs.h>
#include <stdlib.h>
#include "bridge.h"

static struct mCore* core;
static struct mCheatSet* set;
static color_t video[256 * 160];
static void nolog(struct mLogger* l, int c, enum mLogLevel v, const char* f, va_list a) { (void) l; (void) c; (void) v; (void) f; (void) a; }
static struct mLogger logger = { .log = nolog };

int br_open(const void* rom, int romSize, const void* sav, int savSize) {
	mLogSetDefaultLogger(&logger);
	core = GBACoreCreate();
	if (!core) return 0;
	core->init(core);
	mCoreInitConfig(core, 0);
	core->setVideoBuffer(core, video, 256);
	if (!core->loadROM(core, VFileFromConstMemory(rom, romSize))) return 0;
	core->loadSave(core, VFileMemChunk(sav, savSize));
	core->reset(core);
	return 1;
}
void br_close(void) { if (core) core->deinit(core); core = 0; set = 0; }
void br_frame(unsigned keys) { core->setKeys(core, keys); core->runFrame(core); }
const unsigned short* br_video(void) { return (const unsigned short*) video; }
void br_frameskip(int n) { ((struct GBA*) core->board)->video.frameskip = n; }
int br_state_size(void) { return core->stateSize(core); }
int br_state_save(void* buf) { return core->saveState(core, buf); }
int br_state_load(const void* buf) { return core->loadState(core, buf); }
int br_cheat_add(const char* line) {
	struct mCheatDevice* dev = core->cheatDevice(core);
	if (!set) { set = dev->createSet(dev, "cheat"); mCheatAddSet(dev, set); }
	return mCheatAddLine(set, line, GBA_CHEAT_AUTODETECT);
}
void br_cheat_enable(int on) { if (set) set->enabled = on; }
void br_cheat_clear(void) {
	if (!set) return;
	mCheatRemoveSet(core->cheatDevice(core), set);
	mCheatSetDeinit(set);
	set = 0;
}
int br_save_clone(void** data) { return core->savedataClone(core, data); }
void br_free(void* p) { free(p); }

/* Fitur desktop yang tidak dipakai */
const char* const projectName = "mGBA";
const char* const projectVersion = "0.10.5";
struct VFile* VFileOpenFD(const char* path, int flags) { (void) path; (void) flags; return 0; }
