// Owned popup above Chrome. Account IDs remain distinct from main toolbar IDs.
enum { PW=466, PH=452, PER=8 };
static H picker;
static int kind,chosenPane,offset,hovered,marked,pressed,num,items[N],subset;
static Hit buttons[28];
static int nb;
static int collectChoices(int mode,int list[],int group){
    int len=0;
    if(mode){
        for(int i=1;i<=8;i++)list[len++]=i;
    }else{
        for(int pin=1;pin>=0;pin--)for(int k=0;k<N;k++){
            int i=c.order[k];
            if(!*c.a[i].id||c.a[i].pin!=pin)continue;
            if(group==1&&!owned(i))continue;
            if(group==2&&!pin)continue;
            list[len++]=i;
        }
    }
    return len;
}
static void populate(void){
    num=collectChoices(kind,items,subset);
    offset=marked=hovered=pressed=0;
    if(!kind)for(int k=0;k<num;k++)if(items[k]==c.slot[chosenPane]){
        offset=k/PER*PER;marked=k-offset+1;
    }
}
static int targetAt(int x,int y){
    for(int k=0;k<nb;k++){
        Rect r=buttons[k].r;
        if(x>=r.x&&x<r.r&&y>=r.y&&y<r.b)return buttons[k].id;
    }
    return 0;
}
static void chip(int id,int x,int y,int w,int h,W*s,int on){
    if(id)buttons[nb++]=(Hit){{x,y,x+w,y+h},id};
    int hover=id&&hovered==id;
    if(id&&id==pressed)y++;
    if(on)satin(x,y,w,h,17,accent,RGB(0x8056dd));
    else box(x,y,w,h,17,hover?over:bg);
    text(x+3,y,w-6,h,s,on?bold:font,on?0xffffff:id?ink:blend(muted,panel,45),1);
}
static void drawPicker(void){
    nb=0;
    SetBkMode(dc,1);
    U line=blend(panel,muted,26),hi=c.dark?RGB(0xc3bbff):accent;
    box(0,0,PW,PH,25,line);box(1,1,PW-2,PH-2,24,panel);
    star(29,30,11,hi);star(38,20,4,RGB(0x25c6ae));
    text(51,9,180,40,kind==1?L"选择平台":kind==2?L"筛选平台":L"切换 AI",title,ink,0);
    if(!kind){
        wsprintfW(buf,L"窗口 %d",chosenPane+1);
        box(153,17,68,25,18,tint);text(153,17,68,25,buf,small,hi,1);
    }
    chip(20,PW-49,13,31,31,L"×",0);
    if(!kind){
        chip(21,18,57,64,31,L"全部",subset==0);
        chip(22,89,57,78,31,L"运行中",subset==1);
        chip(23,174,57,63,31,L"置顶",subset==2);
        int enabled=owned(c.slot[chosenPane]);
        chip(enabled?24:0,254,57,61,31,L"‹ 返回",0);
        chip(enabled?25:0,321,57,61,31,L"前进 ›",0);
        chip(enabled?26:0,388,57,60,31,L"刷新",0);
    }else text(20,55,PW-40,33,kind==1?L"选择网站后，可继续填写账号名称和备注":L"按平台查看账号，或在下方恢复全部平台",font,muted,0);
    for(int k=0;k<PER&&offset+k<num;k++){
        int id=k+1,i=items[offset+k],p=kind?i:site(i);
        int x=18+(k%2)*220,y=101+(k/2)*62;
        int selected=kind==2?i==filter:kind==0&&i==c.slot[chosenPane];
        int active=hovered?hovered==id:marked==id;
        buttons[nb++]=(Hit){{x,y,x+210,y+55},id};
        if(pressed==id)y++;
        box(x,y,210,55,18,selected?hi:active?accent:blend(line,panel,35));
        box(x+1,y+1,208,53,17,selected?tint:active?over:blend(panel,bg,55));
        badge(x+10,y+10,p);
        W*label=kind?platform(i):c.a[i].name;
        text(x+54,y+6,selected?124:148,22,label,bold,selected?hi:ink,0);
        if(!kind){
            int live=owned(i);
            dot(x+58,y+39,3,live?RGB(0x17ba8b):since[i]?RGB(0xeb9a42):muted);
            W*state=live?L"运行中":since[i]?L"启动中":L"未打开";
            int other=-1;
            each if(c.slot[j]==i&&j!=chosenPane&&j<count())other=j;
            if(selected)cp(buf,L"当前窗口");
            else if(other>=0)wsprintfW(buf,L"与窗口 %d 交换",other+1);
            else if(eq(label,platform(p)))cp(buf,state);
            else wsprintfW(buf,L"%s · %s",platform(p),state);
            text(x+68,y+28,137,21,buf,small,muted,0);
        }else text(x+54,y+28,147,21,p==8?L"其他 HTTPS 网站":url(p)+8,small,muted,0);
        if(selected){
            dot(x+190,y+18,10,accent);
            text(x+180,y+7,21,21,L"✓",bold,0xffffff,1);
        }
    }
    if(!num){
        emptyArt(PW/2,179);
        text(12,219,PW-24,33,subset==1?L"还没有运行中的账号":subset==2?L"还没有置顶账号":L"从下方新增独立账号",font,muted,1);
    }
    wsprintfW(buf,L"共 %d 项",num);
    text(21,349,130,30,buf,small,muted,0);
    if(num>PER){
        chip(offset?27:0,326,348,30,28,L"‹",0);
        wsprintfW(buf,L"%d / %d",offset/PER+1,(num+PER-1)/PER);
        text(356,348,62,28,buf,small,muted,1);
        chip(offset+PER<num?28:0,418,348,30,28,L"›",0);
    }
    box(18,384,PW-36,2,0,line);
    if(!kind){
        chip(29,18,397,210,39,L"＋  新增独立账号",1);
        chip(30,238,397,210,39,L"清空此格 · 保留后台",0);
    }else chip(kind==1?20:31,18,397,430,39,kind==1?L"取消":L"显示全部平台",0);
}
static void selectItem(int id){
    if(!id)return;
    if(id>=21&&id<=23){subset=id-21;populate();InvalidateRect(picker,0,0);return;}
    if(id==27||id==28){
        int next=offset+(id==27?-PER:PER);
        if(next>=0&&next<num){offset=next;hovered=0;marked=1;InvalidateRect(picker,0,0);}
        return;
    }
    int value=id<=PER&&offset+id<=num?items[offset+id-1]:0;
    DestroyWindow(picker);
    SetForegroundWindow(win);
    focus=chosenPane;
    if(id==29)form(0);
    else if(id==30)assign(0);
    else if(id>=24&&id<=26){
        int i=c.slot[focus];if(owned(i))PostMessageW(hw[i],0x319,hw[i],(id-23)<<16);
    }else if(kind==2&&(value||id==31)){filter=value;scroll=0;}
    else if(kind==1&&value){
        int n=1;
        loop if(*c.a[i].id&&site(i)==value)n++;
        wsprintfW(buf,L"%s %02d",platform(value),n);
        SetWindowTextW(edit[0],buf);SetWindowTextW(edit[1],url(value));
        SetFocus(edit[0]);SendMessageW(edit[0],177,0,-1);
    }else if(value&&!kind)assign(value);
    paint();
}
static H pickerProc(H h,U m,H a,H b){
    int id=targetAt((short)b,(short)(b>>16));
    switch(m){
    case 20:return 1;
    case 15:{
        unsigned char ps[96];H screen=BeginPaint(h,ps),prior=dc;
        dc=CreateCompatibleDC(screen);
        H bmp=CreateCompatibleBitmap(screen,PW,PH),old=SelectObject(dc,bmp);
        drawPicker();
        BitBlt(screen,0,0,PW,PH,dc,0,0,0xcc0020);
        SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);dc=prior;
        EndPaint(h,ps);return 0;
    }
    case 6:if(!(a&65535))PostMessageW(h,16,0,0);break;
    case 2:if(picker==h)picker=0;return 0;
    case 0x200:if(hovered!=id){hovered=id;InvalidateRect(h,0,0);}return 0;
    case 0x201:pressed=id;SetCapture(h);InvalidateRect(h,0,0);return 0;
    case 0x202:{
        int prev=pressed;pressed=0;ReleaseCapture();InvalidateRect(h,0,0);
        if(prev==id)selectItem(id);
        return 0;
    }
    case 0x20a:selectItem((short)(a>>16)>0?27:28);return 0;
    case 0x100:
        if(a==27)selectItem(20);
        else if(a==13&&marked)selectItem(marked);
        else if(a==33||a==34)selectItem(a==33?27:28);
        else if(a>=37&&a<=40&&num){
            int delta=a==37?-1:a==39?1:a==38?-2:2;
            int k=marked?clamp(offset+marked-1+delta,0,num-1):offset;
            offset=k/PER*PER;marked=k-offset+1;hovered=0;InvalidateRect(h,0,0);
        }
        return 0;
    }
    return DefWindowProcW(h,m,a,b);
}
static void openPicker(int mode,int j){
    if(picker)DestroyWindow(picker);
    kind=mode;chosenPane=j;subset=nb=0;populate();
    Pt p={mode?(width-PW)/2:pane[j].x+6,mode?102:pane[j].y+42};
    p.x=clamp(p.x,4,width-PW-4);p.y=clamp(p.y,4,height-PH-4);
    ClientToScreen(win,&p);
    picker=CreateWindowExW(0x80,L"HubPicker044",L"AI聚合工作台",0x80000000,p.x,p.y,PW,PH,win,0,GetModuleHandleW(0),0);
    if(!picker){warn(L"无法打开选择面板");return;}
    H clipPath=CreateRoundRectRgn(0,0,PW,PH,25,25);
    if(clipPath&&!SetWindowRgn(picker,clipPath,0))DeleteObject(clipPath);
    ShowWindow(picker,5);SetFocus(picker);UpdateWindow(picker);
}
