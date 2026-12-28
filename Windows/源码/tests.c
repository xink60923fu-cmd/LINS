#include "main.c"
#define CHECK(v) do{if(!(v))return __LINE__;}while(0)
// Linux has 32-bit wchar_t. Use UTF-16 equivalents for these tests.
W *wcschr(W*s, W ch) {
    for(;*s;s++)if(*s==ch)return s;
    return 0;
}

W *wcsstr(W*s, W*key) {
    for(;*s;s++) {
        int n=0;
        while(key[n]&&s[n]==key[n])n++;
        if(!key[n])return s;
    }
    return 0;
}

int wcscmp(W*a, W*b) {
    while(*a&&*a==*b)a++, b++;
    return *a-*b;
}

#include "dock_test.inc"
#include "feature_test.inc"
int main(void) {
    CHECK(sizeof(ProcEntry)==568&&sizeof(Guid)==16);
    family[0]=(Family){591,100};family[1]=(Family){300,591};nfam=2;
    CHECK(belongs(300,100)&&belongs(100,100)&&!belongs(300,200)&&!belongs(0,100));
    CHECK(testFeatures()==0);
    CHECK(sizeof(FolderDialog)==64);
    CHECK(folderOK(L"D:\\AI截图\\项目一")&&folderOK(L"D:\\"));
    CHECK(!folderOK(L"")&&!folderOK(L"relative\\folder")&&!folderOK(L"C:folder"));
    CHECK(eq(separator(L"D:\\"),L"")&&eq(separator(L"D:\\截图"),L"\\"));
    W longFolder[210]=L"E:\\";
    for(int k=3;k<206;k++)longFolder[k]='x';
    CHECK(!folderOK(longFolder));
    longFolder[205]=0;CHECK(folderOK(longFolder));
    CHECK(testDock()==0);CHECK(testFocus()==0);
    CHECK(blend(0x123456,0x456789,0)==0x123456);
    CHECK(blend(0x123456,0x456789,100)==0x456789);
    for(int dpi=96;dpi<=240;dpi+=24){
        Rect a=inset(982,640,dpi,7,30);
        CHECK(a.x<0&&a.y<a.x&&a.r+a.x==982&&a.b+a.x==640);
        Rect b=inset(982,640,dpi,0,0);
        CHECK(b.x==0&&b.y==0&&b.r==982&&b.b==640);
        if(dpi==96)CHECK(a.x==-7&&a.y==-30);
    }
    CHECK(sizeof(Startup)==104&&sizeof(Class)==72&&sizeof(Msg)==48&&sizeof(Bitmap)==54&&sizeof(File)==592);
    W name[64], addr[320], id[48];
    W*s=L"{\"Name\": \"创作账号\", \"URL\": \"https://chatgpt.com/?x=1\\u0026y=2\", \"ID\": \"default-0\"}";
    s=field(s, L"\"Name\"", name, 64);
    CHECK(s&&eq(name, L"创作账号"));
    s=field(s, L"\"URL\"", addr, 320);
    CHECK(s&&eq(addr, L"https://chatgpt.com/?x=1&y=2"));
    s=field(s, L"\"ID\"", id, 48);
    CHECK(s&&safe(id)&&eq(id, L"default-0"));
    CHECK(!safe(L"..\\abc")&&!valid(L"http://a")&&!valid(L"https://a\" x")&&valid(addr));
    CHECK(!safe(L"con")&&!safe(L"com1")&&safe(L"work-1"));
    CHECK(!field(L"{\"Name\":\"\\u0000\"}",L"\"Name\"",name,64));
    CHECK(!field(L"{\"Name\":\"\\u12ZZ\"}",L"\"Name\"",name,64));
    CHECK(!field(L"{\"Name\":\"abcd\"}",L"\"Name\"",name,4));
    c.a[1].id[0]=c.a[2].id[0]='x';CHECK(!distinctID(2));c.a[2].id[0]='y';CHECK(distinctID(2));
    CHECK(PALETTE<LEN(hw)&&PALETTE<LEN(since)&&PALETTE<LEN(clip)&&PALETTE<LEN(process));
    for(int w=216;w<2000;w++){
        int n=w>=595?7:4;
        CHECK(w-16-n*36-clockWidth(w)>=48);
        CHECK((headerHeight(w)>42)==(clockWidth(w)==0));
    }
    focus=0;
    chooseSlot(2);
    focus=1;
    chooseSlot(1);
    focus=3;
    chooseSlot(3);
    focus=1;
    chooseSlot(3);
    CHECK(c.slot[0]==2&&c.slot[1]==3&&c.slot[3]==1);
    chooseSlot(0);
    CHECK(!c.slot[1]&&c.slot[3]==1);
    for(int w=914;w<=3840;w+=270)for(int h=580;h<=2160;h+=190)for(int m=1;m<=10;m++)for(int f=0;f<=1;f++)for(int a=290;a<=710;a+=210) {
        width=w;
        height=h;
        c.fold=f;
        c.rx=a;
        c.ry=1000-a;
        c.mode=m;
        zoom=-1;
        geometry();
        for(int k=0;k<count();k++) {
            Rect r=pane[k], web=webRect(r);
            CHECK(web.x==r.x+2&&web.y==r.y+headerHeight(r.r-r.x)&&web.r==r.r-2&&web.b==r.b-2);
            int nw=r.r-r.x>=595?7:4;
            CHECK(r.r-r.x-16-nw*36-clockWidth(r.r-r.x)>=48);
            CHECK(r.x>=left&&r.r<=w&&r.y>=64&&r.b<=h-48&&r.r-r.x>146&&r.b-r.y>96);
            for(int z=0;z<k;z++) {
                Rect q=pane[z];
                CHECK(q.r<=r.x||q.b<=r.y||q.x>=r.r||q.y>=r.b);
            }
        }
        if(m==8||m==9){
            CHECK(count()==4&&pane[0].y==pane[1].y&&pane[0].b==pane[3].b);
            CHECK(pane[1].b<pane[2].y&&pane[2].b<pane[3].y);
            CHECK(m==8?pane[0].r<pane[1].x:pane[1].r<pane[0].x);
        }
        if(m==10)CHECK(count()==4&&pane[0].b<pane[1].y&&pane[2].r<pane[3].x);
        zoom=count()-1;
        geometry();
        CHECK(pane[zoom].r==w-10&&pane[zoom].x==left+10);
    }
    return 0;
}

