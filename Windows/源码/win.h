#include <stdint.h>
#include <stddef.h>
typedef intptr_t H;
typedef unsigned int U;
typedef unsigned short W;
typedef struct {int x,y,r,b;} Rect;
typedef struct {int x,y;} Pt;
typedef struct {H h;U m;H a,b;U t;Pt p;U extra;} Msg;
typedef struct {U style;H (*proc)(H,U,H,H);int a,b;H inst,icon,cursor,brush;W *menu,*name;} Class;
typedef struct {W year,month,dayOfWeek,day,h,m,s,ms;} Time;
typedef struct {U size;W pad[50];} Startup;
typedef struct {H process,thread;U pid,tid;} Process;
typedef struct {U size;int w,h;W planes,bits;U compression,bytes,x,y,used,important;} Info;
typedef struct __attribute__((packed)){W type;U bytes,reserved,offset;Info info;} Bitmap;
// DLLs for build.py
// kernel32
H GetModuleHandleW(W*),CreateMutexW(void*,int,W*),CreateFileW(W*,U,U,void*,U,U,H),OpenProcess(U,int,U);
U GetLastError(void),GetEnvironmentVariableW(W*,W*,U),GetFileAttributesW(W*),GetTickCount(void),WaitForSingleObject(H,U),GetCurrentProcessId(void);
int CreateDirectoryW(W*,void*),CloseHandle(H),ReadFile(H,void*,U,U*,void*),WriteFile(H,void*,U,U*,void*),MoveFileExW(W*,W*,U),CreateProcessW(W*,W*,void*,void*,int,U,void*,W*,Startup*,Process*),DeleteFileW(W*);
void ExitProcess(U),GetLocalTime(Time*);
// user32
H CreateWindowExW(U,W*,W*,U,int,int,int,int,H,H,H,void*),DefWindowProcW(H,U,H,H),SendMessageW(H,U,H,H),LoadCursorW(H,H),DispatchMessageW(Msg*),SetTimer(H,H,U,void*),GetDC(H),BeginPaint(H,void*),SetParent(H,H),GetParent(H),GetWindow(H,U),GetWindowLongPtrW(H,int),SetWindowLongPtrW(H,int,H),CreatePopupMenu(void),SetFocus(H),GetForegroundWindow(void),SetCapture(H),WindowFromPoint(Pt),GetAncestor(H,U);
int RegisterClassW(Class*),GetMessageW(Msg*,H,U,U),TranslateMessage(Msg*),ShowWindow(H,int),GetClientRect(H,Rect*),GetWindowRect(H,Rect*),InvalidateRect(H,Rect*,int),EndPaint(H,void*),ReleaseDC(H,H),FillRect(H,Rect*,H),DrawTextW(H,W*,int,Rect*,U),MessageBoxW(H,W*,W*,U),GetWindowTextW(H,W*,int),SetWindowTextW(H,W*),MoveWindow(H,int,int,int,int,int),SetWindowPos(H,H,int,int,int,int,U),EnumWindows(int(*)(H,H),H),IsWindowVisible(H),GetClassNameW(H,W*,int),AppendMenuW(H,U,H,W*),TrackPopupMenu(H,U,int,int,int,H,void*),DestroyMenu(H),ClientToScreen(H,Pt*),PostMessageW(H,U,H,H),SetProcessDPIAware(void),ReleaseCapture(void),UpdateWindow(H),DestroyWindow(H),ShowWindowAsync(H,int),SetForegroundWindow(H),GetCursorPos(Pt*),ScreenToClient(H,Pt*);
U GetWindowThreadProcessId(H,U*);
int wsprintfW(W*,W*,...);
void PostQuitMessage(int);
// gdi32
H CreateSolidBrush(U),SelectObject(H,H),GetStockObject(int),CreateCompatibleDC(H),CreateCompatibleBitmap(H,int,int),CreateDIBSection(H,Info*,U,void**,H,U),CreateFontW(int,int,int,int,int,U,U,U,U,U,U,U,U,W*);
int DeleteObject(H),DeleteDC(H),RoundRect(H,int,int,int,int,int,int),SetBkMode(H,int),BitBlt(H,int,int,int,int,H,int,int,U),GdiFlush(void);
U SetTextColor(H,U),SetBkColor(H,U);
// shell32
H ShellExecuteW(H,W*,W*,W*,W*,int);
// msvcrt
void *memset(void*,int,size_t),*memcpy(void*,const void*,size_t),*memmove(void*,const void*,size_t);
W *wcsstr(W*,W*),*wcschr(W*,W),*wcsncpy(W*,const W*,size_t);
int wcscmp(W*,W*),_wcsicmp(W*,W*);
// kernel32
int MultiByteToWideChar(U,U,char*,int,W*,int);
int WideCharToMultiByte(U,U,W*,int,char*,int,void*,void*);
// shell32
int SHGetFolderPathW(H,int,H,U,W*);
// kernel32
H FindFirstFileW(W*,void*);
int FindNextFileW(H,void*),FindClose(H);
// user32
int RegisterHotKey(H,int,U,U),UnregisterHotKey(H,int),IsIconic(H);
U GetDpiForWindow(H);
// gdi32
int StretchBlt(H,int,int,int,int,H,int,int,int,int,U),SetStretchBltMode(H,int);
// gdiplus
int GdiplusStartup(H*,void*,void*),GdipCreateBitmapFromHBITMAP(H,H,H*),GdipSaveImageToFile(H,W*,void*,void*),GdipDisposeImage(H);
void GdiplusShutdown(H);
// user32
short GetKeyState(int);
// kernel32
int CopyFileW(W*,W*,int);
// user32
int SetWindowRgn(H,H,int),GetWindowRgn(H,H);
// gdi32
H CreateRectRgn(int,int,int,int);
int EqualRgn(H,H);
// gdi32
U SetDCBrushColor(H,U);
int Polygon(H,Pt*,int),Ellipse(H,int,int,int,int),SaveDC(H),RestoreDC(H,int),SelectClipRgn(H,H);
H CreateRoundRectRgn(int,int,int,int,int,int);
// ole32
int OleInitialize(void*);
void OleUninitialize(void),CoTaskMemFree(void*);
// shell32
void *SHBrowseForFolderW(void*);
int SHGetPathFromIDListW(void*,W*);
// user32
H LoadImageW(H,H,U,int,int,U);
int DrawIconEx(H,int,int,H,int,int,U,H,U);
// user32
int PrintWindow(H,H,U),IsHungAppWindow(H);
// kernel32
H CreateToolhelp32Snapshot(U,U);
int Process32FirstW(H,void*),Process32NextW(H,void*);
// ole32
int CoCreateInstance(const void*,H,U,const void*,H*);
// shell32
int SHGetKnownFolderPath(const void*,U,H,W**);
// user32
int OpenClipboard(H),EmptyClipboard(void),CloseClipboard(void);
H SetClipboardData(U,H),GetFocus(void),GetKeyboardLayout(U);
// kernel32
H GlobalAlloc(U,size_t),GlobalFree(H);
void *GlobalLock(H);
int GlobalUnlock(H);
// imm32
int ImmAssociateContextEx(H,H,U);
// user32
int IsChild(H,H);
// kernel32
U GetWindowsDirectoryW(W*,U),GetSystemDirectoryW(W*,U);
int SetDefaultDllDirectories(U);
