// Native cable-style listings. Channel numbers are local to the current lineup.
static NSColor *GColor(unsigned rgb){ return BTColor(rgb,1); }
static void GText(NSString *s,NSRect box,CGFloat size,NSFontWeight weight,NSColor *color,BOOL wrap){
    NSMutableParagraphStyle *style=[NSMutableParagraphStyle new];
    style.lineBreakMode=wrap?NSLineBreakByWordWrapping:NSLineBreakByTruncatingTail;
    [s drawWithRect:box options:NSStringDrawingUsesLineFragmentOrigin|NSStringDrawingTruncatesLastVisibleLine
        attributes:@{NSFontAttributeName:[NSFont systemFontOfSize:size weight:weight],NSForegroundColorAttributeName:color,NSParagraphStyleAttributeName:style}];
}
static NSString *GTime(NSDictionary *v){
    NSInteger t=[v[@"duration"] respondsToSelector:@selector(integerValue)]?[v[@"duration"] integerValue]:0;
    uint8_t buf[32];
    NSData *status=[string(v[@"live_status"]) dataUsingEncoding:NSUTF8StringEncoding];
    size_t length = bt_duration(t,status.bytes,status.length,buf,sizeof buf);
    return [[NSString alloc] initWithBytes:buf length:length encoding:NSUTF8StringEncoding];
}
// Satin steel edge, dark glass well, and an inset key legend.
static void GWell(NSRect rect,CGFloat radius) {
    double commands[40];
    NSUInteger n=bt_guide_well(NSMinX(rect),NSMinY(rect),NSWidth(rect),NSHeight(rect),radius,commands,40);
    BTDrawCommands(commands,n,nil,nil);
}
static void BTDrawListing(const double *, NSUInteger, NSArray<NSString *> *, NSImage *);
@interface GuideBoard:Canvas
@property CGFloat split;
@end
@implementation GuideBoard
- (void)drawRect:(NSRect)dirty{
    CGFloat w=NSWidth(self.bounds),h=NSHeight(self.bounds);
    double commands[650];
    NSUInteger count=bt_board_paint(w,h,_split,commands,650);
    BTDrawListing(commands,count,browserModel[@"controls"][@"legend"],nil);
}
@end

@interface GuideCell:BTControl <BTArtwork>
@property(nonatomic,strong) NSDictionary *item;
@property(nonatomic,copy) NSString *runtime;
@property(nonatomic,strong) NSImage *art;
@property(nonatomic,weak) id artBinding;
@property(nonatomic,copy) NSString *topic;
@property NSInteger number;
@property BOOL selected,preview;
@end
@implementation GuideCell
- (void)setItem:(NSDictionary *)item {
    _item=item;
    _runtime=GTime(item);
    self.needsDisplay=YES;
}
- (void)drawRect:(NSRect)dirty{
    CGFloat w=NSWidth(self.bounds),h=NSHeight(self.bounds);
    NSString *duration=_runtime ?: @"";
    double commands[120];
    NSUInteger count=bt_cell_paint(w,h,_preview,_selected,_number!=0,self.hover,self.highlighted,
        self.window.firstResponder==self && self.window.keyWindow,_item!=nil,duration.length,
        _art.size.width,_art.size.height,commands,120);
    BTDrawListing(commands,count,@[self.title,_topic ?: @"",duration,@(_number).stringValue],_art);
}
@end

// Select distinct items from a channel's bounded /videos feed, retaining the topic pick.
static NSArray *guidePrograms(NSDictionary *pick,NSArray *uploads){
    return BTValues(bt_programs,@{@"pick":pick,@"uploads":uploads},YES);
}
