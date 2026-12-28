// Change only keys inside the selected AI Hub profile. All unrelated JSON bytes stay intact.
#define MAXPREF (6*1024*1024)
static char original[MAXPREF+1], copyJSON[MAXPREF+4096];
static W defaultDL[400],dlSetting[400],dlTemp[400];
static int customDL;
static char *skipSpace(char*p){
    while(*p==' '||*p=='\r'||*p=='\n'||*p=='\t')p++;
    return p;
}
static char *skipString(char*p){
    if(*p!='"')return 0;
    for(p++;*p;p++){
        if(*p=='"')return p+1;
        if(*p=='\\'&&!*++p)return 0;
    }
    return 0;
}
static char *skipValue(char*p){
    if(*p=='"')return skipString(p);
    if(*p=='{'||*p=='['){
        char stack[128];int n=0;
        while(*p){
            if(*p=='"'){p=skipString(p);if(!p)return 0;continue;}
            if(*p=='{'||*p=='['){
                if(n==128)return 0;
                stack[n++]=*p=='{'?'}':']';
            }else if(*p=='}'||*p==']'){
                if(!n||stack[--n]!=*p)return 0;
                if(!n)return p+1;
            }
            p++;
        }
        return 0;
    }
    char *start=p;
    while(*p&&*p!=','&&*p!='}'&&*p!=']'&&*p!=' '&&*p!='\n'&&*p!='\r'&&*p!='\t')p++;
    return p>start?p:0;
}
static int sameKey(char*p,const char*name){
    for(p++;*name;p++,name++)if(*p!=*name)return 0;
    return *p=='"';
}
typedef struct {char *begin,*end;int found,comma;} Field;
static int fieldAt(char*object,const char*key,Field*out){
    if(*object!='{')return 0;
    char*p=skipSpace(object+1);int comma=0;
    while(*p&&*p!='}'){
        char*name=p;
        p=skipString(p);
        if(!p||*(p=skipSpace(p))!=':')return 0;
        char*begin=skipSpace(p+1);
        p=skipValue(begin);
        if(!p)return 0;
        if(sameKey(name,key)){*out=(Field){begin,p,1,0};return 1;}
        comma=1;p=skipSpace(p);
        if(*p=='}')break;
        if(*p!=',')return 0;
        p=skipSpace(p+1);
    }
    if(*p!='}')return 0;
    *out=(Field){p,p,0,comma};return 1;
}
static int slen(const char*p){int n=0;while(p[n])n++;return n;}
static char*append(char*p,const char*s){while(*s)*p++=*s++;*p=0;return p;}
static int patchPath(char*json,const char*section,const char*path8){
    Field group,f;
    if(!fieldAt(skipSpace(json),section,&group))return 0;
    if(group.found){
        if(!fieldAt(group.begin,"default_directory",&f))return 0;
        if(f.found&&*f.begin!='"')return 0;
    }else f=group;
    char part[1800],*p=part;
    if(f.comma)*p++=',';
    if(!group.found){*p++='"';p=append(p,section);p=append(p,"\":{");}
    if(!f.found)p=append(p,"\"default_directory\":");
    *p++='"';
    while(*path8){
        if(*path8=='\\'||*path8=='"')*p++='\\';
        if((unsigned char)*path8<32)return 0;
        *p++=*path8++;
    }
    *p++='"';
    if(!group.found)*p++='}';
    int tail=slen(f.end)+1;
    if(f.begin-json+(p-part)+tail>sizeof copyJSON)return 0;
    memmove(f.begin+(p-part),f.end,tail);
    memcpy(f.begin,part,p-part);
    return 1;
}
static int updatePref(W*pref){
    static W temp[590],prev[590];
    char path8[860];
    if(!WideCharToMultiByte(65001,0,downloads,-1,path8,sizeof path8,0,0))return 0;
    int fresh=GetFileAttributesW(pref)==~0u;
    if(fresh)append(original,"{\"download\":{\"prompt_for_download\":false}}");
    else{
        U n=readfile(pref,original,MAXPREF);
        if(!n||n>=MAXPREF)return 0;
        original[n]=0;
        if(slen(original)!=(int)n)return 0;
    }
    char *end=skipValue(skipSpace(original));
    if(!end||*skipSpace(end))return 0;
    append(copyJSON,original);
    if(!patchPath(copyJSON,"download",path8)||!patchPath(copyJSON,"savefile",path8))return 0;
    int n=slen(copyJSON),k=0;
    while(original[k]&&original[k]==copyJSON[k])k++;
    if(original[k]==copyJSON[k])return 1;
    if(fresh)return writefile(pref,copyJSON,n,0,0,1);
    wsprintfW(prev,L"%s.aihub-prev",pref);
    wsprintfW(temp,L"%s.aihub-tmp",pref);
    if(!CopyFileW(pref,prev,0)||!writefile(temp,copyJSON,n,0,0,2))return 0;
    return MoveFileExW(temp,pref,9);
}
// FOLDERID_Downloads follows redirection and localized Explorer names.
static void initDownloads(void){
    static const U folder[]={0x374de290,0x4565123f,0xc4396491,0x7b465e92};
    W *known=0;
    if(SHGetKnownFolderPath(folder,0x8000,0,&known)>=0&&known){
        cp(defaultDL,known);
    }
    if(known)CoTaskMemFree(known);
    if(!defaultDL[0]){
        W env[240];
        U length=GetEnvironmentVariableW(L"USERPROFILE",env,240);
        if(!length||length>=240){warn(L"无法找到 Windows 下载目录");ExitProcess(1);}
        wsprintfW(defaultDL,L"%s\\Downloads",env);
    }
    wsprintfW(dlSetting,L"%s\\download-folder-051.dat",root);
    wsprintfW(dlTemp,L"%s\\download-folder-051.tmp",root);
    W record[260]={0};
    int override=readfile(dlSetting,record,sizeof record)==sizeof record&&folderOK(record);
    customDL=1;
    cp(downloads,override?record:defaultDL);
    if(eq(downloads,defaultDL))CreateDirectoryW(defaultDL,0);
}
