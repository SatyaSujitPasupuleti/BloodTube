// Local eval only. macOS has no public NSWindow API for targeting an inactive
// Space. Resolve these private symbols only for explicitly isolated runs.
static void placeEvalWindow(NSWindow *window, NSUInteger target){
    void *lib=dlopen("/System/Library/PrivateFrameworks/SkyLight.framework/SkyLight",RTLD_LAZY);
    if(!lib)exit(34);
    int (*connection)(void)=dlsym(lib,"SLSMainConnectionID");
    NSArray *(*displays)(int)=dlsym(lib,"SLSCopyManagedDisplaySpaces");
    NSArray *(*membership)(int,int,NSArray*)=dlsym(lib,"SLSCopySpacesForWindows");
    void (*move)(int,NSArray*,uint64_t)=dlsym(lib,"SLSMoveWindowsToManagedSpace");
    if(!target||!connection||!displays||!membership||!move)exit(34);
    int c=connection();
    BOOL found=NO;
    for(NSDictionary *display in displays(c)){
        if([display[@"Current Space"][@"ManagedSpaceID"] isEqual:@(target)])exit(35);
        for(NSDictionary *space in display[@"Spaces"])
            if([space[@"type"] isEqual:@0] && [space[@"ManagedSpaceID"] isEqual:@(target)])found=YES;
    }
    if(!found)exit(35);
    window.alphaValue=0;
    NSArray *windows=@[@(window.windowNumber)];
    move(c,windows,target);
    [window orderBack:nil];
    NSArray *placed=membership(c,7,windows);
    if(placed.count!=1 || ![placed.firstObject isEqual:@(target)] || window.onActiveSpace)exit(36);
    window.alphaValue=1;
}
