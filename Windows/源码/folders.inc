// The screenshot preference is independent of hub4.dat and the Chrome profiles.
typedef struct {
    H owner,rootItem;
    W *display,*title;
    U flags;
    int (*callback)(H,U,H,H);
    H param;
    int image;
} FolderDialog;
static W defaultShots[400],folderFile[400],folderTemp[400];
static int folderOK(const W *s){
    int n=0;
    while(n<=205&&s[n])n++;
    if(n<3||n>205)return 0;
    return (((s[0]>='A'&&s[0]<='Z')||(s[0]>='a'&&s[0]<='z'))&&s[1]==':'&&s[2]=='\\')
        ||(s[0]=='\\'&&s[1]=='\\'&&s[2]!='?'&&s[2]!='.');
}
static W *separator(const W*s){
    int i=0;
    while(s[i])i++;
    return i&&s[i-1]=='\\'?L"":L"\\";
}
static int isFolder(W*s){
    U a=GetFileAttributesW(s);
    return a!=~0u&&(a&16);
}
static void initFolders(void){
    cp(defaultShots,defaultDL);
    wsprintfW(folderFile,L"%s\\screenshot-folder-051.dat",root);
    wsprintfW(folderTemp,L"%s\\screenshot-folder-051.tmp",root);
    W savedFolder[260]={0};
    if(readfile(folderFile,savedFolder,sizeof savedFolder)==sizeof savedFolder&&folderOK(savedFolder)){
        cp(shots,savedFolder);
    }else cp(shots,defaultShots);
    if(eq(shots,defaultShots))CreateDirectoryW(shots,0);
}
static int selectPath(W*s,int dl){
    if(!folderOK(s)){warn(L"请选择较短的文件夹路径（最多 205 个字符）。");return 0;}
    if(eq(s,dl?defaultDL:defaultShots))CreateDirectoryW(s,0);
    if(!isFolder(s)){warn(L"文件夹不可用，原路径未更改。");return 0;}
    W probe[270];
    wsprintfW(probe,L"%s%s.aihub-%u-%u.tmp",s,separator(s),GetCurrentProcessId(),GetTickCount());
    // CREATE_NEW, temporary and delete-on-close. Never overwrite an existing file.
    H f=CreateFileW(probe,0x40010000,7,0,1,0x04000100,0);
    if(f==-1){warn(L"无法在该目录创建文件，请选择可写的文件夹。");return 0;}
    CloseHandle(f);
    W record[260]={0};
    cp(record,s);
    W *tempName=dl?dlTemp:folderTemp,*destName=dl?dlSetting:folderFile;
    if(!writefile(tempName,record,sizeof record,0,0,2)||!MoveFileExW(tempName,destName,9)){
        warn(L"保存设置失败，仍使用原路径。");return 0;
    }
    if(dl){
        cp(downloads,record);
        customDL=1;
        wsprintfW(buf,L"%s\n\n已打开的账号请在任务完成后关闭并重新打开，或重启 AI聚合工作台。原文件不会移动。",downloads);
        MessageBoxW(win,buf,L"图片、视频和其他文件的默认下载位置",64);
        return 1;
    }
    cp(shots,record);
    MessageBoxW(win,shots,L"新的截图将保存到",64);
    return 1;
}
static int initialFolder(H h,U msgId,H item,H data){
    if(msgId==1)SendMessageW(h,0x467,1,data);
    return 0;
}
static void chooseDirectory(int dl);
static void folderMenu(void){
    H menu=CreatePopupMenu();
    AppendMenuW(menu,0x3,0,shots);
    AppendMenuW(menu,0,1,L"打开当前目录");
    AppendMenuW(menu,0,2,L"选择截图目录…");
    AppendMenuW(menu,0,3,L"恢复默认路径");
    int n=popup(menu);
    if(n==1){
        if(!isFolder(shots)||ShellExecuteW(win,L"open",shots,0,0,1)<=32)
            warn(L"当前目录不可用，请选择新的截图目录。");
    }
    if(n==3)selectPath(defaultShots,0);
    if(n==2)chooseDirectory(0);
}
static void chooseDirectory(int dl){
    if(OleInitialize(0)<0){warn(L"无法初始化系统文件夹选择器。");return;}
    W display[260]={0},pathChosen[260]={0};
    FolderDialog dialog={.owner=win,.display=display,.title=dl?L"选择图片、视频和其他文件的默认下载文件夹":L"选择今后保存 PNG 截图的文件夹",
        .flags=0x51,.callback=initialFolder,.param=(H)(dl?downloads:shots)};
    void *item=SHBrowseForFolderW(&dialog);
    if(item){
        if(SHGetPathFromIDListW(item,pathChosen))selectPath(pathChosen,dl);
        else warn(L"请选择实际的文件夹。");
        CoTaskMemFree(item);
    }
    OleUninitialize();
}
