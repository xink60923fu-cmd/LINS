// A top-level Unicode EDIT is separate from the embedded Chrome processes.
// The user explicitly copies the text. Do not inject keystrokes or auto-submit.
static H writer,writing,returnField;
static int copyWriting(void){
    static W value[32768];
    int n=GetWindowTextW(writing,value,32768);
    if(!n)return 0;
    H memory=GlobalAlloc(2,(n+1)*sizeof(W));
    if(!memory)return 0;
    void *p=GlobalLock(memory);
    if(!p){GlobalFree(memory);return 0;}
    memcpy(p,value,(n+1)*sizeof(W));
    GlobalUnlock(memory);
    if(!OpenClipboard(writer)){GlobalFree(memory);return 0;}
    int ok=EmptyClipboard()&&SetClipboardData(13,memory);
    CloseClipboard();
    if(!ok)GlobalFree(memory);
    return ok;
}
static void hideWriter(void){
    ShowWindow(writer,0);
    SetForegroundWindow(win);
    if(returnField&&IsWindowVisible(returnField))SetFocus(returnField);
}
static H writerProc(H h,U m,H a,H b){
    if(m==16){hideWriter();return 0;}
    if(m==7&&writing){SetFocus(writing);return 0;}
    if(m==0x111){
        switch(a&65535){
        case 11:
            if(!copyWriting()){MessageBoxW(h,L"请输入文字，或稍后重试复制。",L"中文输入",48);return 0;}
            SetWindowTextW(writing,L"");
            hideWriter();
            note(L"已复制中文，请点击目标位置，按 Ctrl + V 粘贴");
            return 0;
        case 12:SetWindowTextW(writing,L"");SetFocus(writing);return 0;
        case 13:hideWriter();return 0;
        }
    }
    return DefWindowProcW(h,m,a,b);
}
static H writerChild(W*cls,W*s,U flags,int x,int y,int w,int ht,int id){
    H child=CreateWindowExW(id==10?0x200:0,cls,s,0x50000000|flags,x,y,w,ht,writer,id,GetModuleHandleW(0),0);
    SendMessageW(child,48,font,1);
    return child;
}
static void openWriter(void){
    H current=GetFocus();returnField=0;
    for(int k=0;k<4;k++)if(current==edit[k])returnField=current;
    if(!writer){
        writer=CreateWindowExW(0x80,L"HubInput051",L"中文输入 · AI聚合工作台",0x00c80000,0,0,548,337,win,0,GetModuleHandleW(0),0);
        if(!writer){warn(L"无法创建输入面板");return;}
        writerChild(L"STATIC",L"按 Win + 空格选择中文输入法。复制后在目标位置按 Ctrl + V。",0,16,15,506,26,0);
        writing=writerChild(L"EDIT",L"",0x211044,16,48,500,174,10);
        SendMessageW(writing,197,32767,0);
        ImmAssociateContextEx(writing,0,0x10);
        writerChild(L"BUTTON",L"清空",0,16,238,88,36,12);
        writerChild(L"BUTTON",L"返回",0,294,238,88,36,13);
        writerChild(L"BUTTON",L"复制并返回",1,390,238,126,36,11);
    }
    Pt p={(width-548)/2,(height-337)/2};
    ClientToScreen(win,&p);
    SetWindowPos(writer,0,p.x,p.y,0,0,0x41);
    SetForegroundWindow(writer);
    SetFocus(writing);
}
