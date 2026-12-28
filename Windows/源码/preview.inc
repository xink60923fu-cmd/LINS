// An owned, non-activating thumbnail. No screenshot is uploaded.
static H preview,thumb;
static W saved[560];
static H previewProc(H h,U m,H a,H b){
    if(m==15){
        unsigned char ps[96];
        H d=BeginPaint(h,ps),src=CreateCompatibleDC(d),old=SelectObject(src,thumb);
        BitBlt(d,0,0,300,146,src,0,0,0xcc0020);
        SelectObject(src,old);
        DeleteDC(src);
        Rect bar={0,146,300,184};
        FillRect(d,&bar,GetStockObject(4));
        SetBkMode(d,1);
        SetTextColor(d,0xffffff);
        SelectObject(d,bold);
        DrawTextW(d,L"PNG 已保存   ·   点击定位文件",-1,&bar,37);
        EndPaint(h,ps);
        return 0;
    }
    if(m==0x202){
        wsprintfW(buf,L"/select,\"%s\"",saved);
        revealFile(buf);
        DestroyWindow(h);
        return 0;
    }
    if(m==0x113||m==0x205){DestroyWindow(h);return 0;}
    if(m==2){
        DeleteObject(thumb);
        thumb=preview=0;
        return 0;
    }
    return DefWindowProcW(h,m,a,b);
}
static void showPreview(H src,H screen,int w,int h){
    int tw=300,th=146;
    if(w*th>h*tw) th=tw*h/w;
    else tw=th*w/h;
    H dest=CreateCompatibleDC(screen);
    thumb=CreateCompatibleBitmap(screen,300,146);
    H old=SelectObject(dest,thumb);
    Rect area={0,0,300,146};
    FillRect(dest,&area,GetStockObject(4));
    SetStretchBltMode(dest,4);
    StretchBlt(dest,(300-tw)/2,(146-th)/2,tw,th,src,0,0,w,h,0xcc0020);
    SelectObject(dest,old);
    DeleteDC(dest);
    Pt p={width-316,height-232};
    ClientToScreen(win,&p);
    preview=CreateWindowExW(0x08000080,L"HubShot041",L"",0x80000000,p.x,p.y,300,184,win,0,GetModuleHandleW(0),0);
    if(preview){
        ShowWindow(preview,4);
        SetTimer(preview,3,4800,0);
    }else{
        DeleteObject(thumb);
        thumb=0;
        MessageBoxW(win,saved,L"PNG 已保存",64);
    }
}
static int png(H bitmap){
    // Windows GDI+ PNG encoder
    U encoder[]={0x557cf406,0x11d31a04,0x0000739a,0x2ef31ef8};
    struct {U version;H callback;int thread,codec;} init={1,0,0,0};
    H token=0,img=0;
    int status=GdiplusStartup(&token,&init,0);
    if(status)return status;
    status=GdipCreateBitmapFromHBITMAP(bitmap,0,&img);
    if(!status){
        status=GdipSaveImageToFile(img,saved,encoder,0);
        GdipDisposeImage(img);
    }
    GdiplusShutdown(token);
    return status;
}
// All source surfaces are private memory DCs. Never sample the desktop.
static int hasDetail(const U*p,int stride,int x,int y,int w,int h){
    U first=p[y*stride+x]&0xffffff;
    int changed=0;
    for(int v=0;v<h;v+=3)for(int u=0;u<w;u+=3){
        if((p[(v+y)*stride+u+x]&0xffffff)!=first&&++changed>=8)return 1;
    }
    return 0;
}
static int captureChild(H dest,H ref,H child,Rect area,int dx,int dy,int chromeID){
    Rect b;
    if(!child||IsHungAppWindow(child)||!GetWindowRect(child,&b))return 0;
    int w=b.r-b.x,h=b.b-b.y;
    Pt origin={0,0};
    if(!ClientToScreen(win,&origin))return 0;
    int x=origin.x+area.x-b.x,y=origin.y+area.y-b.y;
    int cw=area.r-area.x,ch=area.b-area.y;
    if(w<1||h<1||w>16200||h>12200||x<0||y<0||cw<1||ch<1||x+cw>w||y+ch>h)return 0;
    Info info={40,w,-h,1,32,0,4*w*h,0,0,0,0};
    void* bits=0;
    H d=CreateCompatibleDC(ref),bm=CreateDIBSection(ref,&info,0,&bits,0,0);
    H old=SelectObject(d,bm);
    int ok=0;
    if(d&&bm&&bits&&old){
        memset(bits,0,4*w*h);
        ok=PrintWindow(child,d,2);
        GdiFlush();
        if(chromeID)ok=ok&&owned(chromeID)&&hw[chromeID]==child&&hasDetail(bits,w,x,y,cw,ch);
        if(ok)ok=BitBlt(dest,dx+area.x,dy+area.y,cw,ch,d,x,y,0xcc0020);
    }
    SelectObject(d,old);DeleteObject(bm);DeleteDC(d);
    return ok;
}
static int capturing;
static Rect webRect(Rect a){
    a.x+=2;a.y+=headerHeight(a.r-a.x);a.r-=2;a.b-=2;return a;
}
static void capturePane(int j){
    if(capturing||page||j<0||j>=4)return;
    int i=c.slot[j];
    if(!i||!pane[j].r||!owned(i)||!IsWindowVisible(hw[i])||IsIconic(win)){
        warn(L"请先打开这个分屏的网页");return;
    }
    if(eq(shots,defaultShots))CreateDirectoryW(shots,0);
    if(!isFolder(shots)){warn(L"请重新选择截图目录");return;}
    Rect a=webRect(pane[j]);
    int w=a.r-a.x,h=a.b-a.y+36;
    if(w<1||h<1||w>16000||h>12000){warn(L"请等分屏尺寸稳定后重试");return;}
    if(preview)DestroyWindow(preview);
    capturing=1;
    Time t;GetLocalTime(&t);
    H ref=GetDC(win),dest=CreateCompatibleDC(ref),bm=CreateCompatibleBitmap(ref,w,h),old=SelectObject(dest,bm);
    int ok=ref&&dest&&bm&&old&&captureChild(dest,ref,hw[i],a,-a.x,36-a.y,i);
    if(ok){
        H before=dc;dc=dest;SetBkMode(dc,1);
        Rect head={0,0,w,36};H brush=CreateSolidBrush(panel);
        ok=brush&&FillRect(dc,&head,brush);if(brush)DeleteObject(brush);
        if(w>=360)text(12,0,w-254,36,c.a[i].name,bold,ink,0);
        wsprintfW(buf,L"本地时间  %04d-%02d-%02d  %02d:%02d:%02d",t.year,t.month,t.day,t.h,t.m,t.s);
        text(w>=360?w-239:0,0,w>=360?235:w,36,buf,small,ink,1);
        dc=before;
    }
    GdiFlush();SelectObject(dest,old);
    if(ok){
        wsprintfW(saved,L"%s%s分屏%d_%04d-%02d-%02d_%02d-%02d-%02d_%03d.png",shots,separator(shots),j+1,t.year,t.month,t.day,t.h,t.m,t.s,t.ms);
        if(!png(bm)){
            SelectObject(dest,bm);showPreview(dest,ref,w,h);SelectObject(dest,old);
            note(L"已保存当前分屏截图");
        }else warn(L"无法保存 PNG，请检查截图目录权限");
    }else warn(L"未获得有效网页画面，本次未保存。请等待加载后重试");
    DeleteObject(bm);DeleteDC(dest);ReleaseDC(win,ref);capturing=0;
}
static void capture(void){
    if(capturing)return;
    if(preview)DestroyWindow(preview);
    if(IsIconic(win)){warn(L"请先还原 AI聚合工作台 窗口");return;}
    if(eq(shots,defaultShots))CreateDirectoryW(shots,0);
    if(!isFolder(shots)){warn(L"截图目录不可用，请在底部重新选择。");return;}
    Rect r;Pt at={0,0};
    if(!GetWindowRect(win,&r)||!ClientToScreen(win,&at)){warn(L"无法获取软件尺寸");return;}
    int w=r.r-r.x,h=r.b-r.y,ox=at.x-r.x,oy=at.y-r.y;
    if(w<1||h<1||w>16000||h>12000||ox<0||oy<0||ox+width>w||oy+height>h){
        warn(L"请等窗口大小稳定后再试");return;
    }
    capturing=1;
    Time t;GetLocalTime(&t);
    H ref=GetDC(win),dest=CreateCompatibleDC(ref),bm=CreateCompatibleBitmap(ref,w,h),old=SelectObject(dest,bm);
    Rect area={0,0,w,h};
    int ok=ref&&dest&&bm&&old&&FillRect(dest,&area,GetStockObject(4))&&PrintWindow(win,dest,2);
    int failed=0,status=0;
    if(ok){
        H shell=CreateCompatibleDC(ref),surface=CreateCompatibleBitmap(ref,width,height),prev=SelectObject(shell,surface);
        if(shell&&surface&&prev){
            H savedDC=dc;
            dc=shell;
            render();
            dc=savedDC;
            ok=BitBlt(dest,ox,oy,width,height,shell,0,0,0xcc0020);
        }else ok=0;
        SelectObject(shell,prev);DeleteObject(surface);DeleteDC(shell);
    }
    if(!page){
        each if(ok&&pane[j].r&&owned(c.slot[j])){
            int i=c.slot[j];Rect a=webRect(pane[j]);
            ok=captureChild(dest,ref,hw[i],a,ox,oy,i);
            if(!ok)failed=j+1;
        }
    }else if(page==4&&owned(toolID)){
        Rect a={6,104,width-6,height-48};
        ok=ok&&captureChild(dest,ref,hw[toolID],a,ox,oy,toolID);
    }else{
        for(int k=0;k<4&&ok;k++)if(IsWindowVisible(edit[k])){
            Rect a;
            ok=GetWindowRect(edit[k],&a);
            if(!ok)break;
            a.x-=at.x;a.r-=at.x;a.y-=at.y;a.b-=at.y;
            ok=captureChild(dest,ref,edit[k],a,ox,oy,0);
        }
    }
    GdiFlush();SelectObject(dest,old);
    if(ok){
        wsprintfW(saved,L"%s%sAI聚合工作台_%04d-%02d-%02d_%02d-%02d-%02d_%03d.png",shots,separator(shots),t.year,t.month,t.day,t.h,t.m,t.s,t.ms);
        status=png(bm);
        if(!status){
            SelectObject(dest,bm);
            showPreview(dest,ref,w,h);
            SelectObject(dest,old);
            note(L"已保存 AI聚合工作台 整窗截图");
        }
    }
    DeleteObject(bm);DeleteDC(dest);ReleaseDC(win,ref);
    capturing=0;
    if(failed){
        wsprintfW(buf,L"窗口 %d 未返回可用画面。本次未保存，请等待网页显示后重试。",failed);warn(buf);
    }else if(!ok)warn(L"无法获取完整的 AI聚合工作台 窗口，本次未保存。");
    else if(status){wsprintfW(buf,L"PNG 保存失败，GDI+ 错误 %d。请检查目录权限与磁盘空间。",status);warn(buf);}
}
