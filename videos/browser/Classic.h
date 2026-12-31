// Native list controls with the high-contrast gloss of early mobile YouTube.
static void ClassicCaption(NSString *s, NSRect r, CGFloat size, NSColor *color, NSInteger align){
    NSMutableParagraphStyle *p=[NSMutableParagraphStyle new];
    p.alignment=align;p.lineBreakMode=NSLineBreakByTruncatingTail;
    [s drawInRect:r withAttributes:@{NSParagraphStyleAttributeName:p,NSFontAttributeName:[NSFont systemFontOfSize:size weight:BTFontWeight([browserModel[@"controls"][@"captionWeight"] intValue])],NSForegroundColorAttributeName:color}];
}
static void ClassicGloss(NSRect r,CGFloat radius,unsigned a,unsigned b,unsigned c,unsigned d){
    [NSGraphicsContext saveGraphicsState];[BTShape(r,radius) addClip];
    NSArray *stops=browserModel[@"controls"][@"glossStops"];
    CGFloat locations[4];
    for(NSUInteger i=0;i<4;i++)locations[i]=[stops[i] doubleValue];
    NSGradient *glass=[[NSGradient alloc] initWithColors:@[GColor(a),GColor(b),GColor(c),GColor(d)] atLocations:locations colorSpace:NSColorSpace.deviceRGBColorSpace];
    [glass drawFromPoint:NSMakePoint(0,NSMinY(r)) toPoint:NSMakePoint(0,NSMaxY(r)) options:0];
    [NSGraphicsContext restoreGraphicsState];
}
@interface ClassicBar:Canvas
@property BOOL bottom;
@property(copy) NSString *caption;
@end
// The Blood plan borrows a stack buffer for the duration of one draw.
static void ClassicIcon(NSString *, const double *, NSColor *);
static void BTPaint(const double *commands, NSUInteger count, NSString *title, NSString *symbol,
                    NSArray<NSString *> *labels, NSImage *art) {
    for(NSUInteger i=0;i<count;i++){
        const double *p=commands+10*i;
        NSRect r=BTFrame(p+1,0);
        double fitted[4];
        switch((int)p[0]){
            case 1: ClassicGloss(r,p[5],p[6],p[7],p[8],p[9]); break;
            case 2: BTFill(r,p[5],BTColor(p[6],p[7])); break;
            case 3: ClassicCaption(p[8]<0 ? symbol : p[8] ? browserModel[@"controls"][@"captions"][(int)p[8]] : title,
                r,p[5],BTColor(p[6],p[7]),p[9] ? NSTextAlignmentCenter : NSTextAlignmentLeft); break;
            case 4: BTRim(r,p[5],BTColor(p[6],p[8]),p[7]); break;
            case 6: ClassicIcon(p[7] ? browserModel[@"controls"][@"icons"][(int)p[7]] : symbol,
                p,BTColor(p[6],1)); break;
            case 7: BTGradient(r,p[5],BTGlass(1,p[6]),BTGlass(1,p[7])); break;
            case 8:
            case 9: {
                enum { capacity=128, fields=4*(capacity+1) };
                double batch[fields];
                NSBezierPath *mesh=p[0]==9 ? [NSBezierPath bezierPath] : nil;
                NSUInteger first=0,n;
                do {
                    n=bt_texture_batch(p,10,first,batch,fields);
                    for(NSUInteger j=0;j<n;j++){
                        NSRect frame=BTFrame(batch,j+1);
                        if(mesh)[mesh appendBezierPathWithOvalInRect:frame];
                        else BTFill(frame,0,BTColor(p[6],batch[2]));
                    }
                    first+=n;
                } while(n==capacity);
                if(mesh && first){
                    NSAffineTransform *shift=[NSAffineTransform transform];
                    [shift translateXBy:batch[0] yBy:batch[1]];
                    [BTGlass(1,batch[3]) setFill]; [[shift transformBezierPath:mesh] fill];
                    [BTColor(p[6],batch[2]) setFill]; [mesh fill];
                }
                break;
            }
            case 10: {
                NSBezierPath *line=[NSBezierPath bezierPath];
                [line moveToPoint:r.origin]; [line lineToPoint:NSMakePoint(p[3],p[4])];
                line.lineWidth=p[5]; [BTColor(p[6],p[7]) setStroke]; [line stroke];
                break;
            }
            case 11: {
                NSColor *start=[BTColor(p[6],1) colorWithAlphaComponent:p[7]];
                NSGradient *glow=[[NSGradient alloc] initWithStartingColor:start endingColor:NSColor.clearColor];
                [glow drawFromCenter:r.origin radius:0 toCenter:r.origin radius:p[5] options:0];
                break;
            }
            case 17: BTRim(r,p[5],NSColor.keyboardFocusIndicatorColor,p[6]);break;
            case 21: {
                NSBezierPath *mark=[NSBezierPath bezierPath];
                [mark moveToPoint:r.origin]; [mark lineToPoint:NSMakePoint(p[3],p[4])];
                [mark lineToPoint:NSMakePoint(p[1],p[5])]; [mark closePath];
                [BTColor(p[6],1) setFill]; [mark fill]; break;
            }
            case 12: GWell(r,p[5]); break;
            case 13: [BTColor(p[6],1) setFill]; NSRectFill(r); break;
            case 5: BTGradient(r,p[5],BTColor(p[6],1),BTColor(p[7],1)); break;
            case 14: {
                NSString *text=labels[(NSUInteger)p[8]];
                NSFontWeight weight=BTFontWeight((int)p[7]);
                if(p[9]>0){
                    NSFont *font=[NSFont systemFontOfSize:p[5] weight:weight];
                    CGFloat height=[text boundingRectWithSize:NSMakeSize(NSWidth(r),CGFLOAT_MAX)
                        options:NSStringDrawingUsesLineFragmentOrigin attributes:@{NSFontAttributeName:font}].size.height;
                    if(bt_listing_bounds(p,10,font.ascender-font.descender+font.leading,height,fitted,4))r=BTFrame(fitted,0);
                }
                GText(text,r,p[5],weight,BTColor(p[6],1),p[9]!=0);
                break;
            }
            case 15:
                [NSGraphicsContext saveGraphicsState];[BTShape(r,p[5]) addClip];
                if(p[9]){[BTColor(p[9],1) setFill];NSRectFill(r);}
                if(bt_listing_bounds(p,10,0,0,fitted,4))
                    [art drawInRect:BTFrame(fitted,0)
                        fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
                if(!p[8])[NSGraphicsContext restoreGraphicsState];
                break;
            case 16:
                [labels[(NSUInteger)p[8]] drawAtPoint:r.origin withAttributes:@{
                    NSFontAttributeName:[NSFont monospacedDigitSystemFontOfSize:p[5] weight:BTFontWeight((int)p[9])],
                    NSForegroundColorAttributeName:BTColor(p[6],1)}];
                break;
            case 18: [NSGraphicsContext restoreGraphicsState];break;
            case 19: ClassicCaption(labels[(NSUInteger)p[8]],r,p[5],BTColor(p[6],p[7]),p[9] ? NSTextAlignmentCenter : NSTextAlignmentLeft);break;
            case 20: {
                NSColor *ink=BTColor(p[6],1);
                NSMutableDictionary *attrs=[@{NSFontAttributeName:[NSFont monospacedSystemFontOfSize:p[5] weight:BTFontWeight((int)p[9])],
                    NSForegroundColorAttributeName:[ink colorWithAlphaComponent:p[7]]} mutableCopy];
                if(p[3]>0){
                    NSShadow *glow=[NSShadow new];glow.shadowBlurRadius=p[3];glow.shadowOffset=NSZeroSize;
                    glow.shadowColor=[ink colorWithAlphaComponent:p[4]];attrs[NSShadowAttributeName]=glow;
                }
                [labels[(NSUInteger)p[8]] drawAtPoint:r.origin withAttributes:attrs];
                break;
            }
        }
    }
}
static void BTDrawCommands(const double *commands, NSUInteger count, NSString *title, NSString *symbol) {
    BTPaint(commands,count,title,symbol,nil,nil);
}
static void BTDrawListing(const double *commands, NSUInteger count, NSArray<NSString *> *labels, NSImage *art) {
    BTPaint(commands,count,nil,nil,labels,art);
}
static void BTDrawChrome(NSRect bounds, NSUInteger kind, NSString *title) {
    double commands[100];
    NSUInteger count = bt_chrome(NSWidth(bounds),NSHeight(bounds),kind,commands,100);
    BTDrawCommands(commands,count,title,nil);
}
@implementation ClassicBar
- (void)drawRect:(NSRect)dirty {
    BTDrawChrome(self.bounds,_bottom ? 1 : 0,_caption ?: @"");
}
@end
static void ClassicIcon(NSString *name,const double *command,NSColor *color){
    NSImage *icon=[[NSImage imageWithSystemSymbolName:name accessibilityDescription:nil] imageWithSymbolConfiguration:[NSImageSymbolConfiguration configurationWithPointSize:command[5] weight:BTFontWeight((int)command[8])]];
    double bounds[4];
    if(!bt_listing_bounds(command,10,icon.size.width,icon.size.height,bounds,4))return;
    NSRect area=BTFrame(bounds,0);
    CGContextRef ctx=NSGraphicsContext.currentContext.CGContext;
    CGContextBeginTransparencyLayer(ctx,NULL);
    [icon drawInRect:area fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
    [color setFill];NSRectFillUsingOperation(area,NSCompositingOperationSourceIn);
    CGContextEndTransparencyLayer(ctx);
}
@interface ClassicRow:Tile {
    @public double frames[24];
}
@property(copy) NSArray<NSString *> *labels;
@end
@implementation ClassicRow
- (void)drawRect:(NSRect)dirty{
    double commands[90];
    NSUInteger count=bt_row_chrome(NSWidth(self.bounds),NSHeight(self.bounds),self.hover,self.highlighted,
                                   _labels[2].length,frames,24,commands,90);
    BTDrawListing(commands,count,_labels,self.art);
}
@end
@interface ClassicSection:Canvas
@property(copy) NSString *title;
@end
@implementation ClassicSection
- (void)drawRect:(NSRect)dirty{
    BTDrawChrome(self.bounds,4,_title);
}
@end

// Draw a single shared transport for both decoders. In fullscreen the same
// controls sit over the picture, leaving the video rectangle unchanged.
@interface NowPlayingView : Canvas
@property(copy) NSString *liveHeading;
@property BOOL bare;
@end
@implementation NowPlayingView
- (void)drawRect:(NSRect)dirty {
    double commands[100];
    NSUInteger count=bt_player_chrome(NSWidth(self.bounds),NSHeight(self.bounds),_bare,_liveHeading!=nil,commands,100);
    BTDrawCommands(commands,count,_liveHeading ?: playerStyle[@"nowPlaying"],nil);
}
@end

@interface BTSeekCell:NSSliderCell
@end
@implementation BTSeekCell
- (void)drawSeek:(NSRect)r knob:(BOOL)knob {
    double commands[20];
    NSUInteger count=bt_seek_chrome(NSMinX(r),NSMinY(r),NSWidth(r),NSHeight(r),knob,self.highlighted,
                                    self.doubleValue,self.minValue,self.maxValue,commands,20);
    BTDrawCommands(commands,count,nil,nil);
}
- (void)drawBarInside:(NSRect)bar flipped:(BOOL)flipped { [self drawSeek:bar knob:NO]; }
- (void)drawKnob:(NSRect)r { [self drawSeek:r knob:YES]; }
@end
// Render portable labels with native typography. Responsive screens pass
// their layout buffer, fixed sheets use the rectangles in the model.
static NSDictionary *BTLabels(NSView *parent, NSArray *labels, const double *layout) {
    NSMutableDictionary *bindings = [NSMutableDictionary dictionary];
    for (NSDictionary *spec in labels) {
        NSRect frame = layout ? BTFrame(layout,[spec[@"slot"] unsignedIntegerValue]) : BTBounds(spec[@"frame"]);
        NSString *text = spec[@"text"], *font = spec[@"font"];
        if ([spec[@"uppercase"] boolValue]) text = text.uppercaseString;
        CGFloat size = [spec[@"pointSize"] doubleValue];
        int weight = [spec[@"weight"] intValue];
        NSInteger lines = [spec[@"lines"] integerValue];
        NSTextField *label;
        if (lines) {
            label = [NSTextField wrappingLabelWithString:text];
            label.frame = frame;
            label.maximumNumberOfLines = lines;
            label.cell.truncatesLastVisibleLine = YES;
            [parent addSubview:label];
        } else label = textAt(parent,text,size,frame,weight);
        if ([font isEqual:@"digits"]) label.font = [NSFont monospacedDigitSystemFontOfSize:size weight:BTFontWeight(weight)];
        else if (font.length) label.font = [NSFont fontWithName:font size:size] ?: [NSFont systemFontOfSize:size weight:BTFontWeight(weight)];
        if ([spec[@"color"] integerValue]) label.textColor = BTColor([spec[@"color"] doubleValue],1);
        if ([spec[@"tracking"] doubleValue]) label.attributedStringValue = [[NSAttributedString alloc]
            initWithString:text attributes:@{NSKernAttributeName:spec[@"tracking"],
                NSFontAttributeName:label.font,NSForegroundColorAttributeName:label.textColor}];
        if ([spec[@"alignment"] isEqual:@"center"]) label.alignment = NSTextAlignmentCenter;
        if ([spec[@"alignment"] isEqual:@"trailing"]) label.alignment = NSTextAlignmentRight;
        if ([spec[@"hint"] length]) label.toolTip = spec[@"hint"];
        if ([spec[@"role"] length]) bindings[spec[@"role"]] = label;
    }
    return bindings;
}
