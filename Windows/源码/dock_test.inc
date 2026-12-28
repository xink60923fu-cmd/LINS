// Simulate an embedded child, including a moved frame with an exposed caption.
static H styleNow,parentNow;
static Rect actualBounds,masks[4];
static int moves,allocations;
U GetWindowThreadProcessId(H h,U*p){if(p)*p=10;return h==100;}
H GetAncestor(H h,U flag){return parentNow;}
H GetWindowLongPtrW(H h,int k){return k==-16?styleNow:0;}
H SetWindowLongPtrW(H h,int k,H s){if(k==-16)styleNow=s;return 0;}
H SetParent(H h,H p){parentNow=p;return 0;}
U GetDpiForWindow(H h){return 96;}
int ClientToScreen(H h,Pt*p){p->x+=49;p->y+=50;return 1;}
int GetWindowRect(H h,Rect*r){*r=actualBounds;return 1;}
int SetWindowPos(H h,H after,int x,int y,int w,int ht,U flags){
    if(!(flags&3)){
        actualBounds=(Rect){49+x,50+y,49+x+w,50+y+ht};moves++;
    }
    return 1;
}
H CreateRectRgn(int x,int y,int r,int b){
    int id=1+(allocations++%2);masks[id]=(Rect){x,y,r,b};return id;
}
int GetWindowRgn(H h,H g){masks[g]=masks[0];return 2;}
int EqualRgn(H a,H b){return !shifted(masks[a],masks[b]);}
int SetWindowRgn(H h,H g,int repaint){masks[0]=masks[g];return 1;}
int DeleteObject(H h){return 1;}
static int testDock(void){
    hw[1]=100;clip[1]=200;pid[1]=10;
    styleNow=0x90cf0000;
    CHECK(!owned(1));
    CHECK(attach(hw[1],clip[1])&&owned(1));
    actualBounds=(Rect){191,184,1341,850};
    CHECK(lockWindow(1,1054,676,0));
    CHECK(moves==1 && actualBounds.x==41 && actualBounds.y==18);
    CHECK(masks[0].x==8&&masks[0].y==32&&masks[0].r==1062&&masks[0].b==708);
    CHECK(lockWindow(1,1054,676,0)&&moves==1);
    actualBounds.x+=144;styleNow|=0xcf0000;
    CHECK(lockWindow(1,1054,676,0)&&moves==2&&!(styleNow&0xcf0000));
    parentNow=201;
    CHECK(!owned(1)&&!lockWindow(1,1054,676,0));
    CHECK(attach(hw[1],clip[1])&&owned(1));
    pid[1]=11;
    CHECK(!owned(1)&&!lockWindow(1,1054,676,0));
    return 0;
}
static H keyboardFocus,lastLayout;
H GetForegroundWindow(void){return win;}
H GetFocus(void){return keyboardFocus;}
H SetFocus(H h){H before=keyboardFocus;keyboardFocus=h;return before;}
H GetKeyboardLayout(U tid){return 1;}
int PostMessageW(H h,U m,H a,H b){if(m==0x50)lastLayout=b;return 1;}
int IsChild(H parent,H child){return parent==100&&child==101;}
int IsWindowVisible(H h){return h!=0;}
static int testFocus(void){
    win=600;hw[1]=100;pid[1]=10;clip[1]=parentNow=200;
    styleNow=0x44000000;keyboardFocus=win;
    focusPane(1,2);
    CHECK(keyboardFocus==100&&lastLayout==2);
    keyboardFocus=101;lastLayout=0;
    focusPane(1,1);CHECK(keyboardFocus==101&&lastLayout==0);
    keyboardFocus=700;focusPane(1,2);CHECK(keyboardFocus==700);
    keyboardFocus=win;pid[1]=11;focusPane(1,2);CHECK(keyboardFocus==win);
    return 0;
}
