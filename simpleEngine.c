#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

#define STATUS_ERROR 0

typedef struct{
    uint8_t *Memory;
    uint64_t Size;
    uint32_t Width;
    uint32_t Height;
    uint32_t Pitch;
} buffer;

int tiles[64];
int winx;
int winy;

char sprite[4][4] = {{'1','0','1','0'},
                     {'0','1','0','1'},
                     {'1','0','1','0'},
                     {'0','1','0','1'}};

char sprite2[4][4] = {{'1','1','1','1'},
                      {'0','1','1','1'},
                      {'0','0','1','1'},
                      {'0','0','0','1'}};

int level[6][8] = {{1,1,1,1,1,1,1,1},
   		   {1,1,0,0,0,1,2,1},
   		   {1,1,0,1,0,1,0,1},
   		   {1,0,0,1,0,1,0,1},
   		   {1,0,1,0,0,0,0,1},
   		   {1,1,1,1,1,1,1,1}};

void setpixel(buffer *Buffer, int32_t x, int32_t y, uint32_t color){
    uint32_t *pixel = (uint32_t *)((uint32_t *)Buffer->Memory + ((Buffer->Height-1) - y) * Buffer->Width + x);
    *pixel = color;
}

void rect(buffer *Buffer, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color){
    for (int i = x; i < x + w; i++){
        for (int j = y; j < y + h; j++){
	    setpixel(Buffer, i, j, color);
	}
    }
}

void blit(buffer *Buffer, int w, int h, char sprite[h][w], int32_t x, int32_t y, int hflip, int vflip, int scale){
    for (int i = y; i < y+h; i++){
        for (int j = x; j < x+w; j++){
	    if (hflip == 0 && vflip == 0){
	    	switch (sprite[i-y][abs(j-(x+(h-1)))]){
			case '0': rect(Buffer, x + (scale * (j-x)), y + (scale * (i-y)), scale, scale,  0x000000);
			break;
			case '1': rect(Buffer, x + (scale * (j-x)), y + (scale * (i-y)), scale, scale,  0xffffff);
			break;
	    	}
	    }
	    else if (hflip == 1 && vflip == 0){
	    	switch (sprite[i-y][j-x]){
			case '0': rect(Buffer, x + (scale * (j-x)), y + (scale * (i-y)), scale, scale,  0x000000);
			break;
			case '1': rect(Buffer, x + (scale * (j-x)), y + (scale * (i-y)), scale, scale,  0xffffff);
			break;
	    	}
	    }
	    else if (hflip == 0 && vflip == 1){
	    	switch (sprite[abs(i-(y+(h-1)))][abs(j-(x+(w-1)))]){
		        case '0': rect(Buffer, x + (scale * (j-x)), y + (scale * (i-y)), scale, scale,  0x000000);
			break;
			case '1': rect(Buffer, x + (scale * (j-x)), y + (scale * (i-y)), scale, scale,  0xffffff);
			break;
	    	}
	    }
	    else if (hflip == 1 && vflip == 1){
	    	switch (sprite[abs(i-(y+(h-1)))][j-x]){
			case '0': rect(Buffer, x + (scale * (j-x)), y + (scale * (i-y)), scale, scale,  0x000000);
			break;
			case '1': rect(Buffer, x + (scale * (j-x)), y + (scale * (i-y)), scale, scale,  0xffffff);
			break;
	    	}
	    }
	}
    }
}

void createlevel(int w, int h, int level[h][w]){
    for (int i = 0; i < h; i++){
        for (int j = 0; j < w; j++){
	    if (level[i][j] == 1){
	       int found[3] = {-1, -1, -1}; //x to add, y to add, index of tile x
	       for (int k = 0; k < sizeof(tiles) / sizeof(tiles[0]); k += 2){
	           if (tiles[k] == -1){
		       found[0] = j*100;
		       found[1] = 500-(i*100);
		       found[2] = k;
		       break;
		   }
	       }
	       if (found[2] != -1){
	           tiles[found[2]] = found[0];
		   tiles[found[2]+1] = found[1];
	       }
	    }
	    else if (level[i][j] == 2){
		winx = j*100;
	        winy = 500-(i*100);
	    }
	}
    }
}

int aabb(int minx1, int miny1, int maxx1, int maxy1, int minx2, int miny2, int maxx2, int maxy2){
    return minx1<=maxx2 && maxx1>=minx2 && miny1<=maxy2 && maxy1>=miny2;
}

int main(){
    Display *display = XOpenDisplay(0);
    Window rootwindow = XDefaultRootWindow(display);

    int screen = DefaultScreen(display);
    GC context = XDefaultGC(display, screen);

    int screendepth = 24;
    XVisualInfo visualinfo = {};
    if (STATUS_ERROR == XMatchVisualInfo(display, screen, screendepth, TrueColor, &visualinfo))
        printf("Error: no matching visual info\n");

    int windowx = 0;
    int windowy = 0;
    int windoww = 800;
    int windowh = 600;
    int borderw = 0;
    int windowdepth = visualinfo.depth;
    int windowclass = InputOutput;
    Visual* windowvisual = visualinfo.visual;

    int attributevaluemask = CWBackPixel | CWEventMask;
    XSetWindowAttributes windowattributes = {};
    windowattributes.background_pixel = 0xffffccaa;
    windowattributes.event_mask = StructureNotifyMask | KeyPressMask | KeyReleaseMask | ExposureMask;

    Window mainwindow = XCreateWindow(display, rootwindow, windowx, windowy, windoww, windowh, borderw, windowdepth, windowclass, windowvisual, attributevaluemask, &windowattributes);
    XMapWindow(display, mainwindow);
    XStoreName(display, mainwindow, "something...");

    Atom WM_DELETE_WINDOW = XInternAtom(display, "WM_DELETE_WINDOW", False);
    if (!XSetWMProtocols(display, mainwindow, &WM_DELETE_WINDOW, 1))
        printf("Couldn't register WM_DELETE_WINDOW property\n");

    int bitsperpixel = 32;
    int bytesperpixel = 4;
    int windowbuffersize = windoww * windowh * bytesperpixel;

    buffer Buffer = {};
    Buffer.Width = windoww;
    Buffer.Height = windowh;
    Buffer.Pitch = Buffer.Width * bytesperpixel;
    Buffer.Size = Buffer.Pitch * Buffer.Height;
    Buffer.Memory = (uint8_t *)malloc(Buffer.Size);

    int offset = 0;
    int bytesbetweenscanlines = 0;
    XImage *windowbuffer = XCreateImage(display, visualinfo.visual, visualinfo.depth, ZPixmap, offset, (char *)Buffer.Memory, windoww, windowh, bitsperpixel, bytesbetweenscanlines);

    int x = 125;
    int y = 125;
    int rkey;
    int lkey;
    int ukey;
    int dkey;

    for (int i = 0; i < sizeof(tiles) / sizeof(tiles[0]); i++)
	tiles[i] = -1;

    createlevel(8, 6, level);

    int running = 1;
    while (running){
	while (XPending(display) > 0){
	    XEvent generalevent = {};
	    XNextEvent(display, &generalevent);
	    switch (generalevent.type){
		case KeyPress:
		{
		    XKeyPressedEvent *event = (XKeyPressedEvent *)&generalevent;
	            if (event->keycode == XKeysymToKeycode(display, XK_Right))
			rkey = 1;
	            if (event->keycode == XKeysymToKeycode(display, XK_Left))
			lkey = 1;
	            if (event->keycode == XKeysymToKeycode(display, XK_Up))
			ukey = 1;
	            if (event->keycode == XKeysymToKeycode(display, XK_Down))
			dkey = 1;
		} break;
		case KeyRelease:
		{
		    XKeyPressedEvent *event = (XKeyPressedEvent *)&generalevent;
	            if (event->keycode == XKeysymToKeycode(display, XK_Right))
			rkey = 0;
	            if (event->keycode == XKeysymToKeycode(display, XK_Left))
			lkey = 0;
	            if (event->keycode == XKeysymToKeycode(display, XK_Up))
			ukey = 0;
	            if (event->keycode == XKeysymToKeycode(display, XK_Down))
			dkey = 0;
		} break;
		case ClientMessage:
		{
		    XClientMessageEvent *event = (XClientMessageEvent *)&generalevent;
		    if ((Atom)event->data.l[0] == WM_DELETE_WINDOW){
		        XDestroyWindow(display, mainwindow);
			running = 0;
		    }
		} break;
		    
		case ConfigureNotify:
	        {
		    XConfigureEvent *event = (XConfigureEvent *)&generalevent;
		    windoww = event->width;
		    windowh = event->height;

		    XDestroyImage(windowbuffer);

                    Buffer.Width = windoww;
                    Buffer.Height = windowh;
                    Buffer.Pitch = Buffer.Width * bytesperpixel;
                    Buffer.Size = Buffer.Pitch * Buffer.Height;
                    Buffer.Memory = (uint8_t *)malloc(Buffer.Size);
                
                    windowbuffer = XCreateImage(display, visualinfo.visual, visualinfo.depth, ZPixmap, offset, (char *)Buffer.Memory, windoww, windowh, bitsperpixel, bytesbetweenscanlines);
		 } break;
	    }
	}
	//update
	if (rkey == 1){
	    x += 5;
	    for (int i = 0; i < 64; i += 2){
	        if (aabb(x, y, x+31, y+31, tiles[i], tiles[i+1], tiles[i]+99, tiles[i+1]+99))
		    x -= 5;
	    }
	}
	if (lkey == 1){
	    x -= 5;
	    for (int i = 0; i < 64; i += 2){
	        if (aabb(x, y, x+31, y+31, tiles[i], tiles[i+1], tiles[i]+99, tiles[i+1]+99))
		    x += 5;
	    }
	}
	if (ukey == 1){
	    y += 5;
	    for (int i = 0; i < 64; i += 2){
	        if (aabb(x, y, x+31, y+31, tiles[i], tiles[i+1], tiles[i]+99, tiles[i+1]+99))
		    y -= 5;
	    }
	}
	if (dkey == 1){
	    y -= 5;
	    for (int i = 0; i < 64; i += 2){
	        if (aabb(x, y, x+31, y+31, tiles[i], tiles[i+1], tiles[i]+99, tiles[i+1]+99))
		    y += 5;
	    }
	}
        
	if (aabb(x, y, x+31, y+31, winx, winy, winx+100, winy+100)){
	    running = 0;
	    printf("\033[H\033[2JYOU WIN!");
	}
	
	//rendering to be done here
	rect(&Buffer, 0, 0, 800, 600, 0xffffff);
	blit(&Buffer, 4, 4, sprite, x, y, 0, 0, 8);

	blit(&Buffer, 4, 4, sprite2, winx, winy, 0, 0, 8);
	blit(&Buffer, 4, 4, sprite2, winx+50, winy, 1, 0, 8);
	blit(&Buffer, 4, 4, sprite2, winx, winy+50, 0, 1, 8);
	blit(&Buffer, 4, 4, sprite2, winx+50, winy+50, 1, 1, 8);

	for (int i = 0; i < 64; i += 2)
	    rect(&Buffer, tiles[i], tiles[i+1], 100, 100, 0x000000);

	int sourcex = 0;
	int sourcey = 0;
	int destx = 0;
	int desty = 0;
	XPutImage(display, mainwindow, context, windowbuffer, sourcex, sourcey, destx, desty, windoww, windowh);
	usleep(25 * 1000);
    }
}
