// Keep a verified read handle open while the original calculator runs.
static H batProcess,batLock;
static W batPath[320];
static void reapBat(void){
    if(!batProcess||WaitForSingleObject(batProcess,0)!=0)return;
    CloseHandle(batProcess);CloseHandle(batLock);batProcess=batLock=0;
    DeleteFileW(batPath);
}
static void runOriginal(void){
    reapBat();
    if(batProcess){warn(L"计算器已经打开");return;}
    static W sys[280],exe[320],name[90],cmd[500];
    static unsigned char readback[sizeof originalBAT+1];
    U n=GetSystemDirectoryW(sys,260);
    if(!n||n>=260||root[1]!=':'){warn(L"无法确认系统或本机工作目录");return;}
    wsprintfW(exe,L"%s\\cmd.exe",sys);
    wsprintfW(name,L"calc-%u-%u.bat",GetCurrentProcessId(),GetTickCount());
    wsprintfW(batPath,L"%s\\%s",root,name);
    if(!writefile(batPath,(void*)originalBAT,sizeof originalBAT,0,0,1)){warn(L"无法创建独立的计算器脚本");return;}
    H lock=CreateFileW(batPath,0x80000000,1,0,3,0x00200000,0);
    U got=0;
    if(lock==-1||!ReadFile(lock,readback,sizeof readback,&got,0)||got!=sizeof originalBAT)goto fail;
    for(U k=0;k<got;k++)if(originalBAT[k]!=readback[k])goto fail;
    wsprintfW(cmd,L"\"%s\" /D /V:OFF /C .\\%s",exe,name);
    Startup st={.size=104};Process pr={0};
    if(!CreateProcessW(exe,cmd,0,0,0,16,0,root,&st,&pr))goto fail;
    CloseHandle(pr.thread);batProcess=pr.process;batLock=lock;return;
fail:
    if(lock!=-1)CloseHandle(lock);
    warn(L"计算器校验或启动失败，未继续运行");
}
