/* Reference capture, never part of the native build.
 * Compile with x86_64-w64-mingw32-gcc -o edge-reference.exe
 * tests/drawedge_reference_probe.c -lgdi32 -luser32.
 * Run through Wine on a private display and prefix: SetSysColors changes that
 * reference desktop palette. JSON output records observable Windows API results.
 */
#include <windows.h>
#include <stdio.h>
int main(void) {
 int ids[]={15,16,20,21,22,6};COLORREF values[]={0xe2e2e2,0xb4b4b4,0xffffff,0,0xdcdcdc,0};SetSysColors(6,ids,values);
 HDC screen=GetDC(NULL),dc=CreateCompatibleDC(screen);HBITMAP bitmap=CreateCompatibleBitmap(screen,40,30);SelectObject(dc,bitmap);
 unsigned flags[]={15,15|0x800,15|0x4000,15|0x8000,2,1|4,15|0x800|0x2000,15|0x8000|0x2000,15|0x1000,15|0x1000|0x2000};
 puts("[");int first=1;
 for(unsigned mode=0;mode<sizeof(flags)/sizeof(*flags);mode++) for(unsigned edge=0;edge<16;edge++) {
  RECT all={0,0,40,30};HBRUSH brush=CreateSolidBrush(0xe2e2e2);FillRect(dc,&all,brush);DeleteObject(brush);RECT r={4,4,36,26};BOOL result=DrawEdge(dc,&r,edge,flags[mode]);
  printf("%s{\"edge\":%u,\"flags\":%u,\"result\":%d,\"rect\":[%ld,%ld,%ld,%ld],\"pixels\":[",first ? "" : ",\n",edge,flags[mode],result,r.left,r.top,r.right,r.bottom);first=0;
  int coords[][2]={{20,4},{20,5},{20,24},{20,25},{4,15},{5,15},{34,15},{35,15},{4,4},{5,5},{35,4},{34,5},{4,25},{5,24},{35,25},{34,24},{10,10}};
  for(unsigned n=0;n<sizeof(coords)/sizeof(*coords);n++) printf("%s%lu",n ? "," : "",(unsigned long)GetPixel(dc,coords[n][0],coords[n][1]));puts("]}");
 }
 puts("]");return 0;
}
