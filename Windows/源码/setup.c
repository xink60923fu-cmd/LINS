#include "win.h"
static const unsigned char app[]={
#include "out/app.inc"
}
;
static W folder[320], file[400], tmp[420];
void start(void) {
SetDefaultDllDirectories(0x800);
if(SHGetFolderPathW(0, 0x8002, 0, 0, folder))goto fail;
wsprintfW(file, L"%s\\AI聚合工作台.exe", folder);
wsprintfW(tmp, L"%s.%u.tmp", file, GetCurrentProcessId());
if(MessageBoxW(0, L"将 AI聚合工作台 0.5.4 安装到当前用户的开始菜单程序目录？\n同名程序会更新，账号资料保留。请先关闭旧版。", L"AI聚合工作台 · 安装", 36)!=6)ExitProcess(0);
H f=CreateFileW(tmp, 0x40000000, 0, 0, 1, 128, 0);
if(f==-1)goto fail;
U n=0;
int ok=WriteFile(f, (void*)app, sizeof app, &n, 0);
CloseHandle(f);
if(!ok||n!=sizeof app||!MoveFileExW(tmp, file, 9)) {
    DeleteFileW(tmp);
    goto fail;
}

if(MessageBoxW(0, L"安装完成。立即启动 AI聚合工作台？", L"AI聚合工作台", 36)==6)ShellExecuteW(0, L"open", file, 0, folder, 1);
ExitProcess(0);
fail:MessageBoxW(0, L"安装失败，请关闭旧版本或直接使用便携版。", L"AI聚合工作台", 48);
ExitProcess(1);
}
