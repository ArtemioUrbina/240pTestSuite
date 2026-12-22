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
 
#include "patterns.h"
#include "menu.h"
#include "hcfr.h"

void drawPLUGE() {
	int end = 0, type = 0, showBorder = 0, showText = 0;
	image *back = NULL, *pal = NULL, *borderGreen = NULL, *borderRed = NULL;
	joypad_buttons_t keys;
	char msg[50];
	
	back = loadImage("rom:/pluge.sprite");
	if(!back)
		return;
	pal = loadImage("rom:/plugePAL.sprite");
	borderGreen = loadImage("rom:/PLUGEBorder.sprite");
	borderRed = loadImage("rom:/PLUGEBorder.sprite");
	if(!pal || !borderGreen || !borderRed) {
		freeImage(&borderGreen);
		freeImage(&borderRed);
		freeImage(&pal);
		freeImage(&back);
		return;
	}
	borderGreen->palette[1] = PAL_RGB(0xff, 0x00, 0x00);
	updatePalette(borderGreen);
	borderRed->palette[1] = PAL_RGB(0x00, 0xff, 0x00);
	updatePalette(borderRed);
		
	while(!end) {
		getDisplay();

		rdpqStart();
		
		if(type)
			rdpqDrawImage(back);
		else
			rdpqDrawImage(pal);
		if(showBorder) {
			rdpqDrawImageXY(borderRed, 14, 39);
			rdpqDrawImageXY(borderGreen, 44, 39);
			rdpqDrawImageXY(borderRed, 74, 39);
			
			rdpqDrawImageXY(borderRed, 228, 39);
			rdpqDrawImageXY(borderGreen, 259, 39);
			rdpqDrawImageXY(borderRed, 289, 39);
		}
		rdpqEnd();
		
		if(showBorder) {
			drawString(10, 205, 0xff, 0x00, 0, type ? "11.5" : "3.5");
			drawString(40, 205, 0xff, 0x00, 0, type ? "7.5" : "2");
			drawString(70, 205, 0xff, 0x00, 0, type ? "3.5" : "1");
			
			drawString(224, 205, 0xff, 0x00, 0, type ? "3.5" : "1");
			drawString(255, 205, 0xff, 0x00, 0, type ? "7.5" : "2");
			drawString(285, 205, 0xff, 0x00, 0, type ? "11.5" : "3.5");
			showBorder --;
		}
		
		if(showText) {
			drawString(200, 20, 0, 0xff, 0, msg);
			showText --;
		}
		
		checkMenu(PLUGEHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if(keys.a) {
			type = !type;
			sprintf(msg, type ? "NTSC 7.5 IRE" : "RGB Full Range");
			showText = 60;
		}
		if(keys.c_left)
			showBorder = 60;
		if(keys.b)
			end = 1;
	}
	
	freeImage(&borderGreen);
	freeImage(&borderRed);
	freeImage(&pal);
	freeImage(&back);
}

#define NUM_CBARS 4

void drawColorbars() {
	int end = 0, sel = 1, pattern = 0, reload = 1;
	image *back = NULL;
	char *colors[NUM_CBARS] = { "rom:/colorlow.sprite",
								"rom:/color.sprite", 
								"rom:/colorhigh.sprite",
								"rom:/color_grid.sprite" };
	joypad_buttons_t keys;
	
	changeTo32BitDepthOnVBlank();
	while(!end) {
		if(reload) {
			freeImage(&back);
			back = loadImage(colors[sel]);
			reload = 0;
		}
		
		getDisplay();

		rdpqStart();
		rdpqDrawImage(back);
		rdpqEnd();

		checkMenu(COLORBARSHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if((sel == 1 || sel == 3) && keys.a) {
			pattern = !pattern;
			if(pattern) 
				sel = 3;
			else
				sel = 1;
			reload = 1;
		}
		
		if(sel != 3) {
			if(keys.l) {
				if(sel > 0) {
					sel --;
					reload = 1;
				}
			}
			
			if(keys.r) {
				if(sel < 2) {
					sel ++;
					reload = 1;
				}
			}
		}
		if(keys.b)
			end = 1;
	}
	freeImage(&back);
	
	changeTo16BitDepthOnVBlank();
}

void drawEBUSMPTE(unsigned int ebu) {
	int end = 0, show75 = 0, showText = 0;
	image *back = NULL;
	joypad_buttons_t keys;
	char msg[50];
	
	if(ebu)
		back = loadImage("rom:/EBU75.sprite");
	else
		back = loadImage("rom:/SMPTE75.sprite");
	if(!back)
		return;
	
	swapPalette75to100(back);
	while(!end) {
		getDisplay();
		
		rdpqStart();
		rdpqDrawImage(back);
		rdpqEnd();
		
		if(showText) {
			drawStringB(240, 20, 0, 0xff, 0, msg);
			showText --;
		}
		
		checkMenu(SMPTECOLOR, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if(keys.a) {
			show75 = !show75;
			if(show75) {
				swapPalette100to75(back);
				sprintf(msg, " 75%%");
			}
			else {
				swapPalette75to100(back);
				sprintf(msg, "100%%");
			}
			showText = 60;
		}
		if(keys.b)
			end = 1;
	}
	
	freeImage(&back);
}

void drawCBGray() {
	int end = 0;
	image *back = NULL;
	joypad_buttons_t keys;
	
	back = loadImage("rom:/601701cb.sprite");
	if(!back)
		return;
	while(!end) {
		getDisplay();

		rdpqStart();
		
		rdpqDrawImage(back);
		rdpqEnd();
		
		checkMenu(COLOR601, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if(keys.b)
			end = 1;
	}
	freeImage(&back);
}

void drawColorbleed() {
	int end = 0, pattern = 0;
	image *back = NULL, *check = NULL;
	joypad_buttons_t keys;
	
	back = loadImage("rom:/colorbleed.sprite");
	if(!back)
		return;
	check = loadImage("rom:/colorbleedchk.sprite");
	if(!check) {
		freeImage(&back);
		return;
	}

	while(!end) {
		getDisplay();

		rdpqStart();
		if(!pattern)
			rdpqDrawImage(back);
		else
			rdpqDrawImage(check);
		rdpqEnd();

		checkMenu(COLORBLEEDHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if(keys.a)
			pattern = !pattern;
		if(keys.b)
			end = 1;
	}
	
	freeImage(&back);
	freeImage(&check);
}

#define MAX_COLORS	8

void drawWhiteScreen() {
	int end = 0, color = 0, blackLevel = IRE_000, text = 0;
	int	cr, cb, cg, sel = 1, editmode = 0, er, eb, eg;
	char msg[100], *mode[MAX_COLORS] = { "White", "Black", "Red", "Green", "Blue", "Yellow", "Cyan", "Magenta"};
	joypad_buttons_t keys;
	
	// white
	cr = cg = cb = IRE_100;
	er = eb = eg = IRE_100;
	changeTo32BitDepthOnVBlank();
	while(!end) {
		getDisplay();
		
		rdpqStart();
		rdpqDrawRectangle(0, 0, getDispWidth(), getDispHeight(), cr, cg, cb);
		rdpqEnd();
		
		if(text) {
			drawStringB(140, 20, 0xff, 0xff, 0xff, msg);
			text --;
		}
		
		waitVsync();
		
		checkMenu(WHITEHELP, NULL);
		
		joypad_poll();
		keys = controllerButtonsDown();

		checkStart(keys);
		if(keys.b)
			end = 1;
			
		if(keys.a && color == 1) {
			if(blackLevel == IRE_000)	{
				blackLevel = IRE_007_5;
				sprintf(msg, "#GBlack Level: 7.5 IRE#G");
			}
			else {
				blackLevel = IRE_000;
				sprintf(msg, "#GBlack Level: 0 IRE#G");
			}
			text = 140;
		}
		
		if (keys.a && color == 0)
			editmode = !editmode;
		
		if(editmode) {
			int *current = NULL;
							
			sprintf(msg, "#%cR:0x%x#W #%cG:0x%x#W #%cB:0x%x#W", 
					sel == 1 ? 'G' : 'W', er,
					sel == 2 ? 'G' : 'W', eg, 
					sel == 3 ? 'G' : 'W', eb);
			text = 1;

			if(keys.d_left) {
				sel --;
				if(sel < 1)
					sel = 3;
			}
			
			if(keys.d_right)	{
				sel ++;
				if(sel > 3)
					sel = 1;
			}
			
			switch(sel)	{
				case 1:
					current = &er;
					break;
				case 2:
					current = &eg;
					break;
				case 3:
					current = &eb;
					break;
			}
			
			if(keys.d_up) {
				if(current)	{
					(*current) ++;
					if(*current > IRE_100)
						*current = IRE_100;
				}
			}
			
			if(keys.d_down) {
				if(current)	{
					(*current) --;
					if(*current < IRE_000)
						*current = IRE_000;
				}
			}	

			if(keys.c_down) {
				if(current)
					*current = IRE_000;
			}
			
			if(keys.c_up)	{
				if(current)	
					*current = IRE_100;
			}
			
			if(keys.c_right) {
				if(current)	{
					(*current) += 0x10;
					if(*current > IRE_100)
						*current = IRE_100;
				}
			}
			
			if(keys.c_left) {			
				if(current)	{
					(*current) -= 0x10;
					if(*current < IRE_000)
						*current = IRE_000;
				}
			}	
		}
		
		if(keys.r) {
			color ++;
			if(color > MAX_COLORS-1)
				color = 0;
			
			editmode = 0;
			if(color == 0 && er + eb + eg != 3*IRE_100)
				sprintf(msg, "%s [EDITED]", mode[color]);
			else
				sprintf(msg, "%s", mode[color]);
			text = 30;
		}

		if(keys.l) {			
			color --;
			if(color < 0)
				color = MAX_COLORS-1;
				
			editmode = 0;
			if(color == 0 && er + eb + eg != 3*IRE_100)
				sprintf(msg, "%s [edited]", mode[color]);
			else
				sprintf(msg, "%s", mode[color]);
			text = 30;
		}
		
		switch(color) {
				case 0:	// Custom or White
					cr = er;
					cg = eg;
					cb = eb;
					break;
				case 1:	// Black
					cr = cg = cb = blackLevel;
					break;
				case 2:	// Red
					cr = IRE_100;
					cb = cg = IRE_000;
					break;
				case 3:	// Green
					cg = IRE_100;
					cr = cb = IRE_000;
					break;
				case 4:	// Blue
					cb = IRE_100;
					cr = cg = IRE_000;
					break;
				case 5:  // Yellow
					cr = cg = IRE_100;
					cb = IRE_000;
					break;
				case 6:  // Cyan
					cb = cg = IRE_100;
					cr = IRE_000;
					break;
				case 7:  // Magenta
					cr = cb = IRE_100;
					cg = IRE_000;
					break;
		}
	}
	changeTo16BitDepthOnVBlank();
}

void drawSharpness() {
	int end = 0;
	image *back = NULL;
	joypad_buttons_t keys;
	
	back = loadImage("rom:/sharpness.sprite");
	if(!back)
		return;
	while(!end) {
		getDisplay();

		rdpqStart();
		
		rdpqDrawImage(back);
		rdpqEnd();
		
		checkMenu(SHARPNESSHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if(keys.b)
			end = 1;
	}
	
	freeImage(&back);
}

#define MONO_320	0
#define MONO_256	1
#define MONO_ALT	2
#define MONO_ALT_FRAMES	60

int selectMonoscopeRes(int current) {
	fmenuData resMenu[3] = {	{ MONO_320, "320x240" },
								{ MONO_256, "256x240" },
								{ MONO_ALT, "Alternate" } };
	
	return selectMenu("Select", resMenu, 3, current+1);
}

void drawMonoscope() {
	int		end = 0, changed = 1, oldVMode = vMode;
	int		monoRes = MONO_320, showRes = MONO_320, frames = 0;
	image	*monoscope = NULL, *mono320 = NULL, *mono256 = NULL;
	int		whiteGrid = 0xff, colorBorder = 0xff, forced288 = 0;
	resolution_t oldRes = current_resolution;
	joypad_buttons_t keys;
#ifdef DEBUG_BENCHMARK
	int showDebug = 1;
#endif
	
	// PAL always uses the 288 line monoscope
	if(isPAL) {
		if(!enablePAL288) {
			togglePAL288();
			forced288 = 1;
			// let the mode change happen before loading
			getDisplay();
			rdpqStart();
			rdpqClearScreen();
			rdpqEnd();
			waitVsync();
		}
		oldVMode = vMode;
		setMenuVideo(VIDEO_MENU_DISABLED);
	}
	
	mono320 = loadImagePAL("rom:/monoscope.sprite");
	if(!mono320) {
		if(forced288)
			togglePAL288();
		if(isPAL)
			setMenuVideo(VIDEO_MENU_ENABLED);
		return;
	}
	
	// 320/256 choice is NTSC only
	if(!isPAL) {
		mono256 = loadImage("rom:/monoscope-256.sprite");
		if(mono256) {
			monoRes = selectMonoscopeRes(monoRes);
			if(monoRes == MENU_CANCEL) {
				freeImage(&mono320);
				freeImage(&mono256);
				return;
			}
			setMenuVideo(VIDEO_MENU_DISABLED);
			showRes = monoRes == MONO_256 ? MONO_256 : MONO_320;
			changeVMode(showRes == MONO_256 ? RESOLUTION_256x240 : RESOLUTION_320x240);
		}
	}
	monoscope = showRes == MONO_256 ? mono256 : mono320;
	
	while(!end) {
		if(isPAL && oldVMode != vMode) {
			image *newMono = NULL;
			
			newMono = loadImagePAL("rom:/monoscope.sprite");
			if(newMono) {
				freeImage(&mono320);
				mono320 = newMono;
				monoscope = mono320;
				changed = 1;
			}
			oldVMode = vMode;
		}
		
		getDisplay();

		rdpqStart();
		rdpqDrawRectangle(0, 0, getDispWidth(), getDispHeight(), 0xff, 0, 0xff);
		rdpqDrawImage(monoscope);
		rdpqEnd();
		
#ifdef DEBUG_BENCHMARK
		if(showDebug)
			drawVIRegisters(40, 40);
#endif


		checkMenu(MONOSCOPEHLP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
			
		if(keys.l) {
			whiteGrid -= 0x10;
			changed = 1;
		}
		
		if(keys.r) {
			whiteGrid += 0x10;
			changed = 1;
		}
		
		if(keys.c_left) {
			colorBorder = 0x00;
			changed = 1;
		}
		
		if(keys.c_right) {
			colorBorder = 0xff;
			changed = 1;
		}
		
		if(keys.c_up) {
			whiteGrid = 0xff;
			changed = 1;
		}
		
		if(keys.c_down) {
			whiteGrid = 0;
			changed = 1;
		}
		
		if(mono256) {
			int newShow = showRes;
			
			if(keys.a) {
				int tmpRes = selectMonoscopeRes(monoRes);
				
				if(tmpRes != MENU_CANCEL) {
					monoRes = tmpRes;
					frames = 0;
					newShow = monoRes == MONO_256 ? MONO_256 : MONO_320;
				}
			}
			
			// one second on each width
			if(monoRes == MONO_ALT) {
				if(++frames >= MONO_ALT_FRAMES) {
					frames = 0;
					newShow = showRes == MONO_320 ? MONO_256 : MONO_320;
				}
			}
			
			if(newShow != showRes) {
				showRes = newShow;
				monoscope = showRes == MONO_256 ? mono256 : mono320;
				changeVMode(showRes == MONO_256 ? RESOLUTION_256x240 : RESOLUTION_320x240);
			}
		}
		
#ifdef DEBUG_BENCHMARK
		if(keys.z)
			showDebug = !showDebug;
#endif
		
		if(changed) {
			if(colorBorder < 0)
				colorBorder = 0;
			if(colorBorder > 0xff)
				colorBorder = 0xff;
				
			if(whiteGrid < 0)
				whiteGrid = 0;
			if(whiteGrid > 0xff)
				whiteGrid = 0xff;
			
			for(int i = 0; i < 2; i++) {
				image *mono = i ? mono256 : mono320;
				
				if(!mono)
					continue;
				// cyan
				mono->palette[1] = PAL_RGB(0, colorBorder, colorBorder);
				// Green
				mono->palette[4] = PAL_RGB(0, colorBorder, 0);
				// magenta
				mono->palette[3] = PAL_RGB(colorBorder, 0, colorBorder);
				// white
				mono->palette[5] = PAL_RGB(whiteGrid, whiteGrid, whiteGrid);
				updatePalette(mono);
			}
			changed = 0;
		}
		
		if(keys.b)
			end = 1;
	}
	
	if(mono256) {
		changeVMode(oldRes);
		setMenuVideo(VIDEO_MENU_ENABLED);
	}
	if(isPAL) {
		if(forced288)
			togglePAL288();
		setMenuVideo(VIDEO_MENU_ENABLED);
	}
	freeImage(&mono320);
	freeImage(&mono256);
	setClearScreen();
}

#define NUM_RES 4

void drawGrid() {
	int end = 0, gridResolution = 0, tmpRes = 0;
	image *back = NULL;
	joypad_buttons_t keys;
	fmenuData	verMenuData[NUM_RES] = { 
										{ 0, "320x240" },
										{ 1, "256x240" },
										{ 2, "640x480" },
										{ 3, "512x480" } };
	fmenuData	verMenuData288[NUM_RES] = { 
										{ 0, "320x288" },
										{ 1, "256x288" },
										{ 2, "640x576" },
										{ 3, "512x576" } };
	char *grids[NUM_RES] = { 			"rom:/grid.sprite", 
										"rom:/grid-256.sprite", 
										"rom:/grid-480.sprite",
										"rom:/grid-512.sprite" };
	fmenuData	*resMenu = enablePAL288 ? verMenuData288 : verMenuData;
	resolution_t targetRes[NUM_RES] = {	RESOLUTION_320x240,
										RESOLUTION_256x240,
										RESOLUTION_640x480,
										RESOLUTION_512x480 };
	resolution_t oldVMode = current_resolution;
	
	tmpRes = selectMenu("Select", resMenu, NUM_RES, gridResolution+1);
	if(tmpRes == MENU_CANCEL)
		return;
	
	gridResolution = tmpRes;
	
	back = loadImagePAL(grids[gridResolution]);
	if(!back)
		return;
	
	if(gridResolution == 2 || gridResolution == 3)
		back->scale = 0;
	
	setMenuVideo(VIDEO_MENU_DISABLED);
	changeVMode(targetRes[gridResolution]);
	while(!end) {
		getDisplay();
		rdpqStart();
		
		rdpqDrawImage(back);
		rdpqEnd();
		
		checkMenu(GRIDHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if(keys.b)
			end = 1;
			
		if(keys.r) {
			tmpRes = selectMenu("Select", resMenu, NUM_RES, gridResolution+1);
			if(tmpRes != MENU_CANCEL && tmpRes != gridResolution) {
				image *newBack = loadImagePAL(grids[tmpRes]);
				if(newBack) {
					freeImage(&back);
					back = newBack;
					if(tmpRes == 2 || tmpRes == 3)
						back->scale = 0;
					gridResolution = tmpRes;
					changeVMode(targetRes[gridResolution]);
				}
				else {
					back = newBack;
					end = 1;
				}
			}
		}
	}
	
	freeImage(&back);
	
	changeVMode(oldVMode);
	setMenuVideo(VIDEO_MENU_ENABLED);
	setClearScreen();
}

void drawGrayramp() {
	int end = 0;
	image *back = NULL;
	joypad_buttons_t keys;
	
	back = loadImage("rom:/grayramp.sprite");
	if(!back)
		return;
	while(!end) {
		getDisplay();

		rdpqStart();
		
		rdpqDrawImage(back);
		rdpqEnd();
		
		checkMenu(GRAYHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);
		if(keys.b)
			end = 1;
	}
	
	freeImage(&back);
	
	if(!enablePAL288)
		drawSplash("rom:/grayramp.sprite", 0, 32);
}

void draw100IRE() {
	int 			done = 0;
	int				irecount = 10, iremax = 10;  
	int				text = 0, invert = 0, ireValue = 0;
	int				offset = 0;
	char			msg[50];
	int				*irevalues = NULL;
	int				irevalues100[11] = { 0, 26, 51, 77, 102, 128, 153, 179, 204, 230, 255};
	int				irevalues140[5] = { 0, 63, 127, 190, 255 };	
	joypad_buttons_t keys;
	
	irevalues = irevalues100;
	ireValue = irevalues[irecount];
	while(!done) {		
		getDisplay();
		
		// Rectangles have no 288 offset
		offset = enablePAL288 ? OFFSET_288P : 0;
		
		rdpqStart();
		rdpqClearScreenFull();
		rdpqDrawRectangle(80, 60+offset, 240, 180+offset, ireValue, ireValue, ireValue);
		rdpqEnd();
		
		if(text) {
			if(!invert) {
				if(text > 30)
					sprintf(msg, "RANGE 0-100 IRE");
				else
					sprintf(msg, "%0.1f IRE", (ireValue*100.0f)/255.0f);
			  	drawStringS(180, 225, 0xff, 0xff, 0xff, msg);
			  	text --;
	  		}
	  		else {
				if(text > 30)
					sprintf(msg, "RANGE 100-140 IRE");
				else
					sprintf(msg, "%0.0f IRE", 100.0f + (40.0f - (ireValue*40.0f)/255.0f));
			  	drawStringS(180, 225, 0xff, 0xff, 0xff, msg);
			  	text --;
	  		}
		}
		checkMenu(IREHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		if(keys.l) {
	  		if(!invert)	{
				irecount --;
				
				if(irecount < 0)
					irecount = 0;
			}
			else {
				irecount ++;

				if(irecount > iremax)
					irecount = iremax;
			}

			text = 30;
			ireValue = irevalues[irecount];
		}
	
		if(keys.r) {
	  		if(invert) {
				irecount --;
				
				if(irecount < 0)
					irecount = 0;
			}
			else {	 
				irecount ++;
				
				if(irecount > iremax)
					irecount = iremax;
			}

			text = 30;
			ireValue  = irevalues[irecount];
		}
		
		if(keys.a) {
			invert = !invert;
			ireValue = 0xff;
			text = 60;

			if(invert) {
				irevalues = irevalues140;
				iremax = 4;
				irecount = 4;
			}
			else {
				irevalues = irevalues100;
				iremax = 10;
				irecount = 10;
			}
		}
	
		if(keys.b)
			done =	1;

		checkStart(keys);
	}
}

void drawHCFR() {
	char 			msg[50];
	int 			done = 0, hcfr_num = 0, hcfr_type = 0, i = 0, offset = 0;
	fmenuData		fmenu[HCFR_TYPES+1];
	joypad_buttons_t keys;

	for(i = 0; i < HCFR_TYPES; i++)
	{
		fmenu[i].optionValue = i;
		fmenu[i].optionText = hcfr_data[i].name;
	}

	hcfr_type = selectMenuEx("Select Grid", fmenu, HCFR_TYPES, hcfr_type+1, HCFRMENU);
	if(hcfr_type == MENU_CANCEL)
		return;
	
	changeTo32BitDepthOnVBlank();
	while(!done) {
		int	r, g, b;
		
		r = hcfr_data[hcfr_type].data[hcfr_num].r;
		g = hcfr_data[hcfr_type].data[hcfr_num].g;
		b = hcfr_data[hcfr_type].data[hcfr_num].b;
		
		getDisplay();
		
		// Rectangles have no 288 offset
		offset = enablePAL288 ? OFFSET_288P : 0;
		
		rdpqStart();
		rdpqClearScreenFull();
		rdpqDrawRectangle(106, 80+offset, 212, 160+offset, r, g, b);  // 1/3th
		rdpqEnd();
		
		sprintf(msg, "%s %03d,%03d,%03d", 
				hcfr_data[hcfr_type].data[hcfr_num].name, r, g, b);

		// text is offset in 288, place it in 240 coordinates
		drawStringC(2*(getDispHeight()-2*offset)/3+fh, 0x7f, 0x7f, 0x7f, msg);
		
		checkMenu(HCFR, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		if(keys.b)
			done =	1;
		
		if(keys.d_left || keys.l) {
			if (hcfr_num > 0)
				hcfr_num--;
		}

		if(keys.d_right || keys.r) {
			if (hcfr_num < HCFR_LEN)
				hcfr_num++;
		}

		if(keys.c_right) {
			int tmp_hcfr_type = 0;

			tmp_hcfr_type = selectMenuEx("Select Standard", fmenu, HCFR_TYPES, hcfr_type+1, HCFRMENU);
			if(tmp_hcfr_type != MENU_CANCEL && tmp_hcfr_type != hcfr_type)			{
				hcfr_type = tmp_hcfr_type;
				hcfr_num = 0;
			}
		}

		if(keys.c_left)
			hcfr_num = 0;
			
		checkStart(keys);
	}
	changeTo16BitDepthOnVBlank();
}

#define	NUM_CONV	5
void drawConvergence()
{
	int 		done = 0, i = 0, current = 0;
	char		*patterns[NUM_CONV] = { "rom:/convergence-01-grid.sprite",
										"rom:/convergence-02-cross.sprite",
										"rom:/convergence-03-dots.sprite",
										"rom:/convergence-04-colors.sprite",
										"rom:/convergence-05-colorsbl.sprite" };
	image		*back[NUM_CONV];
	joypad_buttons_t keys;
	
	for(i = 0; i < NUM_CONV; i++) {
		back[i] = loadImage(patterns[i]);
		if(!back[i]) {
			while(i--)
				freeImage(&back[i]);
			return;
		}
	}
	
	while(!done) {	
		getDisplay();

		rdpqStart();
		rdpqFillWithImage(back[current]);
		rdpqEnd();
		
		checkMenu(CONVERHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		
		checkStart(keys);

		if(keys.b)
			done =	1;
		
		if(keys.a || keys.r) {
			current ++;
			if(current >= NUM_CONV)
				current = 0;
		}
		
		if (keys.l)	{
			current --;
			if(current < 0)
				current = NUM_CONV - 1;
		}
	}
	
	for(i = 0; i < NUM_CONV; i++)
		freeImage(&back[i]);
	setClearScreen();
}

typedef struct rect_t {
	int x, y, w, h;
} rectangle;

void drawOverscan() {
	int 		done = 0, oLeft = 0, oTop = 0, 
				oRight = 0, oBottom = 0, 
				sel = 0, reset = 1,
				width = 0, height = 0;
	char		msg[50];
	rectangle	square;
	int			oldVMode = vMode;
	joypad_buttons_t keys;
	joypad_buttons_t keysHeld;
	
	while(!done) {
		int x = 0, y = 0;
		
		if(oldVMode != vMode) {
			reset = 1;
			oldVMode = vMode;
		}
		
		if(reset) {
			// screen limits
			width = getHardWidth();
			height = getHardHeight();
			
			square.x = 0;
			square.y = 0;
			square.w = width;
			square.h = height;
			oLeft = oTop = oRight = oBottom = 0;
			reset = 0;
		}
		
		getDisplay();
		
		rdpqStart();
		frameEnableUpscaler(0);
		rdpqDrawRectangle(0, 0, width, height, 0xff, 0xff, 0xff);
		rdpqDrawRectangle(square.x, square.y, square.w, square.h, 0x60, 0x60, 0x60);
		rdpqEnd();

		// text is offset in 288, center it in 240 coordinates
		x = width/2;
		y = (height-(enablePAL288 ? 2*OFFSET_288P : 0))/2-2*fh;
		
		drawStringS(x-150, y+(fh*sel), 0xdf, 0xdf, 0xdf, ">");
				
		drawStringS(x-140, y, 0xdf, 0xdf, 0xdf, "Top Overscan:");
		sprintf(msg, "%d pixels (%0.2f%%)", oTop, (oTop*100.0f)/(height/2));
		drawStringS(x, y, 0xdf, 0xdf, 0xdf, msg);
		
		y+= fh;
		
		drawStringS(x-140, y, 0xdf, 0xdf, 0xdf, "Bottom Overscan:");
		sprintf(msg, "%d pixels (%0.2f%%)", oBottom, (oBottom*100.0f)/(height/2));
		drawStringS(x, y, 0xdf, 0xdf, 0xdf, msg);
		
		y+= fh;		
		
		drawStringS(x-140, y, 0xdf, 0xdf, 0xdf, "Left Overscan:");
		sprintf(msg, "%d pixels (%0.2f%%)", oLeft, (oLeft*100.0f)/(width/2));
		drawStringS(x, y, 0xdf, 0xdf, 0xdf, msg);
		
		y+= fh;
		
		drawStringS(x-140, y, 0xdf, 0xdf, 0xdf, "Right Overscan:");
		sprintf(msg, "%d pixels (%0.2f%%)", oRight, (oRight*100.0f)/(width/2));
		drawStringS(x, y, 0xdf, 0xdf, 0xdf, msg);
				
		checkMenu(OVERSCANHELP, NULL);
		waitVsync();
		
		joypad_poll();
		keys = controllerButtonsDown();
		keysHeld = controllerButtonsHeld();
		
		checkStart(keys);
		
		if(keys.d_up)
			sel--;
		
		if(keys.d_down)
			sel++;

		if(sel < 0)
			sel = 3;
		if(sel > 3)
			sel = 0;

		// Top
		if((keys.r && sel == 0) ||
			(keysHeld.c_right && sel == 0) ||
			(keys.d_right && sel == 0)) {
			if(square.y + 1 <= height/2 && oTop + 1 <= height/2) {
				square.y++;
				oTop++;
			}
		}
		
		if((keys.l && sel == 0) ||
			(keysHeld.c_left && sel == 0) ||
			(keys.d_left && sel == 0)) {
			if(square.y - 1 >= 0 && oTop - 1 >= 0) {				
				square.y--;	
				oTop--;
			}
		}
		
		// Bottom
		if((keys.r && sel == 1) ||
			(keysHeld.c_right && sel == 1) ||
			(keys.d_right && sel == 1)) {
			if(square.h - 1 >= 0 && oBottom + 1 <= height/2) {
				square.h--;
				oBottom++;
			}
		}
		
		if((keys.l && sel == 1) ||
			(keysHeld.c_left && sel == 1) ||
			(keys.d_left && sel == 1)) {
			if(square.h + 1 <= height && oBottom - 1 >=0 ) {
				square.h++;	
				oBottom--;
			}
		}
		
		// Left
		if((keys.r && sel == 2) ||
			(keysHeld.c_right && sel == 2) ||
			(keys.d_right && sel == 2)) {
			if(square.x + 1 <= width/2 && oLeft + 1 <= width/2) {
				square.x++;
				oLeft++;
			}
		}
		
		if((keys.l && sel == 2) ||
			(keysHeld.c_left && sel == 2) ||
			(keys.d_left && sel == 2)) {
			if(square.x - 1 >= 0 && oLeft - 1 >= 0)	{
				square.x--;
				oLeft--;
			}
		}
		
		// Right
		if((keys.r && sel == 3) ||
			(keysHeld.c_right && sel == 3) ||
			(keys.d_right && sel == 3)) {
			if(square.w - 1 >= 0 && oRight + 1 <= width/2)	{
				square.w--;
				oRight++;
			}
		}
		
		if((keys.l && sel == 3) ||
			(keysHeld.c_left && sel == 3) ||
			(keys.d_left && sel == 3)) {
			if(square.w + 1 <= width && oRight - 1 >= 0) {
				square.w++;	
				oRight--;
			}
		}

		if(keys.a)
			reset = 1;
		
		if(keys.b)
			done =	1;
	}
	setClearScreen();
}
