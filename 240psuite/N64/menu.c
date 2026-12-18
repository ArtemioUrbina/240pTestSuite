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
#include "video.h"
#include "font.h"
#include "image.h"
#include "controller.h"
#include "menu.h"

int showMenuSet = 0;
int __isUnsupportedHighRes = 0;
int enableVideoOption = VIDEO_MENU_ENABLED;

void checkMenu(char *help, int *reload) {
	if(showMenuSet)	{
		int return256 = 0;
		
		if(isVMode256()) {
			changeToH320onVBlank();
			return256 = 1;
		}
		
		helpData = help;
		showMenu();
		
		if(return256) {
			changeToH256onVBlank();
			return256 = 0;
		}
		
		if(reload)
			*reload = 1;
		showMenuSet = 0;
	}
}

void checkStart(joypad_buttons_t keys) {
	if(keys.start) {
		showMenuSet = 1;
	}
}

void setMenuVideo(int showVideoOption) {
	enableVideoOption = showVideoOption;
}

void showMenu() {	
	int end = 0, sel = 1;
	image *menu = NULL;
	joypad_buttons_t keys;
	
	copyMenuFB();
	drawNoVsyncWithAudio();
	
	darkenMenuFB(0x30);
	
	menu = loadImage("rom:/menu.sprite");
	if(!menu) {
		freeMenuFB();
		return;
	}
	menu->center = 1;
	
	while(!end) {
		char str[20];
		int c = 1, x, y;
		int r = 0xFF, g = 0xFF, b = 0xFF;
		
		getDisplay();

		drawMenuFB();
		
		rdpqStart();
		rdpqDrawImage(menu);
		rdpqEnd();
		
		y = menu->y+8;
		if(enablePAL288)
			y -= OFFSET_288P;
		drawStringC(y, 0x00, 0xff, 0x00, VERSION_NUMBER);
		
		x = menu->x+16;
		y = menu->y+20;
		if(enablePAL288)
			y -= OFFSET_288P;
		
		drawStringS(x, y, r, sel == c ? 0 : g, sel == c ? 0 : b, "Help"); y += fh; c++;
		sprintf(str, "Video");
		getVideoModeStr(str+5, 1);
		if(enableVideoOption == VIDEO_MENU_ENABLED) {
			drawStringS(x, y, r, sel == c ? 0 : g, sel == c ? 0 : b, str); y += fh; c++;
		}
		else {
			drawStringS(x, y, sel == c ? 0xff:0x98, sel == c ? 0xaa:0x98, sel == c ? 0xaa:0x98, str); y += fh; c++;
		}

		drawStringS(x, y, r, sel == c ? 0 : g, sel == c ? 0 : b, "Options"); y += fh; c++;
		drawStringS(x, y, r, sel == c ? 0 : g, sel == c ? 0 : b, "Credits"); y += 2*fh; c++;
		drawStringS(x, y, r, sel == c ? 0 : g, sel == c ? 0 : b, "Close"); 
		
		if(sel == 2 && enableVideoOption != VIDEO_MENU_ENABLED) {
			// just below the menu box, over the pattern, so it gets a black background
			y = menu->y + (menu->tiles ? menu->tiles->height : 100) + 4;
			if(enablePAL288)
				y -= OFFSET_288P;
			drawStringCB(y, 0xff, 0xff, 0xff, enableVideoOption == VIDEO_MENU_NEEDS_XP ?
				"Needs the Expansion Pak" : "Set by this screen");
		}
		
		drawNoVsyncWithAudio();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		if(keys.d_up)
			sel--;

		if(keys.d_down)
			sel++;
		
		if(sel > c)
			sel = 1;
		if(sel < 1)
			sel = c;
		
		if(keys.b || keys.start)
			end = 1;
		if(keys.a) {
			switch(sel)	{
				case 1:
					helpWindow(helpData);
					break;
				case 2:
					if(enableVideoOption == VIDEO_MENU_ENABLED)
						selectVideoMode(1);
					break;
				case 3:
					selectOptions(1);
					break;
				case 4:
					drawCredits(1);
					break;
				case 5:
					end = 1;
					break;
			}
			if(!hasMenuFB())
				setClearScreen();
		}
	}
	
	freeMenuFB();
	freeImage(&menu);	
}

void selectVideoMode(int useBack) {
	resolution_t 	oldVmode = current_resolution;
	int 			sel = 1, close = 0;
	image	 		*back = NULL;
	char 			buffer[40];
	joypad_buttons_t keys;
	
	back = loadImage("rom:/help.sprite");
	if(!back)
		return;
	back->center = 1;
	
	sel = isVMode480() ? 2 : 1;
	while(!close) {		
		int     r = 0xff;
		int     g = 0xff;
		int     b = 0xff;
		int   	c = 1, x, y;
				
		getDisplay();

		if(useBack)
			drawMenuFB();
		rdpqStart();
		rdpqDrawImage(back);
		rdpqEnd();

		x = back->x + 48;
		y = back->y + 17;
		
		if(enablePAL288)
			y -= OFFSET_288P;
		
		drawStringC(y, 0xff, 0xff, 0xff, "240p Test Suite Video Modes");
		if(current_bitdepth == DEPTH_32_BPP)
			drawStringS(x+160, y+fh, 0xff, 0xff, 0x00, "32 Bit Mode");
		y += 6*fh; 
		
		drawStringC(y, 0x00, 0xff, 0x00, "Please select the desired mode"); y += 2*fh; 
			
		drawStringS(x - 10, y + (isVMode480() ? fh : 0), 0x00, 0xff, 0x00, ">"); 
		
		drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, enablePAL288 ? "288p" : "240p"); y += fh; c++;
		drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, enablePAL288 ? "576i mixed 480/240 assets" : "480i mixed 480/240 assets"); y += fh; c++;				
		
		y += fh;
		sprintf(buffer, "Enable PAL 288p/576i: %s", enablePAL288 ? "yes" : "no");
		if(isPAL) {
			drawStringS(x, y, 0x00, 0xff, 0x00, "PAL Options"); y += fh; 
			drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, buffer); y += fh; c++;
		}
		else {
			drawStringS(x, y, 0x22, 0x44, 0x22, "PAL Options"); y += fh; 
			drawStringS(x, y, sel == c ? 0x77 : 0xAA, sel == c ? 0x77 : 0xAA, sel == c ? 0x77 : 0xAA, buffer); y += fh; c++;
		}
		
		/* PAL60 is disabled in libdragon preview 
		y += fh;
		sprintf(buffer, "Enable PAL 60: %s", current_resolution.pal60 ? "yes" : "no");
		if(isPAL) {
			drawStringS(x, y, 0x00, 0xff, 0x00, "PAL Options"); y += fh; 
			drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, buffer); y += fh; c++;
		}
		else {
			drawStringS(x, y, 0x22, 0x44, 0x22, "PAL Options"); y += fh; 
			drawStringS(x, y, sel == c ? 0x77 : 0xAA, sel == c ? 0x77 : 0xAA, sel == c ? 0x77 : 0xAA, buffer); y += fh; c++;
		}
		*/

		y += fh/2;
			
		drawStringS(x, y + fh, r-0x40, sel == c ? 0 : g, sel == c ? 0 : b, "Back to Main Menu"); 		
		
		if(isPAL && sel == 3) {
			y += fh/2;
			drawStringC(y + 2*fh, r-0x30, g-0x30, b-0x30, "240p patterns are centered");
		}
		
		drawStringC(back->y+216-(enablePAL288 ? OFFSET_288P : 0), r, g, b, "Press START for help");
	
		drawNoVsyncWithAudio();

		joypad_poll();
		keys = controllerButtonsDown();
		
		if(keys.d_up) {
		    sel --;
		    if(sel < 1)
			    sel = c;		
	    }
	    
	    if(keys.d_down) {
		    sel ++;
		    if(sel > c)
			    sel = 1;	
	    }	

		if(keys.start) {
			char *oldHelp = helpData;
			
			helpWindow(VIDEOHELP);
			helpData = oldHelp;
		}		
			
		if(keys.b)
			close = 1;	
	
		if(keys.a) {     
			switch(sel)	{			
				case 1:						
					changeVMode(RESOLUTION_320x240);
					__isUnsupportedHighRes = 0;	// the user picked a mode, don't restore on exit
					break;
				case 2:
					changeVMode(RESOLUTION_640x480);
					__isUnsupportedHighRes = 0;
					break;
				case 3:
					if(isPAL)
						togglePAL288();
					break;
				case 4:
					close = 1;
					break;
				default:
					break;
			}
		}		
	}
	freeImage(&back);
	if(!isSameRes(&oldVmode, &current_resolution, 1))
		setClearScreen();
	if(!hasMenuFB())
		setClearScreen();
}

void selectOptions(int useBack) {
	int 			sel = 1, close = 0;
	image	 		*back = NULL;
	char 			buffer[40];
	joypad_buttons_t keys;
	
	back = loadImage("rom:/help.sprite");
	if(!back)
		return;
	back->center = 1;
	
	while(!close) {		
		int     r = 0xff;
		int     g = 0xff;
		int     b = 0xff;
		int   	c = 1, x, y;
				
		getDisplay();

		if(useBack)
			drawMenuFB();
		rdpqStart();
		rdpqDrawImage(back);
		rdpqEnd();

		x = back->x + 40;
		y = back->y + 17;
		
		if(enablePAL288)
			y -= OFFSET_288P;
		
		drawStringC(y, 0xff, 0xff, 0xff, "240p Test Suite Options");
		y += 4*fh; 
		
		drawStringS(x, y, 0x00, 0xff, 0x00, "Video Options"); y += fh; 
		
		sprintf(buffer, "Horizontal Filter: %s", getVIFilterName(viFilter));
		drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, buffer); y += fh; c++;
		
		y += fh;
		if(isPAL) {
			drawStringS(x, y, 0x00, 0xff, 0x00, "PAL Options"); y += fh; 
			sprintf(buffer, "Enable PAL Background: %s", enablePALBG ? "yes" : "no");
			drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, buffer); y += fh; c++;
			sprintf(buffer, "Change PAL Background: [%X,%X,%X]", palBackR, palBackG, palBackB);
			drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, buffer); y += fh; c++;
		}
		else {
			drawStringS(x, y, 0x22, 0x44, 0x22, "PAL Options"); y += fh; 
			sprintf(buffer, "Enable PAL Background: %s", enablePALBG ? "yes" : "no");
			drawStringS(x, y, sel == c ? 0x77 : 0xAA, sel == c ? 0x77 : 0xAA, sel == c ? 0x77 : 0xAA, buffer); y += fh; c++;
			sprintf(buffer, "Change PAL Background: [%X,%X,%X]", palBackR, palBackG, palBackB);
			drawStringS(x, y, sel == c ? 0x77 : 0xAA, sel == c ? 0x77 : 0xAA, sel == c ? 0x77 : 0xAA, buffer); y += fh; c++;
		}

		y += fh/2;
			
		drawStringS(x, y + fh, r-0x40, sel == c ? 0 : g, sel == c ? 0 : b, "Back to Main Menu"); 		
		
		y += fh/2;
		if(sel == 1 && !isVIFilterAvailable())
			drawStringC(y + 2*fh, r-0x30, g-0x30, b-0x30, "Not available in this mode");
		if(isPAL && !enablePAL288 && (sel == 2 || sel == 3))
			drawStringC(y + 2*fh, r-0x30, g-0x30, b-0x30, "Only used in 288p and 576i");
		
		drawStringC(back->y+216-(enablePAL288 ? OFFSET_288P : 0), r, g, b, "Press START for help");
	
		drawNoVsyncWithAudio();

		joypad_poll();
		keys = controllerButtonsDown();
		
		if(keys.d_up) {
		    sel --;
		    if(sel < 1)
			    sel = c;		
	    }
	    
	    if(keys.d_down) {
		    sel ++;
		    if(sel > c)
			    sel = 1;	
	    }	

		if(keys.start) {
			char *oldHelp = helpData;
			
			helpWindow(OPTIONSHELP);
			helpData = oldHelp;
		}		
			
		if(keys.b)
			close = 1;	
	
		if(keys.a) {     
			switch(sel)	{			
				case 1:
					viFilter = (viFilter + 1) % SUITE_FILTER_COUNT;
					applyVideoOptions();
					break;
				case 2:
					if(isPAL)
						enablePALBG = !enablePALBG;
					break;
				case 3:
					if(isPAL)
						changePALBackgroundColor(useBack);
					break;
				case 4:
					close = 1;
					break;
				default:
					break;
			}
		}		
	}
	freeImage(&back);
	if(!hasMenuFB())
		setClearScreen();
}

void changePALBackgroundColor(int useBack) {
	int 			sel = 1, close = 0;
	image	 		*back = NULL;
	char 			color[40];
	joypad_buttons_t keys, keysHeld;
	
	back = loadImage("rom:/help.sprite");
	if(!back)
		return;
	back->center = 1;
	
	while(!close) {		
		int     r = 0xff;
		int     g = 0xff;
		int     b = 0xff;
		int   	c = 1, x, y, *current = NULL;
				
		getDisplay();

		if(useBack)
			drawMenuFB();
		rdpqStart();
		rdpqDrawImage(back);
		// Color sample with a black border, rectangles have no 288 offset
		rdpqDrawRectangle(back->x+199, back->y+89, back->x+221, back->y+111, 0, 0, 0);
		rdpqDrawRectangle(back->x+200, back->y+90, back->x+220, back->y+110, palBackR, palBackG, palBackB);
		rdpqEnd();

		x = back->x + 80;
		y = back->y + 70;
		
		if(enablePAL288)
			y -= OFFSET_288P;
		
		drawStringC(y, 0x00, 0xff, 0x00, "PAL Background Color"); y += 2*fh; 
		
		sprintf(color, "Red:   0x%02X", palBackR);
		drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, color); y += fh; c++;
		sprintf(color, "Green: 0x%02X", palBackG);
		drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, color); y += fh; c++;
		sprintf(color, "Blue:  0x%02X", palBackB);
		drawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, color); y += fh; c++;
		
		drawStringS(x, y + fh, r-0x40, sel == c ? 0 : g, sel == c ? 0 : b, "Back to Options"); 
		
		if(sel != c)
			drawStringC(y + 4*fh, r, g, b, "Adjust with L/R, Left/Right or C");
		
		drawStringC(y + 6*fh, r-0x30, g-0x30, b-0x30, "The background fills the screen");
		drawStringC(y + 7*fh, r-0x30, g-0x30, b-0x30, "around 240p patterns in 288p/576i");
	
		drawNoVsyncWithAudio();

		joypad_poll();
		keys = controllerButtonsDown();
		keysHeld = controllerButtonsHeld();
		
		if(keys.d_up) {
		    sel --;
		    if(sel < 1)
			    sel = c;		
	    }
	    
	    if(keys.d_down) {
		    sel ++;
		    if(sel > c)
			    sel = 1;	
	    }
		
		if(keys.b)
			close = 1;
		
		if(keys.a && sel == c)
			close = 1;
		
		switch(sel)	{
			case 1:
				current = &palBackR;
				break;
			case 2:
				current = &palBackG;
				break;
			case 3:
				current = &palBackB;
				break;
		}
		
		if(current) {
			// held for fast changes, like the Wii/GC version
			if(keysHeld.l || keys.d_left)
				(*current) --;
			if(keysHeld.r || keys.d_right)
				(*current) ++;
			if(keys.c_left)
				(*current) -= 0x10;
			if(keys.c_right)
				(*current) += 0x10;
			
			if(*current < 0)
				*current = 0;
			if(*current > 0xff)
				*current = 0xff;
		}
	}
	freeImage(&back);
}

extern int num;

void drawCredits(int usebuffer) {
	int 		done = 0;	
    int     	counter = 1;
	char		data[50], buffer[25];
	image		*back = NULL, *qr = NULL;
	joypad_buttons_t keys;
	
	num++;
	if(num > 2)
		num = 1;
	sprintf(buffer, "rom:/credits%d.sprite", num % 9);
	back = loadImage(buffer);
	if(!back)
		return;
		
	qr = loadImage("rom:/qr.sprite");
	
	changeTo32BitDepthOnVBlank();
	while(!done) {
		int x = 28, y = 20, x2 = 164, y2 = 0;

		getDisplay();

		rdpqStart();
		rdpqDrawImage(back);
		if(qr)
			rdpqDrawImageXY(qr, 260, 50);
		rdpqEnd();
		
        drawStringS(x, y, 0x00, 0xff, 0x00, "Code & Patterns:"); y += fh; 
		if(counter == 1)
			sprintf(data, "Artemio Urbina");			
		if(counter == 60*4)
			sprintf(data, "@Artemio (twitter)");					
		if(counter == 60*8)
			counter = 0;

		drawStringS(x+5, y, 0xff, 0xff, 0xff, data); y += fh; 

		drawStringS(x, y, 0x00, 0xff, 0x00, "SDK:"); y += fh; 
		drawStringS(x+5, y, 0xff, 0xff, 0xff, "libDragon & tiny 3D"); y += fh; y2 = y;
		drawStringS(x, y, 0x00, 0xff, 0x00, "Donna Art:"); y += fh; 
		drawStringS(x+5, y, 0xff, 0xff, 0xff, "Jose Salot\n(@pepe_salot)"); y += 2*fh;
		drawStringS(x, y, 0x00, 0xff, 0x00, "Published by:"); y += fh; 
		drawStringS(x+5, y, 0xff, 0xff, 0xff, "Mega Cat Studios"); y += fh; 
		drawStringS(x, y, 0x00, 0xff, 0x00, "N64 HW Photos:"); y += fh; 
		drawStringS(x+5, y, 0xff, 0xff, 0xff, "Laura Olvera"); y += fh; 
		drawStringS(x, y, 0x00, 0xff, 0x00, "PAL Hardware:"); y += fh; 
		drawStringS(x+5, y, 0xff, 0xff, 0xff, "consoles4you"); y += fh;
		drawStringS(x+5, y, 0xff, 0xff, 0xff, "DrMike"); y += fh;
		
		drawStringS(x2, y2, 0x00, 0xff, 0x00, "Monoscope:"); y2 += fh; 
		drawStringS(x2+5, y2, 0xff, 0xff, 0xff, "Keith Raney\n(@khmr33)"); y2 += 2*fh;
		drawStringS(x2, y2, 0x00, 0xff, 0x00, "Menu Pixel Art:"); y2 += fh; 
		drawStringS(x2+5, y2, 0xff, 0xff, 0xff, "Asher"); y2 += fh;
		drawStringS(x2, y2, 0x00, 0xff, 0x00, "Sound test loop:"); y2 += fh; 
		drawStringS(x2+5, y2, 0xff, 0xff, 0xff, "NekoMilkshake"); y2 += fh;
		drawStringS(x2, y2, 0x00, 0xff, 0x00, "3DDemo:"); y2 += fh; 
		drawStringS(x2+5, y2, 0xff, 0xff, 0xff, "Mauricio Garrido"); y2 += fh;

		y = y2+fh;
		
		drawStringS(x, y, 0x00, 0xff, 0x00, "Info on using this suite:"); y += fh; 
		drawStringS(x+5, y, 0xff, 0xff, 0xff, "#Yhttp://junkerhq.net/240p/#Y"); y += fh+5; 

		drawStringS(x-4, y, 0x00, 0xba, 0xba, "This program is free Software");  y += fh;
		drawStringS(x-4, y, 0x00, 0xba, 0xba, "Source code is available under GPL");
		
		drawStringS(140, 216, 0x00, 0xba, 0xba, "Dedicated to Elisa.");
		
		y = 28;
		
		drawStringS(208, y, 0x0f, 0xff, 0xff, VERSION_NUMBER); y += fh;
		drawStringS(208, y, 0x0f, 0xff, 0xff, VERSION_DATE); y += 2*fh;

		drawNoVsyncWithAudio();

		joypad_poll();
		keys = controllerButtonsDown();
		
		if(keys.b)
			done =	1;		
		
		if(keys.z) {
			int 	check = 1;
			image 	*nish = NULL;	
			
			nish = loadImage("rom:/nish.sprite");
			if(nish) {
				while(check) {
					getDisplay();
					rdpqStart();
					rdpqDrawImage(nish);
					rdpqEnd();
					drawNoVsyncWithAudio();
					
					joypad_poll();
					keys = controllerButtonsHeld();
					if(!keys.z)
						check =	0;	
				}
				freeImage(&nish);
			}
		}
		
		if(keys.c_left) {
			setClearScreen();
			drawSplash("rom:/libdragon.sprite", LOGO_HOLD, 16);
		}
		
		if(keys.c_right) {
			setClearScreen();
			drawSplash("rom:/tiny3d.sprite", LOGO_HOLD, 16);
		}
		
		counter ++;			
	}
	
	freeImage(&back);
	if(qr)
		freeImage(&qr);
	
	changeTo16BitDepthOnVBlank();
}

/* Floating Menu functions */

int selectMenu(char *title, fmenuData *menuData, int numOptions, int selectedOption) {
	return(selectMenuEx(title, menuData, numOptions, selectedOption, NULL));
}

#define OPTIONS_SMALL	6.0
#define MAX_OPTIONS 	8.0

int selectMenuEx(char *title, fmenuData *menuData, int numOptions, int selectedOption, char *helpFile) {
	int 		sel = selectedOption, close = 0, value = MENU_CANCEL;
	image		*back = NULL;
	
	if(numOptions <= OPTIONS_SMALL)
		back = loadImage("rom:/menu.sprite");
	else
		back = loadImage("rom:/menularge.sprite");
	
	if(back)
		back->center = 1;
	 
	while(!close) {		
		uint8_t		r = 0xff;
		uint8_t		g = 0xff;
		uint8_t		b = 0xff;
		uint8_t		c = 1, i = 0;
		uint16_t 	y = 0;
		joypad_buttons_t keys;
		
		getDisplay();
		
		setClearScreen();
		rdpqStart();
		rdpqDrawImage(back);
		rdpqEnd();

		y = back->y + 8;
		if(enablePAL288)
			y -= OFFSET_288P;
		drawStringC(y, 0x00, 0xff, 0x00, title); y += 3*fh;

		if(numOptions <= OPTIONS_SMALL)
			y = back->y + ((((OPTIONS_SMALL - (float)numOptions)/2.0f)-0.5) * fh) + 24;	
		else
			y = back->y + ((((MAX_OPTIONS - (float)numOptions)/2.0f)-0.5) * fh) + 24;	
		if(enablePAL288)
			y -= OFFSET_288P;
			
		for(i = 0; i < numOptions; i++) {
			drawStringC(y, r, sel == c ? 0 : g, sel == c ? 0 : b, menuData[i].optionText);
			y += fh;
			c++;		
		}
		
		y = back->y + (numOptions <= OPTIONS_SMALL ? 80 : 112);
		if(enablePAL288)
			y -= OFFSET_288P;
		drawStringC(y, r, sel == c ? 0 : g,	sel == c ? 0 : b, "Close Menu");
		
		if(helpFile)
			drawStringC(y + 40, 0xff, 0xff, 0xff, "Press #YSTART#Y for help");

		drawNoVsyncWithAudio();

		joypad_poll();
		keys = controllerButtonsDown();
		
		if(keys.d_up) {
			sel --;
			if(sel < 1)
				sel = c;
		}
		
		if(keys.d_down)	{
			sel ++;
			if(sel > c)
				sel = 1;
		}			

		if(keys.b || (!helpFile && keys.start)) {
			close = 1;	
			value = MENU_CANCEL;
		}
		
		if(helpFile && keys.start) {
			helpWindow(helpFile);
			helpData = GENERALHELP;
		}
	
		if(keys.a) {
			close = 1;

			if(sel == c)
				value = MENU_CANCEL;
			else
				value = menuData[sel - 1].optionValue;
		}		
	}
	
	freeImage(&back);

	return value;
}

int drawMessageBoxInternal(char *msg, int isquestion) {	
	int 		done = 0, retval = 0;
	image		*back = NULL;
	
	back = loadImage("rom:/message.sprite");
	if(back)
		back->center = 1;
		
	setClearScreen();
	while(!done) {			
		uint8_t		r = 0xff;
		uint8_t		g = 0xff;
		uint8_t		b = 0xff;
		joypad_buttons_t keys;
				
		getDisplay();
		
		rdpqStart();
		rdpqDrawImage(back);
		rdpqEnd();

		drawStringC(113, r, g, b, msg);
		
		if(isquestion)
			drawStringC(182, 0, g, b, "Press #GA#G to accept or #GB#G to close"); 
		else
			drawStringC(182, 0, g, b, "Press B to continue"); 
		
		drawNoVsyncWithAudio();
			
		joypad_poll();
		keys = controllerButtonsDown();
		
		if(!isquestion && keys.start)
			done = 1;
		
		if(keys.b) {
			retval = 0;
			done = 1;
		}
		
		if(isquestion && keys.a) {
			retval = 1;
			done = 1;
		}
	}
	
	freeImage(&back);
	return retval;
}

void drawMessageBox(char *msg) {
	drawMessageBoxInternal(msg, 0);
}

int drawAskQuestion(char *msg) {
	return(drawMessageBoxInternal(msg, 1));
}

void setToLowResIfNeeded() {
	if(isUnsupportedHighRes()) {
		char msg[100];
		
		sprintf(msg, "Expansion Pak Required\nfor this screen in %s\n\nTemporarily switching to %s.",
			enablePAL288 ? "576i" : "480i", enablePAL288 ? "288p" : "240p");
		drawMessageBox(msg);
		changeVMode(RESOLUTION_320x240);
		__isUnsupportedHighRes = 1;
	}
}

void resetResIfNeeded() {
	if(__isUnsupportedHighRes) {
		changeVMode(RESOLUTION_640x480);
		__isUnsupportedHighRes = 0;
	}
}

image *SD_b1 = NULL;
image *SD_b2 = NULL;
	
void SD_blink_cycle(image *sd) {
	static int blink_counter = 0;
	static int is_blinking = 0;
	
	if(!sd)
		return;
		
	if(!SD_b1)
		SD_b1 = loadImage("rom:/sd_b1.sprite");

	if(SD_b1) {
		SD_b1->x = sd->x+16;
		SD_b1->y = sd->y+32;
	}
	
	if(!SD_b2)
		SD_b2 = loadImage("rom:/sd_b2.sprite");
	
	if(SD_b2) {
		SD_b2->x = sd->x+16;
		SD_b2->y = sd->y+32;
	}
	
	blink_counter++;	
	if(SD_b1 && SD_b2 && blink_counter > 230)
	{
		if(!is_blinking) {
			// 2% chance every frame after 230
			if(rand()%100 < 2) {
				is_blinking = 1;
				blink_counter = 230;
				rdpqDrawImage(SD_b1);
			}
		}
		else {
			// half closed, closed, half closed
			if(blink_counter < 232)
				rdpqDrawImage(SD_b1);

			if(blink_counter >= 232 && blink_counter < 234)
				rdpqDrawImage(SD_b2);
				
			if(blink_counter >= 234 && blink_counter < 238)
				rdpqDrawImage(SD_b1);
	
			if(blink_counter >= 238) {	
				blink_counter = 0;
				is_blinking = 0;
			}
		}
	}
}

void SD_release() {
	freeImage(&SD_b1);
	freeImage(&SD_b2);
}