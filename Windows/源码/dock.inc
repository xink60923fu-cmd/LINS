// Only the tracked main app HWND may be docked. Leave login popups alone.
static int tracked(int i) {
    U p=0;
    return hw[i] && GetWindowThreadProcessId(hw[i],&p) && p==pid[i] && clip[i];
}
static H childStyle(H s) {
    // Drop popup, caption, resize frame, system menu, zoom and minimize styles.
    return (s & ~0xa1cf0000LL) | 0x44000000;
}
static int owned(int i) {
    return tracked(i) && GetAncestor(hw[i],1)==clip[i] &&
           (GetWindowLongPtrW(hw[i],-16)&0xc0000000LL)==0x40000000;
}
static int attach(H h,H parent) {
    H original=GetWindowLongPtrW(h,-16);
    H ex=GetWindowLongPtrW(h,-20);
    SetWindowLongPtrW(h,-16,childStyle(original));
    SetWindowLongPtrW(h,-20,ex&~0x8060305LL);
    if(GetAncestor(h,1)!=parent)SetParent(h,parent);
    if(GetAncestor(h,1)!=parent || !(GetWindowLongPtrW(h,-16)&0x40000000)){
        SetWindowLongPtrW(h,-16,original);
        SetWindowLongPtrW(h,-20,ex);
        return 0;
    }
    SetWindowPos(h,0,0,0,0,0,0x4037);
    return 1;
}
static int shifted(Rect actual,Rect expected){
    return actual.x!=expected.x||actual.y!=expected.y||
           actual.r!=expected.r||actual.b!=expected.b;
}
static Rect maskFor(Rect q,int w,int h){
    return (Rect){-q.x,-q.y,w-q.x,h-q.y};
}
static int lockWindow(int i,int w,int h,int force){
    H child=hw[i],parent=clip[i];
    if(w<1||h<1||!owned(i))return 0;
    Rect q=inset(w,h,GetDpiForWindow(win),edge,topCrop);
    H s=GetWindowLongPtrW(child,-16);
    if(childStyle(s)!=s){
        SetWindowLongPtrW(child,-16,childStyle(s));
        force=1;
    }
    Pt p={0,0};
    Rect r;
    if(!GetWindowRect(child,&r)||!ClientToScreen(parent,&p))return 0;
    r.x-=p.x;r.r-=p.x;r.y-=p.y;r.b-=p.y;
    if(force||shifted(r,q)||!(s&0x10000000)){
        SetWindowPos(child,0,q.x,q.y,q.r-q.x,q.b-q.y,0x4074);
    }
    // Clip hit testing as well as paint. Chrome sometimes replaces its region.
    Rect m=maskFor(q,w,h);
    H target=CreateRectRgn(m.x,m.y,m.r,m.b);
    H current=CreateRectRgn(0,0,0,0);
    int same=target&&current&&GetWindowRgn(child,current)>0&&EqualRgn(current,target);
    if(current)DeleteObject(current);
    if(!target)return 0;
    if(same){DeleteObject(target);return 1;}
    if(SetWindowRgn(child,target,1))return 1;
    DeleteObject(target);
    return 0;
}
static void checkDock(void){
    if(page||closing||IsIconic(win))return;
    each if(pane[j].r&&c.slot[j]){
        int i=c.slot[j];
        if(!owned(i))continue;
        Rect r=pane[j];
        if(!lockWindow(i,r.r-r.x-4,r.b-r.y-headerHeight(r.r-r.x)-2,0)){
            note(L"窗口固定失败，请点底部「固定」重新对齐");
        }
    }
}
