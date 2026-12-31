// Cache, view bindings and download handles are confined to the main queue.
- (void)stopArtwork {
    for(BTArtDownload *download in downloads.allValues)[download.task cancel];
    downloads=nil;
    images=nil;
}
- (void)finishArtwork:(BTArtDownload *)download key:(NSString *)key image:(NSImage *)image {
    switch(bt_artwork_delivery(download!=nil && downloads[key]==download,image!=nil)){
        case BTArtRelease: [downloads removeObjectForKey:key]; return;
        case BTArtPublish: break;
        default: return;
    }
    [downloads removeObjectForKey:key];
    [images setObject:image forKey:key];
    for(NSView<BTArtwork> *target in download.targets){
        if(bt_artwork_delivery(target.artBinding==download,image!=nil)!=BTArtPublish)continue;
        target.art=image;
        target.needsDisplay=YES;
    }
}
- (void)startArtwork:(BTArtDownload *)download key:(NSString *)key {
    __weak Tube *owner=self;
    __weak BTArtDownload *binding=download;
    download.task=[NSURLSession.sharedSession dataTaskWithURL:[NSURL URLWithString:key]
        completionHandler:^(NSData *data,NSURLResponse *response,NSError *error){
            NSImage *image=data ? [[NSImage alloc] initWithData:data] : nil;
            dispatch_async(dispatch_get_main_queue(),^{ [owner finishArtwork:binding key:key image:image]; });
        }];
    [download.task resume];
}
- (void)loadArtwork:(NSView<BTArtwork> *)cell video:(NSString *)video preview:(BOOL)preview {
    NSString *key=BTResourceURL(video,preview ? BTPreviewURL : BTThumbnailURL) ?: @"";
    NSImage *cached=[images objectForKey:key];
    BTArtDownload *download=downloads[key];
    cell.artBinding=nil;
    cell.art=nil;
    cell.needsDisplay=YES;
    switch(bt_artwork_request(key.length>0,cached!=nil,download!=nil,downloads==nil)){
        case BTArtDisplay: cell.art=cached; return;
        case BTArtFetch:
            download=[BTArtDownload new];
            download.targets=[NSHashTable weakObjectsHashTable];
            downloads[key]=download;
            [self startArtwork:download key:key];
            break;
        case BTArtJoin: break;
        default: return;
    }
    cell.artBinding=download;
    [download.targets addObject:cell];
}
