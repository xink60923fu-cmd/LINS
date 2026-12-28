static int sameBytes(const char*a,const char*b){
    while(*a&&*a==*b)a++,b++;
    return *a==*b;
}
static int testFeatures(void){
    append(copyJSON,"{\"other\":[{\"download\":true},\"x\\\"[\"],\"download\":{\"default_directory\":\"X:\\\\Old\",\"keep\":1},\"savefile\":{}}");
    CHECK(patchPath(copyJSON,"download","D:\\AI 图片"));
    CHECK(patchPath(copyJSON,"savefile","D:\\AI 图片"));
    CHECK(sameBytes(copyJSON,"{\"other\":[{\"download\":true},\"x\\\"[\"],\"download\":{\"default_directory\":\"D:\\\\AI 图片\",\"keep\":1},\"savefile\":{\"default_directory\":\"D:\\\\AI 图片\"}}"));
    append(original,copyJSON);
    CHECK(patchPath(copyJSON,"download","D:\\AI 图片")&&sameBytes(original,copyJSON));
    append(copyJSON,"{}");
    CHECK(patchPath(copyJSON,"download","C:\\Demo"));
    CHECK(sameBytes(copyJSON,"{\"download\":{\"default_directory\":\"C:\\\\Demo\"}}"));
    append(copyJSON,"{\"download\":false}");
    CHECK(!patchPath(copyJSON,"download","a"));
    U pixels[900]={0};
    CHECK(!hasDetail(pixels,30,0,0,30,30));
    for(int k=0;k<200;k++)pixels[k]=0xffcc00;
    CHECK(hasDetail(pixels,30,0,0,30,30));
    CHECK(!hasDetail(pixels,30,0,12,30,18));
    loop c.order[i-1]=i;
    for(int z=1;z<=12;z++)c.a[z].id[0]='x';
    c.a[6].pin=1;c.a[9].pin=1;
    CHECK(collectChoices(0,items,0)==12&&items[0]==6&&items[1]==9&&items[2]==1);
    CHECK(collectChoices(0,items,2)==2);
    CHECK(collectChoices(0,items,1)==0);
    CHECK(collectChoices(1,items,0)==8);
    c.slot[0]=12;kind=0;populate();
    CHECK(offset==8&&marked==4);
    memset(&c,0,sizeof c);
    return 0;
}
