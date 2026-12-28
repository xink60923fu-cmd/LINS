#include "win.h"
#define N 512
#define STUDIO (N+1)
#define WORK (N+2)
#define PALETTE (N+3)
#define hosts for(int i=1;i<=PALETTE;i++)
static int toolID=STUDIO;
static int tabFirst;
#define LEN(a) (sizeof(a)/sizeof((a)[0]))
#define cp(d,s) do{wcsncpy(d,s,LEN(d)-1);(d)[LEN(d)-1]=0;}while(0)
#define eq(a,b) (!wcscmp(a,b))
#define loop for(int i=1;i<=N;i++)
#define each for(int j=0;j<4;j++)
#define RGB(a) (((a&255)<<16)|(a&65280)|((a>>16)&255))
typedef struct {
    W id[48], name[64], url[320], note[120], group[40];
    int pin;
} Account;
typedef struct {
    U magic;
    int dark, fold, mode, slot[4], order[N], rx, ry;
    Account a[N+1];
} Config;
static Config c, backup;
static W root[320], chrome[400], path[600], tmp[600], downloads[400], shots[400], profiles[400], buf[1200], msg[160];
static H hubIcon;
static H win, font, bold, small, title, edit[5], paper, process[N+4], hw[N+4];
static U pid[N+4], since[N+4], due, quitTime;
static int nh,manual;
static int page, editing, focus, scroll, filter, zoom=-1, width, height, left, drag, down, hot, closing;
static Rect pane[4];
static W *platform(int i) {
    switch(i) {
        case 1:return L"ChatGPT";
        case 2:return L"Gemini";
        case 3:return L"Google Flow";
        case 4:return L"Meta AI";
        case 5:return L"Claude";
        case 6:return L"Grok";
        case 7:return L"Muse AI";
        default:return L"自定义网站";
    }
}

static W *url(int i) {
    switch(i) {
        case 1:return L"https://chatgpt.com";
        case 2:return L"https://gemini.google.com";
        case 3:return L"https://labs.google/fx/tools/flow";
        case 4:return L"https://www.meta.ai";
        case 5:return L"https://claude.ai";
        case 6:return L"https://grok.com";
        case 7:return L"https://muse.ai";
        default:return L"https://";
    }
}

static int site(int i) {
    for(int k=1;k<=7;k++)if(eq(c.a[i].url, url(k)))return k;
    return 8;
}

static int valid(W*s) {
    if(wcsstr(s, L"https://")!=s||!s[8]||s[8]=='/'||s[8]=='.')return 0;
    for(;*s;s++)if(*s<=32||wcschr(L"\"\\@<>", *s))return 0;
    return 1;
}

static int distinctID(int i){
    if(!c.a[i].id[0])return 1;
    for(int k=1;k<i;k++)if(eq(c.a[k].id,c.a[i].id))return 0;
    return 1;
}
static int safe(W*s) {
    if(!*s||eq(s,L"con")||eq(s,L"prn")||eq(s,L"aux")||eq(s,L"nul"))return 0;
    if((wcsstr(s,L"com")==s||wcsstr(s,L"lpt")==s)&&s[3]>='0'&&s[3]<='9'&&!s[4])return 0;
    for(;*s;s++)if(!((*s>='0'&&*s<='9')||(*s>='a'&&*s<='z')||*s=='-'))return 0;
    return 1;
}

static void paint(void) {
    InvalidateRect(win, 0, 0);
}

static void note(W*s) {
    cp(msg, s);
    paint();
}

static void warn(W*s) {
    MessageBoxW(win, s, L"AI聚合工作台", 48);
}

static int ask(W*s) {
    return MessageBoxW(win, s, L"AI聚合工作台", 4|256|32)==6;
}

static U readfile(W*p, void*d, U n) {
    U got=0;
    H f=CreateFileW(p, 0x80000000, 1, 0, 3, 128, 0);
    if(f!=-1) {
        ReadFile(f, d, n, &got, 0);
        CloseHandle(f);
    }
    return got;
}

static int writefile(W*p, void*d, U n, void*d2, U n2, int create) {
    H f=CreateFileW(p, 0x40000000, 0, 0, create, 128, 0);
    if(f==-1)return 0;
    U m;
    int ok=WriteFile(f, d, n, &m, 0)&&m==n&&(!n2||(WriteFile(f, d2, n2, &m, 0)&&m==n2));
    CloseHandle(f);
    if(!ok)DeleteFileW(p);
    return ok;
}

static int save(void) {
    // Keep one last-known configuration, without copying Chrome profile data.
    static W prior[400];
    if(backup.magic==4041){
        wsprintfW(prior,L"%s\\hub4.previous",root);
        CopyFileW(path,prior,0);
    }
    if(writefile(tmp, &c, sizeof c, 0, 0, 2)&&MoveFileExW(tmp, path, 9)) {
        backup=c;
        return 1;
    }
    c=backup;
    warn(L"无法保存配置。请检查目录权限和磁盘空间。");
    return 0;
}

static W legacy[1024000];
static char raw[1024000];
static W* field(W*s, W*key, W*out, int cap) {
    s=wcsstr(s, key);
    if(!s||!(s=wcschr(s, ':'))||!(s=wcschr(s, '"')))return 0;
    int n=0;
    for(++s;*s&&*s!='"';s++) {
        if(*s=='\\') {
            s++;
            if(!*s)return 0;
            if(*s=='u') {
                int v=0;
                for(int z=0;z<4;z++) {
                    int a=*++s;
                    if(!((a>='0'&&a<='9')||((a|32)>='a'&&(a|32)<='f')))return 0;
                    v=v*16+(a<='9'?a-'0':(a|32)-87);
                }
                if(!v||n>=cap-1)return 0;out[n++]=v;
                continue;
            }
        }
        if(n>=cap-1)return 0;out[n++]=*s;
    }
    out[n]=0;
    return *s?s+1:0;
}

// Only import V0.3 once. Keep config.json intact so users can return to the previous version.
static void load(void) {
    wsprintfW(path, L"%s\\hub4.dat", root);
    wsprintfW(tmp, L"%s\\hub4.tmp", root);
    if(GetFileAttributesW(path)!=~0u) {
        if(readfile(path, &c, sizeof c)!=sizeof c||c.magic!=4041||c.mode<1||c.mode>10)goto bad;
        int seen[N+1]={0};
        for(int z=0;z<N;z++) {
            int i=c.order[z];
            if(i<1||i>N||seen[i]++)goto bad;
            Account*a=&c.a[i];
            if(a->id[47]||a->url[319]||a->name[63]||a->note[119]||a->group[39]||(a->id[0]&&(!safe(a->id)||!valid(a->url))))goto bad;
        }
        loop if(!distinctID(i))goto bad;
        if(c.rx<290||c.rx>710||c.ry<290||c.ry>710)goto bad;
        each {
            int i=c.slot[j];
            if(i<0||i>N||(i&&!c.a[i].id[0]))goto bad;
            for(int k=0;k<j;k++)if(i&&c.slot[k]==i)goto bad;
        }
        backup=c;
        return;
    }
    c.magic=4041;
    c.mode=1;
    c.rx=c.ry=500;
    loop c.order[i-1]=i;
    wsprintfW(buf, L"%s\\config.json", root);
    if(GetFileAttributesW(buf)!=~0u) {
        U n=readfile(buf, raw, sizeof raw-1);
        if(!n||n>=sizeof raw-1||!MultiByteToWideChar(65001, 8, raw, n, legacy, LEN(legacy)-1))goto bad;
        W*s=legacy;
        c.dark=wcsstr(s, L"\"Dark\": true")!=0;
        int i=0;
        while((s=wcsstr(s, L"\"Name\""))) {
            if(++i>N)goto bad;
            Account*a=&c.a[i];
            if(!(s=field(s, L"\"Name\"", a->name, 64))||!(s=field(s, L"\"URL\"", a->url, 320))||!(s=field(s, L"\"ID\"", a->id, 48))||!safe(a->id)||!valid(a->url)||!distinctID(i))goto bad;
        }
    }
    else for(int i=1;i<=7;i++) {
        cp(c.a[i].name, platform(i));
        cp(c.a[i].url, url(i));
        wsprintfW(c.a[i].id, L"default-%d", i-1);
    }
    if(!save())ExitProcess(1);
    return;
    bad:warn(L"配置无法安全读取。请检查 AI聚合工作台 数据目录，原数据未覆盖。");
    ExitProcess(1);
}

static void revealFile(W*args){
    W explorer[300];U n=GetWindowsDirectoryW(explorer,260);
    if(!n||n>=260){warn(L"找不到系统资源管理器");return;}
    for(int k=0;k<LEN(L"\\explorer.exe");k++)explorer[n+k]=L"\\explorer.exe"[k];
    if(ShellExecuteW(win,L"open",explorer,args,0,1)<=32)warn(L"无法定位文件");
}
static int running(int i) {
    return process[i]&&WaitForSingleObject(process[i], 0)==258;
}

static H clip[N+4];
static int edge=8,topCrop=32;
static W cropfile[400];
static void loadCrop(void){
    wsprintfW(cropfile,L"%s\\frame042.dat",root);
    int v[2];
    if(readfile(cropfile,v,sizeof v)==sizeof v&&v[0]>=7&&v[0]<=20&&v[1]>=30&&v[1]<=70){
        edge=v[0];topCrop=v[1];
    }
}
static Rect inset(int w,int h,int dpi,int side,int top){
    int a=(side*dpi+48)/96,b=(top*dpi+48)/96;
    return (Rect){-a,-b,w+a,h+a};
}
static int headerHeight(int w){return w<420?66:42;}
static int clockWidth(int w){return w<420?0:w>=595?222:145;}
#include "dock.inc"

// Only reparent top-level Chrome windows belonging to the process we launched.
static int findChrome(H h, H i) {
    U p=0;
    W cls[80];
    GetWindowThreadProcessId(h, &p);
    if(p==pid[i]&&IsWindowVisible(h)&&!GetWindow(h, 4)&&GetClassNameW(h, cls, 80)&&eq(cls, L"Chrome_WidgetWin_1")) {
        if(!clip[i])clip[i]=CreateWindowExW(0,L"STATIC",L"",0x46000000,0,0,1,1,win,0,GetModuleHandleW(0),0);
        if(!clip[i]){since[i]=0;warn(L"浏览器容器创建失败");return 0;}
        ShowWindowAsync(h,0);
        if(!attach(h,clip[i])){
            since[i]=0;
            PostMessageW(h,16,0,0);
            note(L"Chrome 无法固定到此格，请关闭旧版后重新打开");
            return 0;
        }
        hw[i]=h;
        since[i]=0;

        return 0;
    }
    return 1;
}

static int popup(H m);
static int folderOK(const W*);
#include "downloads.inc"
#include "folders.inc"
static void launch(int i) {
    if(!i||!c.a[i].id[0]||owned(i)||since[i])return;
    if(!*chrome) {
        warn(L"请先安装 Google Chrome 官方稳定版。");
        return;
    }
    if(running(i)) {
        since[i]=GetTickCount()|1;
        return;
    }
    if(process[i]) {
        CloseHandle(process[i]);
        process[i]=0;
    }
    static W dir[460], pref[540], cmd[2000];
    wsprintfW(dir, L"%s\\%s", profiles, c.a[i].id);
    CreateDirectoryW(dir, 0);
    wsprintfW(pref, L"%s\\Default", dir);
    CreateDirectoryW(pref, 0);
    wsprintfW(pref, L"%s\\Default\\Preferences", dir);
    if(!isFolder(downloads))note(L"下载目录不可用，请在下载中心重新选择");
    else if((customDL||GetFileAttributesW(pref)==~0u)&&!updatePref(pref))
        warn(L"此账号下载设置未能更新，请检查目录权限或关闭对应浏览器后重试。");
    Startup st={.size=104};
    Process pr={0};
    wsprintfW(cmd, L"\"%s\" --user-data-dir=\"%s\" --no-first-run --no-default-browser-check --disable-background-mode --app=\"%s\"", chrome, dir, c.a[i].url);
    if(!CreateProcessW(chrome, cmd, 0, 0, 0, 0, 0, 0, &st, &pr)) {
        warn(L"Google Chrome 启动失败");
        return;
    }
    CloseHandle(pr.thread);
    pid[i]=pr.pid;
    process[i]=pr.process;
    since[i]=GetTickCount()|1;
}

#include "audio.inc"
#include "toolhost.inc"
// Modes 1..10 determine how many saved slots are visible. Hidden slots retain their IDs.
static int count(void) {
    return c.mode==1?1:c.mode<4?2:(c.mode==4||c.mode>=8)?4:3;
}

static W* modes(int i) {
    switch(i) {
        case 1:return L"单屏";
        case 2:return L"左右双屏";
        case 3:return L"上下双屏";
        case 4:return L"四宫格";
        case 5:return L"左大右二";
        case 6:return L"上大下二";
        case 8:return L"左大右三";
        case 9:return L"左三右大";
        case 10:return L"上大下三";
        default:return L"三列";
    }
}

static int clamp(int x, int a, int b) {
    return x<a?a:x>b?b:x;
}

static void geometry(void) {
    left=c.fold?0:224;
    int x=left+10, y=106, w=width-x-10, h=height-y-48;
    int a=clamp(w*c.rx/1000, 220, w-220), b=clamp(h*c.ry/1000, 160, h-160);
    each pane[j]=(Rect){0};
    for(int j=0;j<count();j++) {
        if(zoom>=0&&zoom!=j)continue;
        Rect r={x,y,x+w,y+h};
        if(zoom<0) {
            if(c.mode==8||c.mode==9){
                int onRight=c.mode==8?j!=0:j==0;
                if(onRight)r.x=x+a+4;else r.r=x+a-4;
                if(j){r.y=y+(h+6)*(j-1)/3;r.b=y+(h+6)*j/3-6;}
            }else if(c.mode==10){
                if(!j)r.b=y+b-4;
                else {r.y=y+b+4;r.x=x+(w+6)*(j-1)/3;r.r=x+(w+6)*j/3-6;}
            }else if(c.mode==7) {
                r.x=x+w*j/3;
                r.r=x+w*(j+1)/3;
            }
            else {
                int col=c.mode==5?j>0:c.mode==6?j==2:j%2, row=c.mode==5?j==2:c.mode==6?j>0:c.mode==3?j:j/2;
                if(c.mode==2||c.mode==4||c.mode==5||(c.mode==6&&j)) {
                    if(col)r.x=x+a+4;
                    else r.r=x+a-4;
                }
                if(c.mode==3||c.mode==4||c.mode==6||(c.mode==5&&j)) {
                    if(row)r.y=y+b+4;
                    else r.b=y+b-4;
                }
            }
        }
        pane[j]=r;
    }
}

static void hidePane(int i){

    ShowWindow(clip[i],0);
}
static void place(void) {
    nh=0;
    geometry();
    for(int t=STUDIO;t<=PALETTE;t++)if(owned(t)){
        if(page==4&&t==toolID){
            SetWindowPos(clip[t],0,6,104,width-12,height-152,0x54);
            lockWindow(t,width-12,height-152,1);
        }else hidePane(t);
    }
    loop if(owned(i)) {
        int on=0;
        each if(!page&&c.slot[j]==i&&pane[j].r) {
            Rect r=pane[j];
            on=1;
            int w=r.r-r.x-4,h=r.b-r.y-headerHeight(r.r-r.x)-2;
            if(w<=0||h<=0)continue;
            SetWindowPos(clip[i],0,r.x+2,r.y+headerHeight(r.r-r.x),w,h,0x54);
            lockWindow(i,w,h,1);
        }
        if(!on)hidePane(i);
    }
    for(int k=0;k<5;k++) {
        int on=(page==1&&k==0)||(page==2&&k<4);
        if(on)MoveWindow(edit[k], page==1?36:width/2-236, page==1?86:164+k*68, page==1?width-300:472, 26, 1);
        ShowWindow(edit[k], on?5:0);
    }
    paint();
}

static void restore(void) {
    if(manual)launch(c.slot[focus]);
    else for(int j=0;j<count();j++)launch(c.slot[j]);
    place();
}

static void chooseSlot(int i) {
    each if(c.slot[j]==i&&j!=focus&&i) {
        c.slot[j]=c.slot[focus];
        break;
    }
    c.slot[focus]=i;
}

static void assign(int i) {
    chooseSlot(i);
    page=0;
    scroll=0;
    save();
    restore();
}

static void stop(int i) {
    each if(c.slot[j]==i)c.slot[j]=0;
    if(mutedAccount[i]){muteSessions(i,0);mutedAccount[i]=0;}
    if(owned(i))PostMessageW(hw[i], 16, 0, 0);
    save();
    place();
}

static void poll(void) {
    reapBat();
    int change=0;
    hosts if(process[i]) {
        if(!running(i)) {
            if(since[i])note(L"启动结束，检查是否已有同账号的 Chrome 实例");
            CloseHandle(process[i]);
            if(i<=N)mutedAccount[i]=0;
            process[i]=hw[i]=since[i]=0;
            if(clip[i])ShowWindow(clip[i],0);
            change=1;
            continue;
        }
        if(tracked(i)&&!owned(i)&&!closing){
            ShowWindowAsync(hw[i],0);
            if(!attach(hw[i],clip[i])){
                note(L"固定失败，已隐藏脱离窗口。请保存其他任务后退出重试");
                continue;
            }
            change=1;
        }
        if(hw[i]&&!tracked(i)) {
            if(clip[i])ShowWindow(clip[i],0);
            hw[i]=0;
            change=1;
        }
        if(since[i]) {
            EnumWindows(findChrome, i);
            if(hw[i]) {
                change=1;
                if(closing)PostMessageW(hw[i], 16, 0, 0);
            }
            else if((int)(GetTickCount()-since[i])>30000) {
                since[i]=0;
                note(L"未找到可嵌入的窗口，请关闭该账号浏览器再试");
            }
        }
    }
    if(change)place();else if(!IsIconic(win)&&page==4&&owned(toolID))lockWindow(toolID,width-12,height-152,0);else checkDock();
    if(!closing)audioPoll();
}

static void openDir(W*s) {
    if(isFolder(s))ShellExecuteW(win, L"open", s, 0, 0, 1);
}




typedef struct {
    Rect r;
    int id;
} Hit;
static Hit hits[1024];
static H dc;
static U bg, panel, ink, muted, accent, tint, over;
static void box(int x, int y, int w, int h, int radius, U color) {
    if(w<=0||h<=0)return;
    H b=CreateSolidBrush(color), old=SelectObject(dc, b);
    SelectObject(dc, GetStockObject(8));
    RoundRect(dc, x, y, x+w, y+h, radius, radius);
    SelectObject(dc, old);
    DeleteObject(b);
}

static void text(int x, int y, int w, int h, W*s, H f, U color, int center) {
    if(w<1)return;
    Rect r={x,y,x+w,y+h};
    SelectObject(dc, f);
    SetTextColor(dc, color);
    DrawTextW(dc, s, -1, &r, 0x8824|center);
}

#include "style.inc"

static void button(int id, int x, int y, int w, int h, W*s, int on) {
    if(w<1)return;
    hits[nh++]=(Hit) {
        {
            x, y, x+w, y+h
        }
        , id
    }
    ;
    int tab=id>=100&&id<140&&id%10==0;
    int card=id>=1001&&id<=1000+N;
    int pressed=down==id;
    int main=on&&!tab;
    U normal=(id>=101&&id<140)?blend(panel,bg,62):panel;
    U base=pressed?over:hot==id?over:normal;
    if(pressed)y++;
    if(card||main)box(x,y+2,w,h,20,blend(bg,accent,main?16:6));
    if(main){
        U end=RGB(0x8052de);
        satin(x,y,w,h,card?21:18,pressed?RGB(0x393eae):hot==id?RGB(0x596cf4):accent,end);
        if(card){star(x+w-18,y+15,6,blend(end,0xffffff,55));dot(x+w-28,y+9,1,0xffffff);}
    }else if(tab){
        box(x,y,w,h,16,on?tint:base);
    }else{
        box(x,y,w,h,card?20:16,blend(base,muted,hot==id?26:12));
        box(x+1,y+1,w-2,h-2,card?18:14,base);
    }
    text(x+4,y,w-8,h,s,on?bold:font,main?0xffffff:tab&&on&&!c.dark?RGB(0x4141b2):ink,1);
}

static int hit(int x, int y) {
    for(int k=nh-1;k>=0;k--) {
        Rect r=hits[k].r;
        if(x>=r.x&&x<r.r&&y>=r.y&&y<r.b)return hits[k].id;
    }
    return 0;
}

static void theme(void) {
    bg=c.dark?RGB(0x11131d):RGB(0xf1f3fa);
    panel=c.dark?RGB(0x202434):0xffffff;
    ink=c.dark?RGB(0xf1f4ff):RGB(0x1d2541);
    muted=c.dark?RGB(0xa6b1cc):RGB(0x626e89);
    accent=c.dark?RGB(0x7166ee):RGB(0x4654dc);
    tint=c.dark?RGB(0x302e52):RGB(0xe4e5fc);
    over=c.dark?RGB(0x38435c):RGB(0xdce3ff);
    if(paper)DeleteObject(paper);
    paper=CreateSolidBrush(panel);
    for(int k=0;k<5;k++)InvalidateRect(edit[k], 0, 1);
}

static int results[N], total;
static void cards(int manage) {
    int x=manage?24:12, y=manage?134:157, w=manage?width-48:200, step=manage?66:58;
    W q[120]={0};
    if(manage)GetWindowTextW(edit[0], q, 120);
    total=0;
    for(int pin=1;pin>=0;pin--)for(int k=0;k<N;k++) {
        int i=c.order[k];
        Account*a=&c.a[i];
        if(!*a->id||pin!=a->pin)continue;
        if(manage&&filter&&site(i)!=filter)continue;
        wsprintfW(buf, L"%s %s %s %s", a->name, platform(site(i)), a->note, a->group);
        if(*q&&!wcsstr(buf, q))continue;
        results[total++]=i;
    }
    int rows=clamp((height-y-48)/step, 1, 48);
    scroll=clamp(scroll, 0, total>rows?total-rows:0);
    for(int k=scroll;k<total&&k<scroll+rows;k++, y+=step) {
        int i=results[k], p=site(i), on=!manage&&c.slot[focus]==i;
        Account*a=&c.a[i];
        button(1000+i, x, y, w, step-7, L"", on);
        badge(x+10,y+(step-41)/2,p);
        int live=owned(i);
        dot(x+41,y+(step-7)/2+13,6,on?accent:panel);
        dot(x+41,y+(step-7)/2+13,4,live?RGB(0x20c999):since[i]?RGB(0xffac50):RGB(0xabb4ca));
        wsprintfW(buf,L"%s%s",a->pin?L"★  ":L"",a->name);
        text(x+54,y+5,manage?w-440:w-88,22,buf,bold,on?0xffffff:ink,0);
        W*state=live?L"运行中":since[i]?L"启动中":L"未打开";
        if(eq(a->name,platform(p)))cp(buf,state);
        else wsprintfW(buf,L"%s · %s",platform(p),state);
        text(x+54,y+26,manage?160:w-60,20,buf,small,on?RGB(0xe4eaff):muted,0);
        if(manage) {
            wsprintfW(buf, L"%s    %s", a->group, a->note);
            text(x+225, y+24, w-530, 24, buf, font, muted, 0);
            button(2000+i, x+w-283, y+12, 62, 34, a->pin?L"取消星标":L"置顶", a->pin);
            button(3000+i, x+w-215, y+12, 62, 34, L"编辑", 0);
            button(4000+i, x+w-147, y+12, 62, 34, L"关闭", 0);
            button(5000+i, x+w-79, y+12, 68, 34, L"更多 ▾", 0);
        }
    }
    if(!total)text(x, y, w, 40, L"没有匹配账号", font, muted, 1);
    if(total>rows) {
        int t=manage?134:157;
        box(x+w+2, t+scroll*rows*step/total, 4, rows*step*rows/total+2, 4, muted);
    }
}

typedef struct {
    U attrs, t[6], high, low, res[2];
    W name[260], shortName[14];
} File;
static File files[1024];
static int nf;
static void scan(void) {
    wsprintfW(buf, L"%s\\*", downloads);
    File f;
    H h=FindFirstFileW(buf, &f);
    nf=0;
    if(h!=-1) {
        do {
            if(f.attrs&16)continue;
            int z=nf;
            while(z>0&&(files[z-1].t[5]<f.t[5]||(files[z-1].t[5]==f.t[5]&&files[z-1].t[4]<f.t[4]))) {
                files[z]=files[z-1];
                z--;
            }
            files[z]=f;
            nf++;
        }
        while(nf<1024&&FindNextFileW(h, &f));
        FindClose(h);
    }
}

static void drawFiles(void) {
    text(24, 70, 280, 42, L"下载中心", title, ink, 0);
    button(14, width-244, 70, 90, 40, L"刷新", 0);
    button(15, width-146, 70, 120, 40, L"打开文件夹", 1);
    button(18,width-386,70,132,40,L"更改下载目录",1);
    button(19,width-498,70,102,40,L"系统下载",0);
    text(24,113,106,32,L"默认下载位置",small,muted,0);
    text(130,113,width-154,32,downloads,font,ink,0);
    text(24,145,width-48,26,L"图片、视频和其他文件共用此目录。更改后，已运行的账号需关闭并重新打开。",small,muted,0);
    int rows=clamp((height-226)/52,1,60);
    scroll=clamp(scroll, 0, nf>rows?nf-rows:0);
    if(!nf)text(24, 186, width-48, 60, L"暂无文件 · 此处显示共享下载目录中的文件", font, muted, 1);
    for(int k=scroll;k<nf&&k<scroll+rows;k++) {
        int y=180+(k-scroll)*52;
        File*f=&files[k];
        box(24, y, width-48, 44, 16, panel);
        text(40, y, width-350, 44, f->name, font, ink, 0);
        wsprintfW(buf, L"%s   %u KB", wcsstr(f->name, L".crdownload")?L"未完成":L"", f->high*4194304u+f->low/1024);
        text(width-300, y, 164, 44, buf, small, muted, 0);
        button(6000+k, width-126, y+5, 90, 34, L"定位文件", 0);
    }
}

static void render(void) {
    nh=0;
    SetBkMode(dc, 1);
    Rect all={0,0,width,height};
    H brush=CreateSolidBrush(bg);
    FillRect(dc, &all, brush);
    DeleteObject(brush);
    box(0,0,width,57,0,blend(panel,bg,25));
    box(0,56,width,2,0,blend(bg,muted,16));
    brand(14,10);
    text(57, 9, 112, 40, L"AI聚合工作台", bold, ink, 0);
    hits[nh++]=(Hit){{12,6,166,51},17};
    button(1, 174, 12, 68, 34, L"工作台", !page);
    button(2, 250, 12, 82, 34, L"账号管理", page==1||page==2);
    button(20,340,12,105,34,L"✦ 创作工具",page==4&&toolID==STUDIO);
    if(width>=1140){
        button(25,453,12,119,34,L"工作量计算器",page==4&&toolID==WORK);
        button(26,580,12,110,34,L"配色生成器",page==4&&toolID==PALETTE);
    }
    Time t;
    GetLocalTime(&t);
    wsprintfW(buf, L"本地时间   %04d-%02d-%02d  %02d:%02d:%02d", t.year, t.month, t.day, t.h, t.m, t.s);
    box(width-443,13,269,32,28,bg);
    dot(width-425,29,8,muted);dot(width-425,29,6,bg);
    box(width-426,24,3,7,2,muted);box(width-426,29,6,3,2,muted);
    text(width-423, 13, 249, 32, buf, bold, ink, 1);
    button(3, width-166, 12, 80, 34, L"整窗截图", 1);
    button(4, width-78, 12, 64, 34, c.dark?L"浅色":L"深色", 0);
    button(5, width-106, height-39, 94, 32, L"下载中心", 0);
    button(24,width-314,height-39,98,32,L"中文输入",0);
    button(6, width-208, height-39, 94, 32, L"截图目录 ▾", 0);
    if(!page||page==4){
        int totalTabs=0,tabs[N];
        for(int pass=1;pass>=0;pass--)for(int z=0;z<N;z++){
            int i=c.order[z];
            if(c.a[i].id[0]&&c.a[i].pin==pass)tabs[totalTabs++]=i;
        }
        int extra=width<1140?245:0;
        if(extra){
            button(25,52,62,119,32,L"工作量计算器",page==4&&toolID==WORK);
            button(26,179,62,110,32,L"配色生成器",page==4&&toolID==PALETTE);
        }
        int visible=clamp((width-108-extra)/114,1,N);
        tabFirst=clamp(tabFirst,0,totalTabs>visible?totalTabs-visible:0);
        button(21,12,62,34,32,L"‹",0);
        for(int t=0;t<visible&&tabFirst+t<totalTabs;t++){
            int i=tabs[tabFirst+t];
            button(8000+i,52+extra+t*114,62,108,32,c.a[i].name,!page&&i==c.slot[focus]);
        }
        button(22,width-46,62,34,32,L"›",0);
    }
    if(!page) {
        if(!c.fold) {
            box(5,100,214,height-143,23,blend(bg,panel,45));
            button(7, 12, 106, 200, 40, L"＋  新增独立账号", 1);
            cards(0);
        }
        button(8, 12, height-39, 76, 32, c.fold?L"展开 ›":L"‹ 收起", 0);
        wsprintfW(buf, L"%s  ▾", modes(c.mode));
        button(9, 96, height-39, 108, 32, buf, 1);
        button(16,212,height-39,76,32,L"固定 ▾",0);
        text(298, height-39, width-624, 32, msg, small, muted, 0);
        each if(pane[j].r) {
            Rect r=pane[j];
            int x=r.x, y=r.y, w=r.r-x, h=r.b-y, i=c.slot[j], n=w>=595?7:4;
            int cw=clockWidth(w);
            box(x, y, w, h, 18, j==focus?tint:panel);
            if(j==focus)box(x+1, y+9, 4, 24, 4, accent);
            wsprintfW(buf, L"%d   %s  ▾", j+1, i?c.a[i].name:L"选择 AI 与账号");
            int tabWidth=w-16-n*36-cw;
            if(tabWidth>232)tabWidth=232;
            button(100+j*10,x+8,y+5,tabWidth,32,buf,j==focus);
            if(w-16-n*36-tabWidth-cw>100){
                int dx=x+tabWidth+24;
                dot(dx,y+21,3,i&&owned(i)?RGB(0x21bd97):muted);
                text(dx+9,y+6,72,30,i&&owned(i)?L"运行中":L"待打开",small,muted,0);
            }
            int tx=r.r-5-3*36-cw;
            if(cw==222||!cw){
                wsprintfW(buf,L"本地时间  %04d-%02d-%02d  %02d:%02d:%02d",t.year,t.month,t.day,t.h,t.m,t.s);
                text(cw?tx:x+2,cw?y+5:y+39,cw?cw:w-4,cw?32:25,buf,small,ink,1);
            }else{
                wsprintfW(buf,L"%04d-%02d-%02d",t.year,t.month,t.day);
                text(tx,y+3,cw,17,buf,small,muted,1);
                wsprintfW(buf,L"本地时间  %02d:%02d:%02d",t.h,t.m,t.s);
                text(tx,y+20,cw,18,buf,small,ink,1);
            }
            for(int k=1;k<=n;k++) {
                int a=k==n-2?8:k>n-2?k+6-n:k+7-n;
                button(100+j*10+a, r.r-5-(n-k+1)*36-(k<n-2?cw:0), y+5, 32, 32, a==8?L"截":a==1?L"‹":a==2?L"›":a==3?L"↻":a==4?(mutedAccount[i]?L"开":L"静"):a==5?(zoom<0?L"＋":L"－"):L"×", a==4&&mutedAccount[i]);
            }
            if(!owned(i)) {
                box(x+2, y+headerHeight(w), w-4, h-headerHeight(w)-2, 14, panel);
                int mid=y+h/2;
                if(h>296&&w>225)emptyArt(x+w/2,mid-78);
                if(h>186)text(x+6, mid-30, w-12, 32, i?c.a[i].name:L"选择此窗口使用的 AI", bold, ink, 1);
                button(100+j*10+7, x+w/2-72, mid+7, 144, 36, i?(since[i]?L"正在打开…":L"重新打开"):L"选择账号  ▾", 1);
            }
        }
    }
    else if(page==4){
        if(!owned(toolID)){
            text(20,height/2-60,width-40,46,since[toolID]?L"正在加载…":(toolID==PALETTE?L"配色生成器":toolID==WORK?L"工作量计算器":L"创作工具"),title,ink,1);
            button(toolID==PALETTE?26:toolID==WORK?25:20,width/2-70,height/2,140,38,L"打开工具",1);
        }
        button(23,12,height-39,190,32,L"达芬奇补丁还原.bat",0);
        text(215,height-39,width-545,32,L"原版脚本在独立窗口运行   ·   点击上方 AI 标签返回",small,muted,0);
    }
    else if(page==3)drawFiles();
    else if(page==1) {
        box(24, 78, width-280, 42, 16, panel);
        button(10, width-247, 78, 100, 42, filter?platform(filter):L"全部平台 ▾", 0);
        button(7, width-137, 78, 113, 42, L"＋ 新增账号", 1);
        cards(1);
        text(24, height-39, width-354, 32, L"输入名称、平台、分组或备注搜索    /    拖动卡片排序    /    单击打开", font, muted, 0);
    }
    else {
        int x=width/2-250;
        text(x, 60, 500, 40, editing?L"编辑账号":L"新增独立账号", title, ink, 0);
        button(11, x, 104, 500, 32, editing?L"账号平台固定，保留原登录环境":L"选择平台或自定义网站  ▾", 0);
        for(int k=0;k<4;k++) {
            int y=140+k*68;
            text(x, y, 490, 20, k==0?L"账号名称":k==1?L"官网地址 · HTTPS":k==2?L"备注 / 会员到期日（选填）":L"分组（选填）", small, muted, 0);
            box(x, y+20, 500, 36, 14, panel);
        }
        button(12, x, 426, 132, 40, L"取消", 0);
        button(13, x+144, 426, 356, 40, editing?L"保存修改":L"创建账号并打开官网", 1);
        text(x, 474, 500, 28, L"密码仅在官网输入。每个账号使用独立的 Chrome 数据目录。", small, muted, 0);
    }
}

static int popup(H m) {
    Pt p;
    GetCursorPos(&p);
    int a=TrackPopupMenu(m, 0x102, p.x, p.y, 0, win, 0);
    DestroyMenu(m);
    return a;
}

static int choose(int which) {
    H m=CreatePopupMenu();
    if(which==2)AppendMenuW(m, 0, 10, L"全部平台");
    for(int k=1;k<=(which?8:10);k++)AppendMenuW(m, 0, k, which?platform(k):modes(k));
    return popup(m);
}

static void manage(void) {
    page=1;
    scroll=0;
    SetWindowTextW(edit[0], L"");
    place();
}

static void form(int i) {
    page=2;
    editing=i;
    Account*a=&c.a[i];
    int num=1;
    for(int z=1;z<=N;z++)if(*c.a[z].id&&site(z)==1)num++;
    wsprintfW(buf, L"ChatGPT %02d", num);
    SetWindowTextW(edit[0], i?a->name:buf);
    SetWindowTextW(edit[1], i?a->url:url(1));
    SendMessageW(edit[1], 0xcf, i!=0, 0);
    SetWindowTextW(edit[2], a->note);
    SetWindowTextW(edit[3], a->group);
    place();
    SetFocus(edit[0]);
    SendMessageW(edit[0], 177, 0, -1);
}

static void commit(void) {
    int n=editing;
    if(!n) {
        loop if(!*c.a[i].id) {
            n=i;
            break;
        }
    }
    if(!n) {
        warn(L"已达到 512 个账号的容量");
        return;
    }
    Account a=c.a[n];
    GetWindowTextW(edit[0], a.name, 64);
    GetWindowTextW(edit[1], a.url, 320);
    GetWindowTextW(edit[2], a.note, 120);
    GetWindowTextW(edit[3], a.group, 40);
    if(!*a.name||!valid(a.url)) {
        warn(L"请输入名称与有效的 HTTPS 地址");
        return;
    }
    loop if(i!=n&&c.a[i].id[0]&&eq(a.name, c.a[i].name)&&eq(a.url, c.a[i].url)) {
        warn(L"请为同平台的账号取不同的名称");
        return;
    }
    if(!editing) {
        Time t;
        GetLocalTime(&t);
        wsprintfW(a.id, L"v4-%d%02d%02d-%02d%02d%02d-%u-%d", t.year, t.month, t.day, t.h, t.m, t.s, GetTickCount(), n);
    }
    c.a[n]=a;
    if(save()) {
        if(editing)manage();
        else assign(n);
    }
}

static void more(int i) {
    H m=CreatePopupMenu();
    AppendMenuW(m, 0, 1, L"新增同平台独立账号");
    AppendMenuW(m, 0, 2, L"查看资料目录");
    AppendMenuW(m, 0, 3, L"重置浏览器环境");
    AppendMenuW(m, 0, 4, L"移除账号…");
    int a=popup(m);
    if(!a)return;
    if(a==1) {
        form(0);
        SetWindowTextW(edit[1], c.a[i].url);
        SetWindowTextW(edit[0], L"");
        return;
    }
    W dir[400];
    wsprintfW(dir, L"%s\\%s", profiles, c.a[i].id);
    if(a==2) {
        CreateDirectoryW(dir, 0);
        openDir(dir);
        return;
    }
    if(running(i)) {
        warn(L"请先关闭此账号和关联的 Chrome 窗口，稍后再试。");
        return;
    }
    if(a==3) {
        if(!ask(L"将原浏览器目录移至本地备份并退出此环境的登录？备份仍含会话数据。"))return;
        wsprintfW(buf, L"%s-backup-%u", dir, GetTickCount());
        if(!MoveFileExW(dir, buf, 0))warn(L"无法移动资料目录，请确认目录存在且已关闭浏览器。");
    }
    if(a==4&&ask(L"要移除此账号吗？资料目录会保留。")&&ask(L"再次确认从工作台移除？")) {
        each if(c.slot[j]==i)c.slot[j]=0;
        memset(&c.a[i], 0, sizeof(Account));
        save();
    }
    paint();
}

#include "input.inc"
#include "picker.inc"
#include "preview.inc"

static void action(int id) {
    if(id>8000) {
        assign(id-8000);
        return;
    }
    if(id>=6000&&id<6000+nf) {
        wsprintfW(buf, L"/select,\"%s\\%s\"", downloads, files[id-6000].name);
        revealFile(buf);
        return;
    }
    if(id>=1000) {
        int i=id%1000;
        if(!i||i>N)return;
        switch(id/1000) {
            case 1:assign(i);
            break;
            case 2:c.a[i].pin^=1;
            save();
            break;
            case 3:form(i);
            break;
            case 4:stop(i);
            break;
            case 5:more(i);
        }
        paint();
        return;
    }
    if(id>=100) {
        int j=(id-100)/10, k=id%10;
        focus=j;
        int i=c.slot[j];
        if(k==0||(!i&&k==7))openPicker(0,j);
        else if(k==7)launch(i);
        else if(k==8)capturePane(j);
        else if(k==4)toggleMute(i);
        else if(k==5) {
            zoom=zoom<0?j:-1;
            place();
        }
        else if(k==6&&i)stop(i);
        else if(owned(i))PostMessageW(hw[i], 0x319, hw[i], k<<16);
        paint();
        return;
    }
    switch(id) {
        case 1:page=scroll=0;
        place();
        break;
        case 2:case 12:manage();
        break;
        case 3:capture();
        break;
        case 4:c.dark^=1;
        save();
        theme();
        paint();
        break;
        case 5:case 14:page=3;
        scroll=0;
        scan();
        place();
        break;
        case 16:{
            H menu=CreatePopupMenu();
            wsprintfW(buf,L"左右及底部 %d  /  顶部 %d",edge,topCrop);
            AppendMenuW(menu,3,0,buf);
            AppendMenuW(menu,0,1,L"重新固定 · 标准裁剪（8 / 32）");
            AppendMenuW(menu,0,2,L"窄边裁剪（7 / 30）");
            AppendMenuW(menu,0,3,L"加宽裁剪（10 / 36）");
            AppendMenuW(menu,0,4,L"多裁边缘 1 像素");
            AppendMenuW(menu,0,5,L"少裁边缘 1 像素");
            AppendMenuW(menu,0,6,L"多裁顶部 2 像素");
            AppendMenuW(menu,0,7,L"少裁顶部 2 像素");
            int n=popup(menu);
            if(!n)break;
            if(n<=3){edge=n==3?10:n==2?7:8;topCrop=n==3?36:n==2?30:32;}
            if(n==4||n==5)edge=clamp(edge+(n==4?1:-1),7,20);
            if(n==6||n==7)topCrop=clamp(topCrop+(n==6?2:-2),30,70);
            int v[]={edge,topCrop};
            if(!writefile(cropfile,v,sizeof v,0,0,2))warn(L"裁剪设置未能保存");
            place();
            break;
        }
        case 18:case 19:
        if(id==18)chooseDirectory(1);else selectPath(defaultDL,1);
        scroll=0;scan();paint();break;
        case 15:if(isFolder(downloads))openDir(downloads);else warn(L"目录不存在，请更改下载目录");
        break;
        case 6:folderMenu();
        break;
        case 7:form(0);
        break;
        case 8:c.fold^=1;
        save();
        place();
        break;
        case 9: {
            int n=choose(0);
            if(n) {
                c.mode=n;
                zoom=-1;
                focus=0;
                save();
                restore();
            }
        }
        break;
        case 10:openPicker(2,focus);break;
        case 11:if(!editing)openPicker(1,focus);break;
        case 20:case 25:case 26:toolID=id==26?PALETTE:id==25?WORK:STUDIO;page=4;studioLaunch(toolID);place();break;
        case 21:tabFirst--;paint();break;
        case 22:tabFirst++;paint();break;
        case 23:runOriginal();break;
        case 24:openWriter();break;
        case 17:MessageBoxW(win,L"AI聚合工作台  0.5.4\nGoogle Chrome 工作台",L"关于 AI聚合工作台",64);break;
        case 13:commit();
        break;
    }
}

static void swap(int a, int b) {
    int x=0, y=0;
    for(int k=0;k<N;k++) {
        if(c.order[k]==a)x=k;
        if(c.order[k]==b)y=k;
    }
    int v=c.order[x];
    c.order[x]=c.order[y];
    c.order[y]=v;
    save();
    paint();
}

static void updateShortcuts(H h){
    static int active;
    H fg=GetForegroundWindow();
    int on=fg==win;

    if(active==on)return;
    active=on;
    if(!on){UnregisterHotKey(h,41);UnregisterHotKey(h,42);}
    else{
        if(!RegisterHotKey(h,41,0x4006,'S'))note(L"截图快捷键不可用，请点击截图按钮");
        RegisterHotKey(h,42,0x4006,'I');
    }
}
// Let Chrome finish processing mouse focus before correcting host-only focus.
static void focusPane(int i,H layout){
    if(i<1||i>PALETTE||GetForegroundWindow()!=win||!owned(i)||!IsWindowVisible(hw[i]))return;
    H cur=GetFocus();
    if(cur!=hw[i]&&!IsChild(hw[i],cur)){
        if(cur&&cur!=win&&cur!=clip[i]&&IsWindowVisible(cur))return;
        SetFocus(hw[i]);cur=GetFocus();
    }
    if(cur!=hw[i]&&!IsChild(hw[i],cur))return;
    U tid=GetWindowThreadProcessId(cur,0);
    if(tid&&layout&&GetKeyboardLayout(tid)!=layout)PostMessageW(cur,0x50,0,layout);
}
static H proc(H h, U m, H a, H b) {
    if(capturing&&(m==0x113||m==16||m==0x312))return 0;
    if(closing&&(m==0x201||m==0x202||m==0x205))return 0;
    int x=(short)b, y=(short)(b>>16);
    switch(m) {
        case 0x8054:
            if(!closing&&a>0&&a<=PALETTE&&hw[a]==b)focusPane((int)a,0);
            return 0;
        case 0x210: // WM_PARENTNOTIFY: give the clicked Chrome pane keyboard focus.
            if(win&&(a&65535)==0x201&&!closing&&(page==0||page==4)){
                Pt pt={x,y}; ClientToScreen(win,&pt);
                H hitWindow=WindowFromPoint(pt);
                hosts if(hw[i]&&owned(i)&&IsWindowVisible(clip[i])&&
                    (hitWindow==hw[i]||IsChild(hw[i],hitWindow))){
                    H cur=GetFocus();
                    if(cur!=hw[i]&&!IsChild(hw[i],cur)){
                        U from=cur?GetWindowThreadProcessId(cur,0):0;
                        H layout=GetKeyboardLayout(from);
                        SetFocus(hw[i]);
                        focusPane(i,layout);
                        PostMessageW(win,0x8054,i,hw[i]);
                    }
                    if(!page)each if(c.slot[j]==i&&pane[j].r){focus=j;paint();}
                    break;
                }
            }
            break;
        case 6:if(win)updateShortcuts(h);break;
        case 0x312:if(a==42&&!closing)openWriter();else if(a==41&&!closing)capture();return 0;
        case 0x24: {
            int*p=(int*)b;
            p[6]=930;
            p[7]=620;
            return 0;
        }
        case 5:if(a!=1&&win) {
            width=b&65535;
            height=(b>>16)&65535;
            place();
        }
        return 0;
        case 20:return 1;
        case 15: {
            unsigned char ps[96];
            H screen=BeginPaint(h, ps);
            if(width>0&&height>0) {
                dc=CreateCompatibleDC(screen);
                H bitmap=CreateCompatibleBitmap(screen, width, height), old=SelectObject(dc, bitmap);
                render();
                BitBlt(screen, 0, 0, width, height, dc, 0, 0, 0xcc0020);
                SelectObject(dc, old);
                DeleteObject(bitmap);
                DeleteDC(dc);
            }
            EndPaint(h, ps);
            return 0;
        }
        case 0x133:case 0x138:SetBkColor(a, panel);
        SetTextColor(a, ink);
        return paper;
        case 0x111:if((a>>16)==768&&page==1) {
            scroll=0;
            paint();
        }
        return 0;
        case 0x20a:scroll+=(short)(a>>16)>0?-1:1;
        paint();
        return 0;
        case 0x200: {
            if(drag) {
                if(drag==1)c.rx=clamp((x-left-10)*1000/(width-left-20), 290, 710);
                else c.ry=clamp((y-106)*1000/(height-154), 290, 710);
                place();
                return 0;
            }
            int n=hit(x, y);
            if(n!=hot) {
                hot=n;
                paint();
            }
            return 0;
        }
        case 0x201:down=hit(x, y);
        SetCapture(win);
        if(!down&&!page&&zoom<0&&x>left&&y>=106&&y<height-48) {
            each if(pane[j].r) {
                Rect r=pane[j];
                if(x>=r.r&&x<=r.r+8&&r.r<width-10&&c.mode!=7&&c.mode!=10&&y>=r.y&&y<=r.b)drag=1;
                if(c.mode!=8&&c.mode!=9&&y>=r.b&&y<=r.b+8&&r.b<height-48&&x>=r.x&&x<=r.r)drag=2;
            }
        }
        paint();
        return 0;
        case 0x202: {
            int n=hit(x, y), d=down;
            down=0;
            ReleaseCapture();
            paint();
            if(drag) {
                drag=0;
                save();
                return 0;
            }
            if(n==d&&n)action(n);
            else if(d>1000&&d<=1000+N&&n>1000&&n<=1000+N)swap(d-1000, n-1000);
            return 0;
        }
        case 0x205: {
            int i=hit(x, y)-1000;
            if(i>0&&i<=N)more(i);
            return 0;
        }
        case 0x113:updateShortcuts(h);poll();
        if(closing) {
            int alive=0;
            hosts if(tracked(i)||since[i])alive=1;
            if(!alive) {
                DestroyWindow(win);
                return 0;
            }
            if(GetTickCount()-quitTime>6000) {
                closing=0;
                note(L"仍有窗口未关闭，请处理网页提示后再退出");
            }
        }
        if((int)(GetTickCount()-due)>=0) {
            due=GetTickCount()+500;
            Rect r={width-410,0,width,52};
            InvalidateRect(win, &r, 0);
            if(!page)each if(pane[j].r){
                Rect b=pane[j];b.b=b.y+headerHeight(b.r-b.x);InvalidateRect(win,&b,0);
            }
        }
        return 0;
        case 16:
        if(closing)return 0;
        int active=0;
        hosts if(tracked(i)||since[i])active++;
        if(active){
            wsprintfW(buf,L"还有 %d 个浏览器窗口正在运行或启动。退出可能中断生成或下载，确定退出？",active);
            if(!ask(buf))return 0;
        }
        loop if(mutedAccount[i]){muteSessions(i,0);mutedAccount[i]=0;}
        closing=1;
        quitTime=GetTickCount();
        hosts if(tracked(i))PostMessageW(hw[i], 16, 0, 0);
        note(L"正在关闭 Chrome 窗口…");
        return 0;
        case 2:PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}

static H face(int size, int weight) {
    return CreateFontW(-size, 0, 0, 0, weight, 0, 0, 0, 1, 0, 0, 5, 0, L"Microsoft YaHei UI");
}

void start(void) {
    SetDefaultDllDirectories(0x800);

    manual=GetKeyState(16)<0;
    SetProcessDPIAware();
    int oleReady=OleInitialize(0)>=0;
    H instance=GetModuleHandleW(0);
    if(!CreateMutexW(0, 0, L"Local\\AIHub04Desktop")||GetLastError()==183) {
        warn(L"请勿重复运行 AI聚合工作台");
        ExitProcess(0);
    }
    W env[320];
    U n=GetEnvironmentVariableW(L"LOCALAPPDATA", env, 320);
    if(!n||n>168) {
        warn(L"本地应用数据路径无效或过长");
        ExitProcess(1);
    }
    wsprintfW(root, L"%s\\AI Hub", env);
    CreateDirectoryW(root, 0);
    initDownloads();
    initFolders();
    wsprintfW(profiles, L"%s\\Profiles", root);
    CreateDirectoryW(profiles, 0);
    for(int k=0;k<3;k++) {
        n=GetEnvironmentVariableW(k==0?L"ProgramFiles":k==1?L"ProgramFiles(x86)":L"LOCALAPPDATA", env, 320);
        if(!n||n>220)continue;
        wsprintfW(chrome, L"%s\\Google\\Chrome\\Application\\chrome.exe", env);
        if(GetFileAttributesW(chrome)!=~0u)break;
        chrome[0]=0;
    }
    load();
    loadCrop();
    font=face(15, 400);
    bold=face(15, 650);
    small=face(13, 400);
    title=face(23, 700);
    hubIcon=LoadImageW(instance,101,1,40,40,0);
    Class inputClass={.proc=writerProc,.inst=instance,.cursor=LoadCursorW(0,32512),.brush=16,.name=L"HubInput051"};
    Class cls={.icon=hubIcon,.proc=proc,.inst=instance,.cursor=LoadCursorW(0,32512),.name=L"AIHubWorkspace04"};
    Class pc={.proc=previewProc,.inst=instance,.cursor=LoadCursorW(0,32649),.name=L"HubShot041"};
    Class pickClass={.style=0x20000,.proc=pickerProc,.inst=instance,.cursor=LoadCursorW(0,32512),.name=L"HubPicker044"};
    if(!RegisterClassW(&inputClass)||!RegisterClassW(&pickClass)||!RegisterClassW(&cls)||!RegisterClassW(&pc)){warn(L"无法初始化工作台组件");ExitProcess(2);}
    win=CreateWindowExW(0, cls.name, L"AI聚合工作台    /    0.5.4    ·    Chrome 固定分屏", 0x02cf0000, 40, 40, 1280, 800, 0, 0, instance, 0);
    if(!win) {
        warn(L"工作台创建失败");
        ExitProcess(3);
    }
    H smallIcon=LoadImageW(instance,101,1,16,16,0);
    if(smallIcon)SendMessageW(win,0x80,0,smallIcon);
    if(hubIcon)SendMessageW(win,0x80,1,hubIcon);
    for(int k=0;k<4;k++) {
        edit[k]=CreateWindowExW(0, L"EDIT", L"", 0x40000080, 0, 0, 10, 10, win, 20+k, instance, 0);
        ImmAssociateContextEx(edit[k],0,0x10);
        SendMessageW(edit[k], 48, font, 1);
        SendMessageW(edit[k], 197, k==0?63:k==1?319:k==2?119:39, 0);
        if(!k)SendMessageW(edit[k], 0x1501, 1, (H)L"搜索名称、平台、分组、备注");
    }
    theme();
    note(L"点击窗口标题选择账号 · 窗口已固定 · 拖动分隔线调整比例");
    ShowWindow(win, 3);
    SetTimer(win, 1, 150, 0);
    if(manual){
        place();
        note(L"已暂缓启动 Chrome · 点击每格的重新打开按钮即可加载");
    }else restore();
    Msg m;
    while(GetMessageW(&m, 0, 0, 0)>0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    if(oleReady)OleUninitialize();
    ExitProcess(0);
}

