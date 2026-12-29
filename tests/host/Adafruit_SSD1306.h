#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#define SSD1306_WHITE 1
#define SSD1306_BLACK 0
#define SSD1306_SWITCHCAPVCC 2
struct Adafruit_SSD1306 {
  uint8_t fb[128*64];
  bool begin(int, int) { return true; }
  void clearDisplay() { memset(fb, 0, sizeof fb); }
  void display() {}
  void drawPixel(int x, int y, uint16_t c) { if (x>=0&&y>=0&&x<128&&y<64) fb[y*128+x]=c; }
  void drawFastVLine(int x, int y, int h, uint16_t c) { for (int i=0;i<h;i++) drawPixel(x,y+i,c); }
  void drawFastHLine(int x, int y, int w, uint16_t c) { for (int i=0;i<w;i++) drawPixel(x+i,y,c); }
  void drawCircle(int x0,int y0,int r,uint16_t c){
    int f=1-r,ddx=1,ddy=-2*r,x=0,y=r;
    drawPixel(x0,y0+r,c);drawPixel(x0,y0-r,c);drawPixel(x0+r,y0,c);drawPixel(x0-r,y0,c);
    while(x<y){ if(f>=0){y--;ddy+=2;f+=ddy;} x++;ddx+=2;f+=ddx;
      drawPixel(x0+x,y0+y,c);drawPixel(x0-x,y0+y,c);drawPixel(x0+x,y0-y,c);drawPixel(x0-x,y0-y,c);
      drawPixel(x0+y,y0+x,c);drawPixel(x0-y,y0+x,c);drawPixel(x0+y,y0-x,c);drawPixel(x0-y,y0-x,c);} }
  // Mesmos pixels da Adafruit_GFX: miolo mais os quatro cantos (fillCircleHelper).
  void fillRoundRect(int x, int y, int w, int h, int r, int c) {
    for (int i = x + r; i < x + w - r; i++) drawFastVLine(i, y, h, c);
    int f = 1 - r, ddx = 1, ddy = -2 * r, cx = 0, cy = r, px = cx, py = cy;
    const int delta = h - 2 * r - 1, x1 = x + w - r - 1, x2 = x + r, y0 = y + r;
    auto col = [&](int a, int b) { drawFastVLine(x1 + a, y0 - b, 2 * b + delta + 1, c); drawFastVLine(x2 - a, y0 - b, 2 * b + delta + 1, c); };
    while (cx < cy) {
      if (f >= 0) { cy--; ddy += 2; f += ddy; }
      cx++; ddx += 2; f += ddx;
      if (cx < cy + 1) col(cx, cy);
      if (cy != py) { col(py, px); py = cy; }
      px = cx;
    }
  }
  void fillCircle(int x0,int y0,int r,uint16_t c){
    drawFastVLine(x0,y0-r,2*r+1,c);
    int f=1-r,ddx=1,ddy=-2*r,x=0,y=r,px=x,py=y;
    while(x<y){ if(f>=0){y--;ddy+=2;f+=ddy;} x++;ddx+=2;f+=ddx;
      if(x<y+1){drawFastVLine(x0+x,y0-y,2*y+1,c);drawFastVLine(x0-x,y0-y,2*y+1,c);}
      if(y!=py){drawFastVLine(x0+py,y0-px,2*px+1,c);drawFastVLine(x0-py,y0-px,2*px+1,c);py=y;}
      px=x;} }
  void drawLine(int x0,int y0,int x1,int y1,uint16_t c){
    bool steep=abs(y1-y0)>abs(x1-x0);
    if(steep){std::swap(x0,y0);std::swap(x1,y1);} if(x0>x1){std::swap(x0,x1);std::swap(y0,y1);}
    int dx=x1-x0,dy=abs(y1-y0),err=dx/2,ys=y0<y1?1:-1;
    for(;x0<=x1;x0++){ if(steep)drawPixel(y0,x0,c); else drawPixel(x0,y0,c); err-=dy; if(err<0){y0+=ys;err+=dx;} } }
};
