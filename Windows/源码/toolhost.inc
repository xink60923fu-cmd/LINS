#include "out/assets.inc"
#include "bat.inc"
static void studioLaunch(int t){
    if(owned(t)||since[t])return;
    if(!chrome[0]){warn(L"请先安装 Google Chrome");return;}
    if(running(t)){since[t]=GetTickCount()|1;return;}
    if(process[t]){CloseHandle(process[t]);process[t]=0;}
    static W dir[300],html[300],uri[800],cmd[1300],pref[380];
    wsprintfW(dir,t==PALETTE?L"%s\\PaletteProfile":t==WORK?L"%s\\WorkProfile":L"%s\\CreativeProfile",root);
    CreateDirectoryW(dir,0);
    wsprintfW(pref,L"%s\\Default",dir);CreateDirectoryW(pref,0);
    wsprintfW(pref,L"%s\\Default\\Preferences",dir);
    if(isFolder(downloads)&&!updatePref(pref))note(L"工具下载位置未更新");
    wsprintfW(html,t==PALETTE?L"%s\\palette.html":t==WORK?L"%s\\workload.html":L"%s\\studio.html",root);
    if(!writefile(html,t==PALETTE?(void*)paletteHTML:t==WORK?(void*)workHTML:(void*)studioHTML,t==PALETTE?sizeof paletteHTML:t==WORK?sizeof workHTML:sizeof studioHTML,0,0,2)){warn(L"本地工具文件写入失败");return;}
    int n=0;
    for(W*p=html;*p;p++){
        if(*p=='#'||*p=='%'||*p==' '){uri[n++]='%';uri[n++]='2';uri[n++]=*p=='#'?'3':*p=='%'?'5':'0';}
        else uri[n++]=*p=='\\'?'/':*p;
    }
    uri[n]=0;
    wsprintfW(cmd,L"\"%s\" --user-data-dir=\"%s\" --no-first-run --no-default-browser-check --disable-background-mode --app=\"file:///%s#%s\"",chrome,dir,uri,c.dark?L"dark":L"light");
    Startup st={.size=104};Process pr={0};
    if(!CreateProcessW(chrome,cmd,0,0,0,0,0,0,&st,&pr)){warn(L"创作工具启动失败");return;}
    CloseHandle(pr.thread);pid[t]=pr.pid;process[t]=pr.process;since[t]=GetTickCount()|1;
}
