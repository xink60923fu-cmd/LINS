// Windows Core Audio. Only match the current profile PID and descendants.
typedef struct {U size,uses,id;H heap;U module,threads,parent;int priority;U flags;W name[260];} ProcEntry;
typedef struct {U child,parent;} Family;
static Family family[8192];
static int nfam;
static unsigned char mutedAccount[N+1];
static int belongs(U child,U rootPID){
    for(int n=0;child&&n<16;n++){
        if(child==rootPID)return 1;
        U parent=0;
        for(int k=0;k<nfam;k++)if(family[k].child==child){parent=family[k].parent;break;}
        child=parent;
    }
    return 0;
}
static void snapshot(void){
    nfam=0;
    H h=CreateToolhelp32Snapshot(2,0);
    if(h==-1)return;
    ProcEntry e={.size=sizeof e};
    if(Process32FirstW(h,&e))do{
        family[nfam++]=(Family){e.id,e.parent};
    }while(nfam<8192&&Process32NextW(h,&e));
    CloseHandle(h);
}
typedef struct {U x;W y,z;unsigned char tail[8];} Guid;
static const Guid clsEnum={0xbcde0395,0xe52f,0x467c,{0x8e,0x3d,0xc4,0x57,0x92,0x91,0x69,0x2e}};
static const Guid iidEnum={0xa95664d2,0x9614,0x4f35,{0xa7,0x46,0xde,0x8d,0xb6,0x36,0x17,0xe6}};
static const Guid iidMgr={0x77aa99a0,0x1bd6,0x484f,{0x8b,0xc7,0x2c,0x65,0x4c,0x9a,0x9b,0x6f}};
static const Guid iidSession={0xbfb7ff88,0x7239,0x4fc9,{0x8f,0xa2,0x07,0xc9,0x50,0xbe,0x9c,0x6d}};
static const Guid iidVolume={0x87ce5498,0x68d6,0x44e5,{0x92,0x15,0x6d,0xa4,0x7e,0xf8,0x83,0xd8}};
#define method(obj,index,...) ((int(*)(H,...))((*(H**)(obj))[index]))(obj,##__VA_ARGS__)
static void release(H obj){if(obj)method(obj,2);}
static int muteSessions(int i,int silence){
    if(i<=0||i>N||!running(i)||!pid[i])return -1;
    if(OleInitialize(0)<0)return -1;
    int changed=-1;
    H en=0,devices=0;
    U n=0;
    if(CoCreateInstance(&clsEnum,0,1,&iidEnum,&en)>=0&&method(en,3,0,1,&devices)>=0&&method(devices,3,&n)>=0){
        snapshot();
        for(U d=0;d<n;d++){
            H endpoint=0,manager=0,sessions=0;int count=0;
            if(method(devices,4,d,&endpoint)>=0&&method(endpoint,3,&iidMgr,23,0,&manager)>=0&&method(manager,5,&sessions)>=0&&method(sessions,3,&count)>=0){
                if(changed<0)changed=0;
                for(int k=0;k<count;k++){
                    H session=0,control=0,volume=0;U p=0;int current=0;
                    if(method(sessions,4,k,&session)>=0&&method(session,0,&iidSession,&control)>=0&&
                       method(control,14,&p)==0&&belongs(p,pid[i])&&method(session,0,&iidVolume,&volume)>=0&&
                       method(volume,6,&current)>=0&&(current==silence||method(volume,5,silence,0)>=0))changed++;
                    release(volume);release(control);release(session);
                }
            }
            release(sessions);release(manager);release(endpoint);
        }
    }
    release(devices);release(en);OleUninitialize();return changed;
}
static void toggleMute(int i){
    if(!owned(i)){note(L"请先打开此窗口的账号");return;}
    int next=!mutedAccount[i],result=muteSessions(i,next);
    if(result<0){warn(L"未能连接 Windows 音频服务。请确认有活动的播放设备。");return;}
    mutedAccount[i]=next;
    note(next?(result?L"已静音此账号":L"已启用静音，将在检测到此账号音频时应用"):L"已取消静音");
}
static void audioPoll(void){
    static U dueAudio;
    if((int)(GetTickCount()-dueAudio)<0)return;
    dueAudio=GetTickCount()+900;
    loop if(mutedAccount[i]&&running(i))muteSessions(i,1);
}
