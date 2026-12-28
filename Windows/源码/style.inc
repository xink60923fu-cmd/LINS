// Draw only the shell. The browser surface never gets a decorative overlay.
static U blend(U start,U end,int pct){
    U r=0;
    for(int k=0;k<24;k+=8){
        int a=(start>>k)&255,b=(end>>k)&255;
        r|=(U)((a*(100-pct)+b*pct)/100)<<k;
    }
    return r;
}
static void fillInk(U col){
    SelectObject(dc,GetStockObject(8));
    SelectObject(dc,GetStockObject(18));
    SetDCBrushColor(dc,col);
}
static void dot(int x,int y,int r,U col){
    fillInk(col);
    Ellipse(dc,x-r,y-r,x+r+1,y+r+1);
}
static void star(int x,int y,int r,U col){
    int a=(r+2)/4;
    Pt points[]={{x,y-r},{x+a,y-a},{x+r,y},{x+a,y+a},{x,y+r},{x-a,y+a},{x-r,y},{x-a,y-a}};
    fillInk(col);Polygon(dc,points,8);
}
static void satin(int x,int y,int w,int h,int radius,U a,U b){
    int state=SaveDC(dc);
    if(!state){box(x,y,w,h,radius,a);return;}
    H clipPath=CreateRoundRectRgn(x,y,x+w,y+h,radius,radius);
    if(!clipPath){RestoreDC(dc,state);box(x,y,w,h,radius,a);return;}
    SelectClipRgn(dc,clipPath);
    DeleteObject(clipPath);
    int slices=w<50?w:50;
    for(int k=0;k<slices;k++){
        Rect stripe={x+w*k/slices,y,x+w*(k+1)/slices,y+h};
        SetDCBrushColor(dc,blend(a,b,k*100/slices));
        FillRect(dc,&stripe,GetStockObject(18));
    }
    RestoreDC(dc,state);
}
static void brand(int x,int y){
    if(hubIcon&&DrawIconEx(dc,x-2,y-2,hubIcon,40,40,0,0,3))return;
    satin(x,y,36,36,22,RGB(0x356cf1),RGB(0x9056eb));
    star(x+16,y+20,13,0xffffff);
    star(x+26,y+9,5,RGB(0x93f6ec));
    dot(x+26,y+26,2,RGB(0xffcb98));
}
static void badge(int x,int y,int p){
    U swatches[]={0,0x098978,0x3577fa,0x405077,0x1572da,0xc96a40,0x24283a,0x805de1,0x4583a0};
    U base=RGB(swatches[p]);
    satin(x,y,34,34,18,base,blend(base,p==2?RGB(0xd686ea):0xffffff,p==2?85:14));
    x+=17;y+=17;
    if(p==2)star(x,y,13,0xffffff);
    else if(p==3){
        Pt pts[]={{x-7,y-9},{x+10,y},{x-7,y+9}};
        fillInk(0xffffff);Polygon(dc,pts,3);
    }else if(p==1||p==5){
        int coords[][2]={{0,-8},{7,-4},{7,4},{0,8},{-7,4},{-7,-4}};
        for(int k=0;k<6;k++)dot(x+coords[k][0],y+coords[k][1],p==1?4:2,0xffffff);
        if(p==5)star(x,y,6,0xffffff);
    }else text(x-17,y-18,34,34,p==4?L"∞":p==6?L"G":p==7?L"M":L"＋",title,0xffffff,1);
}
static void emptyArt(int x,int y){
    U light=blend(panel,accent,7),subtle=blend(panel,accent,18);
    dot(x,y,35,light);dot(x,y,28,panel);
    star(x-2,y+2,20,accent);star(x+17,y-14,8,RGB(0x37bcb6));
    star(x-49,y-9,6,subtle);dot(x-63,y+7,2,muted);
    dot(x+48,y+7,3,RGB(0xf4af70));star(x+60,y-8,5,subtle);
}
