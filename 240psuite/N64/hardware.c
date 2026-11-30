/* 
 * 240p Test Suite for Nintendo 64
 * Copyright (C)2024 Artemio Urbina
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
 #include "hardware.h"
 #include "menu.h"
 #include "font.h"
 
/*
CRC 32 based on work by Christopher Baker <https://christopherbaker.net>
*/

uint32_t _state = ~0L;

static const uint32_t crc32_table[] = {
	0x00000000, 0x1db71064, 0x3b6e20c8, 0x26d930ac,
	0x76dc4190, 0x6b6b51f4, 0x4db26158, 0x5005713c,
	0xedb88320, 0xf00f9344, 0xd6d6a3e8, 0xcb61b38c,
	0x9b64c2b0, 0x86d3d2d4, 0xa00ae278, 0xbdbdf21c
};


void CRC32_reset() {
	_state = ~0L;
}


void CRC32_update(uint8_t data) {
	uint8_t tbl_idx = 0;

	tbl_idx = _state ^ (data >> (0 * 4));
	_state = (*(uint32_t*)(crc32_table + (tbl_idx & 0x0f)) ^ (_state >> 4));
	tbl_idx = _state ^ (data >> (1 * 4));
	_state = (*(uint32_t*)(crc32_table + (tbl_idx & 0x0f)) ^ (_state >> 4));
}


uint32_t CRC32_finalize() {
	return ~_state;
}

/**********************************/

uint32_t calculateCRC(uint8_t *data, uint32_t size) {
	uint32_t i = 0;
	
	CRC32_reset();
	for(i = 0; i < size; i++)
		CRC32_update(data[i]);
	return CRC32_finalize();
}

#define VISIBLE_HORZ	16
#define VISIBLE_VERT	27
#define CHARS_PER_BYTE	2
#define PAGE_SIZE		(VISIBLE_HORZ*VISIBLE_VERT)

#define ADDR_JUMP		0x4000
#define ADDR_JUMP_BIG	0x100000

#define BUFFER_SIZE 128

// start of code, set by n64.ld
extern char __text_start[];

#define MEM_RDRAM		0		// read through the uncached segment
#define MEM_PI			1		// cartridge, read with io_read() so PI DMA is not disturbed

typedef struct memLocation_st {
	char		*name;
	uint32_t	jump;		// physical address A jumps to
	uint32_t	start;		// the area the D-pad and L/R move in
	uint32_t	end;
	int			type;
} memLocation;

// RSP memory and the cartridge only allow 32 bit reads, so everything is read in words
uint32_t readMemWord(memLocation *loc, uint32_t phys) {
	if(loc->type == MEM_PI)
		return io_read(phys);
	return *(volatile uint32_t*)(0xA0000000 | phys);
}

void drawMemoryViewer(void *startAddress) {
	int 			done = 0, ascii = 0, locpos = 0, docrc = 0, numLocations = 0;
	uint32_t		address = 0, crc = 0, offset = fh;
	uint32_t		ramEnd = get_memory_size();
	uint8_t			page[PAGE_SIZE];
	char 			buffer[BUFFER_SIZE];
	memLocation		locations[8];
	memLocation		*loc = NULL;
	joypad_buttons_t keys;
	
	// RAM ones share the whole RDRAM range
	locations[numLocations++] = (memLocation){ "RDRAM", 0x00000000, 0x00000000, ramEnd, MEM_RDRAM };
	locations[numLocations++] = (memLocation){ "Suite code", PhysicalAddr(__text_start), 0x00000000, ramEnd, MEM_RDRAM };
	locations[numLocations++] = (memLocation){ "Heap", PhysicalAddr(__bss_end), 0x00000000, ramEnd, MEM_RDRAM };
	if(hasMemExpansion())
		locations[numLocations++] = (memLocation){ "Exp. Pak", 0x00400000, 0x00000000, ramEnd, MEM_RDRAM };
	locations[numLocations++] = (memLocation){ "Cart ROM", 0x10000000, 0x10000000, 0x14000000, MEM_PI };
	locations[numLocations++] = (memLocation){ "RSP DMEM/IMEM", 0x04000000, 0x04000000, 0x04002000, MEM_RDRAM };
	locations[numLocations++] = (memLocation){ "VI registers", 0x04400000, 0x04400000, 0x04400038, MEM_RDRAM };
	
	loc = &locations[0];
	address = loc->jump;
	if(startAddress)
		address = PhysicalAddr(startAddress);
	
	while(!done) {
		int 	i = 0, j = 0;
		
		getDisplay();

		setClearScreen();
		rdpqStart();
		rdpqEnd();
		
		// read the page once, as words
		memset(page, 0, PAGE_SIZE);
		for(i = 0; i < PAGE_SIZE; i += 4) {
			uint32_t word = 0;
			
			if(address + i >= loc->end)
				break;
			word = readMemWord(loc, address + i);
			page[i] = word >> 24;
			page[i+1] = word >> 16;
			page[i+2] = word >> 8;
			page[i+3] = word;
		}
		
		if(docrc)
			crc = calculateCRC(page, PAGE_SIZE);
	
		drawString(4*fw, 0, 0xff, 0xff, 0x00, loc->name);
		
		sprintf(buffer, "%08lX", address);
		drawString((VISIBLE_HORZ-2)*2*fw, 0, 0x00, 0xff, 0x00, buffer);
		
		sprintf(buffer, "%08lX", address + PAGE_SIZE < loc->end ? address + PAGE_SIZE : loc->end);
		drawString((VISIBLE_HORZ-2)*2*fw, (VISIBLE_VERT)*fhR+fh, 0x00, 0xff, 0x00, buffer);

		if(docrc) {
			sprintf(buffer, "Screen CRC: %08lX", crc);
			drawStringS(4*fw, (VISIBLE_VERT)*fhR+fh, 0xff, 0xff, 0x00, buffer);		
		}
		
		for(i = 0; i < VISIBLE_VERT; i++) {
			// rows past the end of a small area like the VI registers stay empty
			if(address + i*VISIBLE_HORZ >= loc->end)
				break;
			
			if(ascii)
				memset(buffer, 32, sizeof(char)*BUFFER_SIZE);
			
			for(j = 0; j < VISIBLE_HORZ; j++) {
				if(!ascii)
					sprintf(buffer+j*CHARS_PER_BYTE, "%02X", page[i*VISIBLE_HORZ+j]);
				else {
					uint16_t c;
					
					c = page[i*VISIBLE_HORZ+j];
					if(c >= 32 && c <= 126)			// ASCII range
						buffer[j*CHARS_PER_BYTE+1] = c;
				}
			}
			// In order to have ASCII values aligned when toggling, we use the default width here
			useReducedWidthSpace(0);
			drawString(offset*3, offset+i*fhR, 0xff, 0xff, 0xff, buffer);
			useReducedWidthSpace(1);
		}
		checkMenu(MEMORYHELP, NULL);
		
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
	
		checkStart(keys);
		
		if(keys.d_left)
			address = address >= loc->start + PAGE_SIZE ? address - PAGE_SIZE : loc->start;
		if(keys.d_right)
			address += PAGE_SIZE;
		if(keys.d_up)
			address = address >= loc->start + ADDR_JUMP ? address - ADDR_JUMP : loc->start;
		if(keys.d_down)
			address += ADDR_JUMP;
		if(keys.l)
			address = address >= loc->start + ADDR_JUMP_BIG ? address - ADDR_JUMP_BIG : loc->start;
		if(keys.r)
			address += ADDR_JUMP_BIG;
		
		if(address + PAGE_SIZE > loc->end)
			address = loc->end > loc->start + PAGE_SIZE ? loc->end - PAGE_SIZE : loc->start;
		
		if(keys.b)
			done =	1;
			
		if(keys.a)  {
			locpos ++;
			if(locpos == numLocations)
				locpos = 0;
			loc = &locations[locpos];
			address = loc->jump & ~0xF;
		}
			
		if(keys.c_left)
			ascii =	!ascii;
			
		if(keys.c_right)
			docrc =	!docrc;
	}
}

void drawButtonAt(int press, int x, int y, int r, int g, int b, char *text) {
	drawStringS(x, y, press ? 0xff : r, press ? 0xff : g, press ? 0xff : b, text);
}

void getPortDescription(joypad_port_t port, char *str) {
	char *device = NULL, *accessory = NULL;
	
	if(!joypad_is_connected(port)) {
		sprintf(str, "P%d: empty", port+1);
		return;
	}
	
	switch(joypad_get_style(port)) {
		case JOYPAD_STYLE_N64:
			device = "N64";
			break;
		case JOYPAD_STYLE_GCN:
			device = "GC";
			break;
		case JOYPAD_STYLE_MOUSE:
			device = "Mouse";
			break;
		default: {
			// not a pad: joybus keeps the last identifier it read for the port
			joybus_identifier_t id = joybus_get_identifier(port, NULL);
			
			switch(id) {
				case JOYBUS_IDENTIFIER_N64_VOICE_RECOGNITION:
					device = "VRU";
					break;
				case JOYBUS_IDENTIFIER_N64_RANDNET_KEYBOARD:
					device = "Keyboard";
					break;
				default:
					sprintf(str, "P%d: ID %04X", port+1, id);
					return;
			}
			break;
		}
	}
	
	switch(joypad_get_accessory_type(port)) {
		case JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK:
			accessory = "C.Pak";
			break;
		case JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK:
			accessory = "Rumble";
			break;
		case JOYPAD_ACCESSORY_TYPE_TRANSFER_PAK:
			accessory = "T.Pak";
			break;
		case JOYPAD_ACCESSORY_TYPE_BIO_SENSOR:
			accessory = "Bio";
			break;
		case JOYPAD_ACCESSORY_TYPE_SNAP_STATION:
			accessory = "Snap";
			break;
		case JOYPAD_ACCESSORY_TYPE_UNKNOWN:
			accessory = "?";
			break;
		default:
			accessory = NULL;
			break;
	}
	
	if(accessory)
		sprintf(str, "P%d: %s %s", port+1, device, accessory);
	else
		sprintf(str, "P%d: %s", port+1, device);
}

/*
 L         R
      Z     U
 U         L R
L R   S  A  D
 D        B
     255  
   255 255
     255
*/

void drawControllerAtCoord(int controller, int x, int y) {
	char buffer[5], desc[20];
	joypad_port_t port = (joypad_port_t)(controller - 1);
	joypad_inputs_t pad_inputs;
	joypad_buttons_t pad_held;
	int analog_x, analog_y;
	
	switch(controller) {
		case 1:
			pad_inputs = joypad_get_inputs(JOYPAD_PORT_1);
			pad_held = joypad_get_buttons_held(JOYPAD_PORT_1);
			break;
		case 2:
			pad_inputs = joypad_get_inputs(JOYPAD_PORT_2);
			pad_held = joypad_get_buttons_held(JOYPAD_PORT_2);
			break;
		case 3:
			pad_inputs = joypad_get_inputs(JOYPAD_PORT_3);
			pad_held = joypad_get_buttons_held(JOYPAD_PORT_3);
			break;
		case 4:
			pad_inputs = joypad_get_inputs(JOYPAD_PORT_4);
			pad_held = joypad_get_buttons_held(JOYPAD_PORT_4);
			break;
		default:
			return;
	}
	
	getPortDescription(port, desc);
	if(!joypad_is_connected(port)) {
		drawStringS(x, y + 8*fh, 0x80, 0x80, 0x80, desc);
		return;
	}
	drawStringS(x, y + 8*fh, 0x00, 0xff, 0xff, desc);
	
	drawButtonAt(pad_held.l, 		x + 1*fw, y, 114, 119, 128, "L");
	drawButtonAt(pad_held.r, 		x + 11*fw, y, 114, 119, 128, "R");
	y += fh;
	
	drawButtonAt(pad_held.z, 		x + 6*fw, y, 114, 119, 128, "Z");
	drawButtonAt(pad_held.c_up, 	x + 12*fw, y, 238, 178, 0, "U");
	y += fh;
	
	drawButtonAt(pad_held.d_up, 	x + 1*fw, y, 114, 119, 128, "U");
	drawButtonAt(pad_held.c_left, 	x + 11*fw, y, 238, 178, 0, "L");
	drawButtonAt(pad_held.c_right, 	x + 13*fw, y, 238, 178, 0, "R");
	y += fh;
	
	drawButtonAt(pad_held.d_left, 	x, y, 114, 119, 128, "L");
	drawButtonAt(pad_held.d_right, 	x + 2*fw, y, 114, 119, 128, "R");
	drawButtonAt(pad_held.start, 	x + 6*fw, y, 255, 69, 68, "S");
	drawButtonAt(pad_held.b, 		x + 9*fw, y, 0, 137, 92, "B");
	drawButtonAt(pad_held.c_down, 	x + 12*fw, y, 238, 178, 0, "D");
	y += fh;
	
	drawButtonAt(pad_held.d_down, 	x + 1*fw, y, 114, 119, 128, "D");
	drawButtonAt(pad_held.a, 		x + 10*fw, y, 0, 62, 162, "A");
	y += fh;
	
	analog_x = pad_inputs.stick_x;
	analog_y = pad_inputs.stick_y;
	
	sprintf(buffer, "%03d", analog_y > 0 ? analog_y : 0);
	drawButtonAt(analog_y > 0, 	x + 5*fw, y, 185, 193, 216, buffer);
	y += fh;
	
	sprintf(buffer, "%03d", analog_x < 0 ? -1*analog_x : 0);
	drawButtonAt(analog_x < 0, 	x + 3*fw, y, 185, 193, 216, buffer);
	sprintf(buffer, "%03d", analog_x > 0 ? analog_x : 0);
	drawButtonAt(analog_x > 0, 	x + 7*fw, y, 185, 193, 216, buffer);
	y += fh;
	
	sprintf(buffer, "%03d", analog_y < 0 ? -1*analog_y : 0);
	drawButtonAt(analog_y < 0, 	x + 5*fw, y, 185, 193, 216, buffer);
}

char num = 0;

void drawControllerTest() {
	int end = 0, i = 0;
	int rumbling[JOYPAD_PORT_COUNT] = { 0, 0, 0, 0 };
	image *back = NULL;
	joypad_buttons_t pad_held;
	char buffer[25];
#ifdef SOAK_TEST
	int soakFrames = 0;
#endif

	num++;
	if(num > 2)
		num = 1;
	sprintf(buffer, "rom:/controller%d.sprite", num % 9);
	back = loadImage(buffer);
	if(!back)
		return;
	
	changeTo32BitDepthOnVBlank();
		
	while(!end) {
		getDisplay();

		rdpqStart();
		
		rdpqClearScreen();
		rdpqDrawImage(back);
		rdpqEnd();
		
		drawStringC(15, 0x00, 0xff, 0x00, "Controller Test");
		drawStringC(25, 0xFF, 0xff, 0x00, "Left+Start in controller 1 to exit");

		for(i = 0; i < JOYPAD_PORT_COUNT; i++) {
			if(joypad_get_rumble_supported((joypad_port_t)i)) {
				drawStringC(222, 0xAA, 0xAA, 0xAA, "Hold Z+A to rumble");
				break;
			}
		}
		drawControllerAtCoord(1, 30, 40);
		drawControllerAtCoord(2, 170, 40);
		
		drawControllerAtCoord(3, 30, 40+9*fh);
		drawControllerAtCoord(4, 170, 40+9*fh);
		waitVsync();
		
		joypad_poll();
		
		// Z+A rumbles
		for(i = 0; i < JOYPAD_PORT_COUNT; i++) {
			joypad_buttons_t held = joypad_get_buttons_held((joypad_port_t)i);
			int rumble = held.z && held.a && joypad_get_rumble_supported((joypad_port_t)i);
			
			if(rumble != rumbling[i]) {
				joypad_set_rumble_active((joypad_port_t)i, rumble);
				rumbling[i] = rumble;
			}
		}
		
		pad_held = joypad_get_buttons_held(JOYPAD_PORT_1);
		
		if(pad_held.start && pad_held.d_left)
			end = 1;
#ifdef SOAK_TEST
		// random input can't hold Left+Start, leave after ~5 seconds
		if(randomInput && ++soakFrames > 300)
			end = 1;
#endif
	}
	
	for(i = 0; i < JOYPAD_PORT_COUNT; i++) {
		if(rumbling[i])
			joypad_set_rumble_active((joypad_port_t)i, false);
	}
	
	freeImage(&back);
	changeTo16BitDepthOnVBlank();
}

#define SYSINFO_VALUE_X	96		// after the label column

void drawSysInfoLine(int x, int y, char *label, char *value) {
	drawStringS(x, y, 0x00, 0xff, 0x00, label);
	drawStringS(x + SYSINFO_VALUE_X, y, 0xff, 0xff, 0xff, value);
}

void drawSystemInfo() {
	int 			end = 0, i = 0, x = 0, y = 0, hasVersion = 0;
	image			*back = NULL;
	char 			buffer[60], desc[20];
	eeprom_type_t	eeprom = EEPROM_NONE;
	reset_type_t	reset = RESET_COLD;
	sys_version_t	version;
	heap_stats_t	stats;
	joypad_buttons_t keys;
	
	memset(&version, 0, sizeof(sys_version_t));
	hasVersion = sys_get_version(&version);
	eeprom = eeprom_present();
	reset = sys_reset_type();
	
	back = loadImage("rom:/help.sprite");
	if(!back)
		return;
	back->center = 1;
	
	while(!end) {
		getDisplay();

		rdpqStart();
		rdpqClearScreen();
		rdpqDrawImage(back);
		rdpqEnd();
		
		x = back->x + 32;
		y = back->y + 17;
		if(enablePAL288)
			y -= OFFSET_288P;
		
		drawStringC(y, 0xff, 0xff, 0xff, "System Information");
		y += 2*fh;
		
		drawSysInfoLine(x, y, "Console:", sys_bbplayer() ? "iQue Player" : "Nintendo 64"); y += fh;
		
		switch(get_tv_type()) {
			case TV_NTSC:
				sprintf(buffer, "NTSC");
				break;
			case TV_PAL:
				sprintf(buffer, "PAL");
				break;
			case TV_MPAL:
				sprintf(buffer, "MPAL");
				break;
			default:
				sprintf(buffer, "Unknown");
				break;
		}
		drawSysInfoLine(x, y, "TV Type:", buffer); y += fh;
		
		sprintf(buffer, "%d MB%s", get_memory_size()/0x100000, hasMemExpansion() ? " (Exp. Pak)" : "");
		drawSysInfoLine(x, y, "RDRAM:", buffer); y += fh;
		
		sys_get_heap_stats(&stats);
		sprintf(buffer, "%d of %d KB used", stats.used/1024, stats.total/1024);
		drawSysInfoLine(x, y, "Heap:", buffer); y += fh;
		
		drawSysInfoLine(x, y, "Reset:", reset == RESET_WARM ? "Warm (reset button)" : "Cold (power on)"); y += 2*fh;
		
		getVideoModeStr(desc, 0);
		sprintf(buffer, "%s %d bit", desc, current_bitdepth == DEPTH_32_BPP ? 32 : 16);
		drawSysInfoLine(x, y, "Video:", buffer); y += fh;
		
		sprintf(buffer, "%0.3f Hz", display_get_refresh_rate());
		drawSysInfoLine(x, y, "Refresh:", buffer); y += fh;
		
		switch(eeprom) {
			case EEPROM_4K:
				sprintf(buffer, "EEPROM 4 Kbit");
				break;
			case EEPROM_16K:
				sprintf(buffer, "EEPROM 16 Kbit");
				break;
			default:
				sprintf(buffer, "No EEPROM");
				break;
		}
		drawSysInfoLine(x, y, "Cart Save:", buffer); y += 2*fh;
		
		for(i = 0; i < JOYPAD_PORT_COUNT; i++) {
			getPortDescription((joypad_port_t)i, desc);
			drawSysInfoLine(x, y, i == 0 ? "Controllers:" : "", desc); y += fh;
		}
		y += fh;
		
		sprintf(buffer, "%s %s", VERSION_NUMBER, VERSION_DATE);
		drawSysInfoLine(x, y, "Suite:", buffer); y += fh;
		
		if(hasVersion) {
			version.hash[7] = '\0';
			sprintf(buffer, "%s %s%s", version.branch, version.hash, version.dirty ? "*" : "");
			drawSysInfoLine(x, y, "libdragon:", buffer); y += fh;
			drawSysInfoLine(x, y, "", version.commit_date);
		}
		else
			drawSysInfoLine(x, y, "libdragon:", "unknown");
		
		checkMenu(SYSINFOHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if(keys.b)
			end = 1;
	}
	freeImage(&back);
}

#define NUM_PHOTOS		4
#define PHOTO_INFO_FRAMES	30

void drawPhotoViewer() {
	int 			end = 0, photo = 0, reload = 1, info = PHOTO_INFO_FRAMES;
	image 			*back = NULL;
	char 			buffer[30];
	char			*photos[NUM_PHOTOS] = {	"rom:/controller1.sprite",
											"rom:/controller2.sprite",
											"rom:/credits1.sprite",
											"rom:/credits2.sprite" };
	joypad_buttons_t keys;
	
	changeTo32BitDepthOnVBlank();
	while(!end) {
		if(reload) {
			freeImage(&back);
			back = loadImage(photos[photo]);
			if(!back)
				break;
			reload = 0;
		}
		
		getDisplay();

		rdpqStart();
		rdpqClearScreen();
		rdpqDrawImage(back);
		rdpqEnd();
		
		if(info) {
			sprintf(buffer, "Photo %d/%d", photo + 1, NUM_PHOTOS);
			drawStringCB(222, 0xaa, 0xaa, 0xaa, buffer);
			info--;
		}
		
		checkMenu(PHOTOSHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if(keys.b)
			end = 1;	
		
		if(keys.d_right || keys.r || keys.a) {
			photo = (photo + 1) % NUM_PHOTOS;
			reload = 1;
			info = PHOTO_INFO_FRAMES;
		}
		
		if(keys.d_left || keys.l) {
			photo = (photo + NUM_PHOTOS - 1) % NUM_PHOTOS;
			reload = 1;
			info = PHOTO_INFO_FRAMES;
		}
		
		if(keys.c_down)
			info = info ? 0 : PHOTO_INFO_FRAMES;
	}
	
	freeImage(&back);
	changeTo16BitDepthOnVBlank();
}
