/* 
 * 240p Test Suite for Nintendo 64
 * Copyright (C)2016 Artemio Urbina
 *
 * This file is part of the 240p Test Suite
 *
 * The 240p Test Suite is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * The 240p Test Suite is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with 240p Test Suite; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA	02111-1307	USA
 */

#include "system.h"
#include "video.h"
#include "image.h"
#include "font.h"
#include "menu.h"

resolution_t		current_resolution;
bitdepth_t			current_bitdepth = DEPTH_16_BPP;
unsigned int		current_buffers = 0;
unsigned int		current_gamma = 0;
filter_options_t	current_antialias = 0;
rdpq_antialias_t	current_rdp_aa_filter = AA_NONE;
unsigned int		enablePAL60 = 0;
unsigned int		enablePAL288 = 0;
unsigned int		enablePALBG = 0;
int					palBackR = PAL_BG_DEFAULT;
#ifdef DEBUG_BENCHMARK
int					palBackG = 0;
#else
int					palBackG = PAL_BG_DEFAULT;
#endif
int					palBackB = PAL_BG_DEFAULT;
unsigned int		vMode = SUITE_NONE;

// PAL Video modes
const resolution_t RESOLUTION_320x288 = {.width = 320, .height = 288, .interlaced = INTERLACE_OFF};
const resolution_t RESOLUTION_640x576 = {.width = 640, .height = 576, .interlaced = INTERLACE_HALF};
const resolution_t RESOLUTION_256x288 = {.width = 256, .height = 288, .interlaced = INTERLACE_OFF};
const resolution_t RESOLUTION_512x576 = {.width = 512, .height = 576, .interlaced = INTERLACE_HALF};

// libdragon PAL output is always 576 half-lines (45-621). 240/480 line modes
// are displayed 1:1 by trimming 48 half-lines top and bottom (93-573),
// instead of letting libdragon stretch them to 288 lines (Y_SCALE 0x355)
#define PAL_240_BORDER	48

// -1 none pending, 0/1 new value of enablePAL288 at next video change
int				__pendingPAL288 = -1;

#define TICKS_SINCE_MS(time) TICKS_SINCE(time) / (TICKS_PER_SECOND / 1000.0f)
unsigned int videoSet = 0;

surface_t* __disp = NULL;
volatile uint64_t __frames = 0;

uint32_t __lastVbl = 0;
uint32_t __vblTicks = 0;

resolution_t 	__newInternalResChange;
bitdepth_t		__newInternalBPPChange = DEPTH_16_BPP;
int 			__changeInternalRes = 0;
int				__changeInternalBPP = 0;
int				__videoModeFailed = 0;
int				__forceVideoReinit = 0;

int				viFilter = SUITE_FILTER_OFF;

float getFrameLen() {
	return __vblTicks / (TICKS_PER_SECOND / 1000.0f);
}

/*
	Runs in the VI interrupt, so it can't use get_ticks(), libDragon's 
	64 bit counter is not interrupt safe and can jump 91 seconds ahead
	when this interrupts it. 32 bit ticks are fine for a frame.
*/
void vblCallback(void) {
	uint32_t now = TICKS_READ();
	
	__vblTicks = TICKS_DISTANCE(__lastVbl, now);
	__lastVbl = now;
    __frames++;
}

uint64_t __frameStart = 0;
uint64_t __idleStart = 0;
float __frameIdle = 20, __minIdle = 20;
float __frameLenMS = N64_NTSC_FRAME_LEN;
float __frameLen = 0, __maxFrameLen = 0;

#ifdef DEBUG_BENCHMARK
int			__largestFree = 0, __minLargestFree = 0x7fffffff, __heapLogCount = 0;
uint64_t	__lastHeapCheck = 0;

// Largest block malloc can return, binary search down to 1KB
int getLargestFreeBlock() {
	int low = 0, high = get_memory_size();
	
	while(high - low > 1024) {
		int mid = low + (high - low)/2;
		void *test = malloc(mid);
		
		if(test) {
			free(test);
			low = mid;
		}
		else
			high = mid;
	}
	return low;
}

void resetIdle() {
	__minIdle = 20.0f;
	__maxFrameLen = 0.0f;
}

// Only with L+R, resetIdle() is also called on every video mode change
void resetHeapMin() {
	__minLargestFree = 0x7fffffff;
}

void drawFrameLens() {
	int warn = 0;
	char str[100];
	
	if(__frameIdle < __minIdle)
		__minIdle = __frameIdle;
	if(__frameLen > __maxFrameLen)
		__maxFrameLen = __frameLen;
	
	if(__frameIdle > IDLE_WARN_MS || __frameLen > __frameLenMS)
		warn = 1;
	
	sprintf(str, "%0.1f, ALL:%0.1f/%0.1f IDL:%0.1f/%0.1f VBL:%0.1f ", 
		display_get_refresh_rate(),
		__frameLen, __maxFrameLen, __frameIdle, __minIdle, getFrameLen());
	drawStringB(10, 4, !warn ? 0xff : 0x00, warn ? 0xff : 0x00, 0x00, str);
#ifdef SOAK_TEST
	// shows the ROM was built with make soak/soakpal
	drawStringB(280, 15, 0xff, randomInput ? 0x00 : 0xff, 0x00, randomInput ? "SOAK" : "STOP");
#endif
	
	// largest free block shows fragmentation, measured twice per second
	if(__frames - __lastHeapCheck >= 30) {
		__largestFree = getLargestFreeBlock();
		if(__largestFree < __minLargestFree)
			__minLargestFree = __largestFree;
		__lastHeapCheck = __frames;
		
		// log for long runs in emulators, every ~10 seconds
		if(++__heapLogCount >= 20) {
			heap_stats_t stats;
			int free, aUsed, aPeak, aLive, aLargest;
			
			sys_get_heap_stats(&stats);
			arenaGetStats(&aUsed, &aPeak, &aLive, &aLargest);
			free = stats.total - stats.used;
			// split: free memory that is not part of the largest block
			debugf("HEAP frame %llu used %dKB free %dKB largest %dKB split %dKB min %dKB mode %d ARENA used %dKB peak %dKB live %d largest %dKB\n",
				__frames, stats.used/1024, free/1024, __largestFree/1024, 
				(free - __largestFree)/1024, __minLargestFree/1024, vMode,
				aUsed/1024, aPeak/1024, aLive, aLargest/1024);
			__heapLogCount = 0;
		}
	}
	
	sprintf(str, "RAM:%dK/%dK BIG:%dK MIN:%dK", (getUsedRAM() / 1024), get_memory_size() / 1024,
		__largestFree / 1024, __minLargestFree / 1024);
	drawStringB(10, 15, 0xff, 0xff, 0xff, str);
}

static const char *viNames[14] = {
	"CTRL",    "ORIGIN",  "WIDTH",   "V_INTR",
	"V_CURR",  "BURST",   "V_TOTAL", "H_TOTAL",
	"H_LEAP",  "H_VIDEO", "V_VIDEO", "V_BURST",
	"X_SCALE", "Y_SCALE"
};

// Shows libdragon's VI register shadow (most VI registers don't read back on
// hardware), V_CURRENT is read live
void drawVIRegisters(int x, int y) {
	char str[40];

	for(int i = 0; i < 14; i++) {
		uint32_t value = (i == 4) ? *VI_V_CURRENT : vi_read(&VI_REGISTERS[i]);
		sprintf(str, "%-8s %08lX", viNames[i], (unsigned long)value);
		drawStringB(x, y + i * 8, 0xff, 0xff, 0xff, str);
	}
	sprintf(str, "%0.3f Hz", display_get_refresh_rate());
	drawStringB(x, y + 14 * 8, 0xff, 0xff, 0x00, str);
}

#endif

int getHardWidth() {
	if(!videoSet || vMode == SUITE_NONE)
		return 0;
	if(__changeInternalRes)
		return __newInternalResChange.width;
	return(current_resolution.width);
}

int getHardHeight() {
	if(!videoSet || vMode == SUITE_NONE)
		return 0;
	if(__changeInternalRes)
		return __newInternalResChange.height;
	return(current_resolution.height);
}

void checkInternalResChange() {
	if(!__changeInternalRes && !__changeInternalBPP && !__forceVideoReinit)
		return;
	
	setVideoInternal(__changeInternalRes ? __newInternalResChange : current_resolution);
	setClearScreen();
	
	__changeInternalRes = 0;
	__changeInternalBPP = 0;
	
	if(__videoModeFailed) {
		__videoModeFailed = 0;
		drawMessageBox("Not enough memory\nfor this video mode");
	}
}

void getDisplay() {
	checkInternalResChange();

	__frameStart = get_ticks_us();
	
	__disp = display_get();

	rdpqUpscalePrepareFB();
}

void _internalFlipBuffer() {
	if(__disp) {
#ifdef DEBUG_BENCHMARK
		drawFrameLens();
#endif
		executeUpscaleFB();
		display_show(__disp);
		__disp = NULL;
	}
}

void _internalWaitVsync() {
	uint64_t nextFrame = __frames + 1;
	
	assertf(__disp == NULL, "_internalWaitVsync(): disp is not NULL");
	
	__idleStart = get_ticks_us();
	while (nextFrame > __frames);
	uint64_t now = get_ticks_us();
	
	__frameLen = (now - __frameStart)/1000.0f;
	__frameIdle = (now - __idleStart)/1000.0f;
}

#define MAX_AUDIO_WAIT	1.0f

float getFrameLenMS() {
	return __frameLenMS;
}

float getAudioFrequency() {
	int freq = audio_get_frequency();
	
	if(!freq)
		return 44100.0f;
	return (float)freq;
}

void _internalWaitVsyncWithAudio() {
	float maxWait = 0, totalWait = 0, idleRest = 0;
	uint64_t 	nextFrame = __frames + 1;
	
	assertf(__disp == NULL, "_internalWaitVsync(): disp is not NULL");
	
	__idleStart = get_ticks_us();
	
	/*
	 * To achieve perfect sync, call #mixer_throttle every time a video frame
	 * was generated, and pass the maximum number of samples that the mixer is
	 * allowed to produce. Typically, you will want to pass the audio samplerate
	 * divided by the video framerate, which corresponds to the number of
	 * audio samples per video frame.
	 */
	
	// 44095 Hz on NTSC and 44099 Hz on PAL when asking for 44100
	idleRest = __frameLenMS - (__idleStart - __frameStart)/1000.0f;
	mixer_throttle(getAudioFrequency()/(1000.0f/__frameLenMS));
	
	while (nextFrame > __frames) {
		if(idleRest > MAX_AUDIO_WAIT) {
			uint64_t mixerStart = 0;
			
			mixerStart = get_ticks();
			
			mixer_try_play();
			
			float wait = TICKS_SINCE_MS(mixerStart);
			totalWait += wait;
			if(wait > maxWait)
				maxWait = wait;
			idleRest -= wait;
		}
	}
	
	uint64_t now = get_ticks_us();
	
	__frameLen = (now - __frameStart)/1000.0f;
	__frameIdle = idleRest;
}

void drawNoVsyncWithAudio() {
	_internalFlipBuffer();
	
	// Fill times since we have no data
	__frameLen = (get_ticks_us() - __frameStart)/1000.0f;
	__frameIdle = __frameLen;

	mixer_try_play();
}

void waitVsyncWithAudio() {
	_internalFlipBuffer();
	_internalWaitVsyncWithAudio();
}

void waitVsync() {
	_internalFlipBuffer();
	_internalWaitVsync();
}

/* Resolutions */

void initVideo() {
	__disp = NULL;
	__changeInternalRes = 0;
	__changeInternalBPP = 0;

	current_resolution = RESOLUTION_320x240;
	current_bitdepth = DEPTH_16_BPP;
	current_buffers = SUITE_NUM_BUFFERS;
	current_gamma = GAMMA_NONE;
	current_antialias = FILTERS_RESAMPLE;
	current_rdp_aa_filter = AA_NONE;
	enablePAL60 = 0;
	enablePAL288 = 0;
	__pendingPAL288 = -1;
	vMode = SUITE_NONE;
	
	__newInternalBPPChange = DEPTH_16_BPP;
	
	videoSet = 0;
	
	// Registered once, libDragon's callback list is not interrupt safe
	disable_interrupts();
	register_VI_handler(vblCallback);
	enable_interrupts();
}

// Converts between the 240/480 and 288/576 classes of a mode
resolution_t adjustResForPAL(resolution_t res, int pal288) {
	int is480Class = 0;
	
	if(res.height != 240 && res.height != 288 && 
		res.height != 480 && res.height != 576)
		return res;
	
	is480Class = res.height >= 480;
	if(isPAL && pal288)
		res.height = is480Class ? 576 : 288;
	else
		res.height = is480Class ? 480 : 240;
	return res;
}

/*
	VI filter selected in Options, mapped to libDragon presets per mode.
	libDragon asserts with no filtering for widths under 320 in 16 bit
	(NTSC VI bug, issue #66), those modes keep resample.
	Dedither and anti-alias could be added later for 3D tests.
*/
static filter_options_t getFilterForMode(int filter, resolution_t res, bitdepth_t bpp) {
	switch(filter) {
		case SUITE_FILTER_OFF:
			if(bpp == DEPTH_16_BPP && res.width < 320)
				return FILTERS_RESAMPLE;
			return FILTERS_DISABLED;
		default:
			return FILTERS_RESAMPLE;
	}
}

// Applied on the next frame, the display is initialized again
void applyVideoOptions() {
	__forceVideoReinit = 1;
}

// The selected filter can't be used in the current mode, resample is used
int isVIFilterAvailable() {
	if(viFilter == SUITE_FILTER_ON)
		return 1;
	return(getFilterForMode(viFilter, current_resolution, current_bitdepth) != FILTERS_RESAMPLE);
}

char *getVIFilterName(int filter) {
	switch(filter) {
		case SUITE_FILTER_OFF:
			return "Off";
		default:
			return "On";
	}
}

// display_init() asserts if a framebuffer can't be allocated, so we try them first
static int framebuffersFit(resolution_t res, bitdepth_t bpp, int buffers) {
	surface_t	test[3];
	int			count = 0, fit = 1;
	tex_format_t format = bpp == DEPTH_16_BPP ? FMT_RGBA16 : FMT_RGBA32;
	
	for(count = 0; count < buffers && count < 3; count++) {
		test[count] = surface_alloc(format, res.width, res.height);
		if(!test[count].buffer) {
			fit = 0;
			break;
		}
	}
	for(int i = 0; i < count; i++)
		surface_free(&test[i]);
	return fit;
}

void setVideoInternal(resolution_t newRes) {
	unsigned int oldPAL288 = enablePAL288;
	
	if(__pendingPAL288 != -1) {
		enablePAL288 = isPAL ? __pendingPAL288 : 0;
		__pendingPAL288 = -1;
	}
	
	newRes = adjustResForPAL(newRes, enablePAL288);
	
	if(vMode != SUITE_NONE && !__forceVideoReinit &&
		isSameRes(&newRes, &current_resolution, 1) &&
		current_bitdepth == __newInternalBPPChange)
		return;
	__forceVideoReinit = 0;
	
	if(videoSet) {
		// RDP must be done with all framebuffers before we free them
		rspq_wait();
		freeMenuFB();				// comment this one out to get "improper" resolution backgrounds for menu
		freeUpscaleFB();			// always, it would stay between the new framebuffers
		
		_internalWaitVsync();
		// display_close polls VI_V_CURRENT for line 2, the same line that
		// fires the VI interrupt. If the interrupt takes longer than a 
		// line it never sees it and hangs, so poll with interrupts off
		disable_interrupts();
		display_close();
		enable_interrupts();
		videoSet = 0;
	}

	if(isPAL) {
		if(enablePAL60)
			newRes.pal60 = 1;
		else
			newRes.pal60 = 0;
	}
	// Without enough memory we go back to the mode we just closed, it fits
	if(vMode != SUITE_NONE && !framebuffersFit(newRes, __newInternalBPPChange, current_buffers)) {
#ifdef DEBUG_BENCHMARK
		debugf("Not enough memory for %dx%d %dbpp, keeping %dx%d\n",
			(int)newRes.width, (int)newRes.height, __newInternalBPPChange == DEPTH_32_BPP ? 32 : 16,
			(int)current_resolution.width, (int)current_resolution.height);
#endif
		newRes = current_resolution;
		__newInternalBPPChange = current_bitdepth;
		enablePAL288 = oldPAL288;
		__videoModeFailed = 1;
	}
	
	current_resolution = newRes;
	current_bitdepth = __newInternalBPPChange;
	current_antialias = getFilterForMode(viFilter, current_resolution, current_bitdepth);
	
	display_init(current_resolution, current_bitdepth, current_buffers, current_gamma, current_antialias);
	
	if(isPAL && (current_resolution.height == 240 || current_resolution.height == 480))
		vi_set_borders((vi_borders_t){ .left = 0, .right = 0, .up = PAL_240_BORDER, .down = PAL_240_BORDER });
	
	// Frame length changes between progressive and interlaced modes
	__frameLenMS = 1000.0f / display_get_refresh_rate();
	
	vMode = videoModeToInt(&current_resolution);
	rdpq_init();
	setClearScreen();
	
	videoSet = 1;

#ifdef DEBUG_BENCHMARK
	resetIdle();
#endif
}

int is50Hz() {
	if(isPAL && !current_resolution.pal60)
		return 1;
	return 0;
}

void togglePAL60() {
	if(isPAL) {
		enablePAL60 = !enablePAL60;
		__newInternalResChange = current_resolution;
		__newInternalResChange.pal60 = enablePAL60;
		__changeInternalRes = 1;
	}
}

void togglePAL288() {
	if(!isPAL)
		return;
	if(__pendingPAL288 != -1)
		return;
	__pendingPAL288 = !enablePAL288;
	__newInternalResChange = adjustResForPAL(__changeInternalRes ? __newInternalResChange : current_resolution, __pendingPAL288);
	__changeInternalRes = 1;
}

void changeToH256onVBlank() {
	if(__changeInternalRes)
		return;
	if(current_resolution.height == 240) {
		if(current_resolution.width == 320)
			changeVMode(RESOLUTION_256x240);
	}
	
	if(current_resolution.height == 480) {
		if(current_resolution.width == 640)
			changeVMode(RESOLUTION_512x480);
	}
	
	if(current_resolution.height == 288) {
		if(current_resolution.width == 320)
			changeVMode(RESOLUTION_256x288);
	}
	
	if(current_resolution.height == 576) {
		if(current_resolution.width == 640)
			changeVMode(RESOLUTION_512x576);
	}
}

void changeToH320onVBlank() {
	if(__changeInternalRes)
		return;
	if(current_resolution.height == 240) {
		if(current_resolution.width == 256)
			changeVMode(RESOLUTION_320x240);
	}
	
	if(current_resolution.height == 480) {
		if(current_resolution.width == 512)
			changeVMode(RESOLUTION_640x480);
	}
	
	if(current_resolution.height == 288) {
		if(current_resolution.width == 256)
			changeVMode(RESOLUTION_320x288);
	}
	
	if(current_resolution.height == 576) {
		if(current_resolution.width == 512)
			changeVMode(RESOLUTION_640x576);
	}
}

void changeVMode(resolution_t newRes) {
	newRes = adjustResForPAL(newRes, __pendingPAL288 != -1 ? __pendingPAL288 : enablePAL288);
	if(!__changeInternalRes && isSameRes(&newRes, &current_resolution, 1))
		return;
	__newInternalResChange = newRes;
	__changeInternalRes = 1;
}

int isVMode256() {
	if(vMode == SUITE_256x240)
		return 1;
	if(vMode == SUITE_512x480)
		return 1;
	if(vMode == SUITE_256x288)
		return 1;
	if(vMode == SUITE_512x576)
		return 1;
	return 0;
}


int isResolution480Class(resolution_t *res) {
	int mode = videoModeToInt(res);
	if(mode == SUITE_640x480)
		return 1;
	if(mode == SUITE_512x480)
		return 1;
	if(mode == SUITE_640x576)
		return 1;
	if(mode == SUITE_512x576)
		return 1;
	return 0;
}

int isVMode480() {
	if(vMode == SUITE_640x480)
		return 1;
	if(vMode == SUITE_512x480)
		return 1;
	if(vMode == SUITE_640x576)
		return 1;
	if(vMode == SUITE_512x576)
		return 1;
	return 0;
}

int isSameRes(resolution_t *res1, const resolution_t *res2, int palCheck) {
	if(res1->width != res2->width)
		return 0;
	if(res1->height != res2->height)
		return 0;
	if(res1->interlaced != res2->interlaced)
		return 0;
	if(palCheck && res1->pal60 != res2->pal60)
		return 0;

	return 1;
}

int videoModeToInt(resolution_t *res) {
	if(isSameRes(res, &RESOLUTION_320x240, 0))
		return SUITE_320x240;
	if(isSameRes(res, &RESOLUTION_640x480, 0))
		return SUITE_640x480;
	if(isSameRes(res, &RESOLUTION_640x240, 0))
		return SUITE_512x240;
	if(isSameRes(res, &RESOLUTION_512x240, 0))
		return SUITE_512x240;
	if(isSameRes(res, &RESOLUTION_512x480, 0))
		return SUITE_512x480;
	if(isSameRes(res, &RESOLUTION_256x240, 0))
		return SUITE_256x240;
		
	if(isSameRes(res, &RESOLUTION_320x288, 0))
		return SUITE_320x288;
	if(isSameRes(res, &RESOLUTION_640x576, 0))
		return SUITE_640x576;
	if(isSameRes(res, &RESOLUTION_256x288, 0))
		return SUITE_256x288;
	if(isSameRes(res, &RESOLUTION_512x576, 0))
		return SUITE_512x576;
	return SUITE_NONE;
}

void getVideoModeStr(char *res, int shortdesc) {
	int vmode = videoModeToInt(&current_resolution);
	if(!shortdesc) {
		switch(vmode) {
			case SUITE_320x240:
				sprintf(res, "320x240p");
				break;		
			case SUITE_640x480:
				sprintf(res, "640x480i");
				break;
			case SUITE_256x240:
				sprintf(res, "256x240p");
				break;
			case SUITE_512x480:
				sprintf(res, "512x480i");
				break;
			
			case SUITE_320x288:
				sprintf(res, "320x288p");
				break;
			case SUITE_640x576:
				sprintf(res, "640x576i");
				break;
			case SUITE_256x288:
				sprintf(res, "256x288p");
				break;
			case SUITE_512x576:
				sprintf(res, "512x576i");
				break;
		}
	}
	else {
		switch(vmode) {
			case SUITE_320x240:
				sprintf(res, "[240p]");
				break;
			case SUITE_640x480:
				sprintf(res, "[480i]");
				break;
			case SUITE_256x240:
				sprintf(res, "[256]");
				break;
			case SUITE_512x480:
				sprintf(res, "[512]");
				break;
				
			case SUITE_320x288:
				sprintf(res, "[288]");
				break;
			case SUITE_640x576:
				sprintf(res, "[576i]");
				break;
			case SUITE_256x288:
				sprintf(res, "[256]");
				break;
			case SUITE_512x576:
				sprintf(res, "[512]");
				break;
		}
	}
}

void changeTo32BitDepthOnVBlank() {
	setToLowResIfNeeded();
	// 640x480/576 at 32 bits doesn't fit in 4MB, don't offer 480i/576i from the menu
	if(!hasMemExpansion())
		setMenuVideo(VIDEO_MENU_NEEDS_XP);
	if(current_bitdepth == DEPTH_32_BPP)
		return;
	__newInternalBPPChange = DEPTH_32_BPP;
	__changeInternalBPP = 1;
}

void changeTo16BitDepthOnVBlank() {
	if(current_bitdepth == DEPTH_16_BPP)
		return;
	__newInternalBPPChange = DEPTH_16_BPP;
	__changeInternalBPP = 1;
	setMenuVideo(VIDEO_MENU_ENABLED);
	resetResIfNeeded();
}

