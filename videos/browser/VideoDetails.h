#pragma once
#import <Cocoa/Cocoa.h>

// Public, read-only data. The bundled helper receives a video ID, never an account token.
static BOOL BTInfoChannelID(NSString *value) {
    NSData *bytes = [value dataUsingEncoding:NSUTF8StringEncoding];
    return bytes && bt_channel_id(bytes.bytes,bytes.length);
}
static NSString *BTDigits(id value) {
    if(![value isKindOfClass:NSNumber.class])return @"";
    return [NSNumberFormatter localizedStringFromNumber:value numberStyle:NSNumberFormatterDecimalStyle];
}
static NSArray *BTDisplayRows(NSArray *groups) {
    NSMutableArray *sources=[NSMutableArray array];
    for(NSArray *group in groups){
        NSMutableArray *row=[NSMutableArray array];
        for(NSDictionary *video in group){
            NSMutableDictionary *facts=[[video dictionaryWithValuesForKeys:browserModel[@"rowFields"]] mutableCopy];
            facts[@"viewText"]=BTDigits(facts[@"view_count"]);
            [row addObject:facts];
        }
        [sources addObject:row];
    }
    return sources;
}
static NSDictionary *BTInspectorOpen(NSDictionary *video, NSArray *fields) {
    NSDictionary *metadata=[video dictionaryWithValuesForKeys:fields];
    NSMutableDictionary *digits=[NSMutableDictionary dictionary];
    for(NSString *key in metadata)if([metadata[key] isKindOfClass:NSNumber.class])digits[key]=BTDigits(metadata[key]);
    NSMutableDictionary *input=[@{@"event":@"open",@"id":string(video[@"id"]),@"metadata":metadata,@"digits":digits} mutableCopy];
    if([video[@"timestamp"] isKindOfClass:NSNumber.class])
        input[@"date"]=[NSDateFormatter localizedStringFromDate:[NSDate dateWithTimeIntervalSince1970:[video[@"timestamp"] doubleValue]]
                                                        dateStyle:NSDateFormatterLongStyle timeStyle:NSDateFormatterNoStyle];
    return BTValues(bt_inspector,input,NO);
}
static NSDictionary *BTCommentDelivery(NSArray *rows, int status) {
    NSMutableArray *likes=[NSMutableArray arrayWithCapacity:rows.count];
    for(NSDictionary *row in rows)[likes addObject:BTDigits(row[@"like_count"])];
    return @{@"status":@(status),@"rows":rows ?: NSNull.null,@"likes":likes};
}
static NSArray *BTParseComments(NSData *data,NSString *videoID) {
    NSData *key = [string(videoID) dataUsingEncoding:NSUTF8StringEncoding];
    if (!data.length || !key.length) return nil;
    return BTDecode(data.length,^(uint8_t *out, size_t length) {
        return bt_comments(data.bytes,data.length,key.bytes,key.length,out,length);
    });
}

static void BTCloseVideoDetails(NSWindow *window);
static void BTInfoAppend(NSMutableAttributedString *out,NSDictionary *line) {
    NSMutableParagraphStyle *paragraph=[NSMutableParagraphStyle new];
    paragraph.lineSpacing=[line[@"leading"] doubleValue];
    paragraph.paragraphSpacing=[line[@"spacing"] doubleValue];
    [out appendAttributedString:[[NSAttributedString alloc] initWithString:[line[@"text"] stringByAppendingString:@"\n"] attributes:@{
        NSFontAttributeName:[NSFont systemFontOfSize:[line[@"size"] doubleValue] weight:BTFontWeight([line[@"weight"] intValue])],
        NSForegroundColorAttributeName:BTColor([line[@"color"] doubleValue],1), NSParagraphStyleAttributeName:paragraph}]];
}

@interface BTVideoInspector : Canvas
@property(nonatomic,copy) NSDictionary *session;
@property(nonatomic,strong) NSButton *retry;
@property(nonatomic,copy) NSArray *layoutViews,*tabEvents;
@property(nonatomic,strong) NSSegmentedControl *tabs;
@property(nonatomic,strong) NSTextView *body;
@property(nonatomic,strong) NSTask *request;
- (void)discussion:(NSString *)event token:(NSNumber *)token facts:(NSDictionary *)facts;
@end

@implementation BTVideoInspector
- (instancetype)initWithVideo:(NSDictionary *)video {
    if(!(self=[super initWithFrame:NSZeroRect]))return nil;
    NSDictionary *plan=BTInspectorOpen(video,browserModel[@"inspectorFields"]);
    NSDictionary *ui=[plan[@"views"] firstObject];
    if(!ui)return nil;
    _session=plan[@"state"];
    self.frame=BTBounds(ui[@"frame"]);
    NSMutableDictionary *views=[BTLabels(self,ui[@"labels"],NULL) mutableCopy];
    [views addEntriesFromDictionary:BTButtons(self,ui[@"buttons"],self,NULL)];
    _retry=views[@"retry"];
    _tabEvents=ui[@"tabEvents"];
    _tabs=[NSSegmentedControl segmentedControlWithLabels:ui[@"tabs"] trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(switchTab:)];
    _tabs.selectedSegment=[ui[@"selectedTab"] integerValue];_tabs.segmentStyle=NSSegmentStyleRounded;
    [_tabs setAccessibilityLabel:ui[@"accessibility"]];
    [self addSubview:_tabs];
    NSScrollView *scroller=[[NSScrollView alloc] initWithFrame:BTBounds(ui[@"scrollFrame"])];
    scroller.drawsBackground=NO;scroller.hasVerticalScroller=YES;scroller.scrollerStyle=NSScrollerStyleOverlay;
    _body=[[NSTextView alloc] initWithFrame:scroller.contentView.bounds];
    _body.editable=NO;_body.selectable=YES;_body.drawsBackground=NO;
    _body.minSize=NSMakeSize(0,0);_body.maxSize=NSMakeSize(CGFLOAT_MAX,CGFLOAT_MAX);
    _body.verticallyResizable=YES;_body.horizontallyResizable=NO;_body.autoresizingMask=NSViewWidthSizable;
    _body.textContainer.widthTracksTextView=YES;_body.textContainerInset=NSMakeSize([ui[@"inset"][0] doubleValue],[ui[@"inset"][1] doubleValue]);
    scroller.documentView=_body;[self addSubview:scroller];
    views[@"tabs"]=_tabs;views[@"scroll"]=scroller;
    _layoutViews=[views objectsForKeys:ui[@"layout"] notFoundMarker:NSNull.null];
    NSAssert(_layoutViews.count==7 && ![_layoutViews containsObject:NSNull.null],@"Invalid inspector layout");
    [self render:ui];
    return self;
}
- (void)drawRect:(NSRect)dirty {
    [BTColor([windowDefaults[@"ink"] integerValue],1) setFill];NSRectFill(self.bounds);
    BTDrawChrome(self.bounds,5,nil);
}
- (void)layout {
    [super layout];
    double frames[28];
    bt_inspector_frames(NSWidth(self.bounds),NSHeight(self.bounds),frames,28);
    for (NSUInteger i = 0; i < _layoutViews.count; i++) [_layoutViews[i] setFrame:BTFrame(frames,i)];
}
- (void)render:(NSDictionary *)plan {
    if (!plan) return;
    _retry.hidden=![plan[@"retry"] boolValue];
    [_body setAccessibilityLabel:plan[@"label"]];
    NSMutableAttributedString *out=[NSMutableAttributedString new];
    for (NSDictionary *line in plan[@"lines"])BTInfoAppend(out,line);
    if ([plan[@"announcement"] length])
        NSAccessibilityPostNotificationWithUserInfo(self,NSAccessibilityAnnouncementRequestedNotification,
            @{NSAccessibilityAnnouncementKey:plan[@"announcement"],NSAccessibilityPriorityKey:@(NSAccessibilityPriorityMedium)});
    [_body.textStorage setAttributedString:out];
    [_body setSelectedRange:NSMakeRange(0,0)];[_body scrollPoint:NSZeroPoint];
}
- (void)switchTab:(id)sender {
    if((NSUInteger)_tabs.selectedSegment<_tabEvents.count)[self discussion:_tabEvents[_tabs.selectedSegment] token:nil facts:nil];
}
- (void)retryComments:(id)sender { [self discussion:@"retry" token:nil facts:nil]; }
- (void)discussion:(NSString *)event token:(NSNumber *)token facts:(NSDictionary *)facts {
    NSMutableDictionary *input=[@{@"event":event,@"state":_session,@"token":token ?: @0} mutableCopy];
    if(facts)[input addEntriesFromDictionary:facts];
    NSDictionary *plan=BTValues(bt_inspector,input,NO);
    if(!plan)return;
    _session=plan[@"state"];
    for(NSString *op in plan[@"commands"]){
        if([op isEqual:@"cancel"]){
            if(_request.running)[_request terminate];
            _request=nil;
        }else if([op isEqual:@"release"])_request=nil;
        else if([op isEqual:@"render"])[self render:[plan[@"views"] firstObject]];
        else if([op isEqual:@"fetch"])[self fetchComments:[plan[@"requests"] firstObject]];
        else if([op isEqual:@"dismiss"])BTCloseVideoDetails(self.window);
        else if([op isEqual:@"channel"])[NSNotificationCenter.defaultCenter postNotificationName:@"BTBrowseChannel"
            object:plan[@"channel"] userInfo:@{@"title":plan[@"title"]}];
    }
}
- (void)fetchComments:(NSDictionary *)request {
    NSString *key=_session[@"id"];
    NSNumber *generation=_session[@"discussion"][@"generation"];
    NSTask *task=BTLaunchExtractor(request,NULL);
    if(!task){[self discussion:@"unavailable" token:generation facts:nil];return;}
    _request=task;
    __weak BTVideoInspector *weak=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        NSData *data=BTReadExtractor(task);
        NSMutableDictionary *delivery=[BTCommentDelivery(BTParseComments(data,key),task.terminationStatus) mutableCopy];
        delivery[@"id"]=key;
        dispatch_async(dispatch_get_main_queue(),^{
            [weak discussion:@"delivery" token:generation facts:delivery];
        });
    });
}
- (void)closeInspector:(id)sender { [self discussion:@"dismiss" token:nil facts:nil]; }
- (void)openChannel:(id)sender { [self discussion:@"visit" token:nil facts:nil]; }
- (void)viewWillMoveToWindow:(NSWindow *)next {
    if(!next)[self discussion:@"close" token:nil facts:nil];
    [super viewWillMoveToWindow:next];
}
@end

static BTVideoInspector *BTDetailsForWindow(NSWindow *window) {
    for(NSView *container in window.contentView.subviews)for(NSView *child in container.subviews)
        if([child isKindOfClass:BTVideoInspector.class])return (BTVideoInspector *)child;
    return nil;
}
static void BTCloseVideoDetails(NSWindow *window) {
    BTVideoInspector *panel=BTDetailsForWindow(window);
    if(!panel)return;
    [panel removeFromSuperview];
    [NSNotificationCenter.defaultCenter postNotificationName:@"BTVideoDetailsLayoutChanged" object:window];
}
static void BTShowVideoDetails(NSWindow *window,NSDictionary *video,NSView *player) {
    BTVideoInspector *panel=[[BTVideoInspector alloc] initWithVideo:video];
    [player addSubview:panel];
    [NSNotificationCenter.defaultCenter postNotificationName:@"BTVideoDetailsLayoutChanged" object:window];
}
