// A local station has a finite shuffled rotation, independent of the Guide.
static NSArray *BTStationHandles(NSArray *items, NSArray *order){
    NSMutableArray *deck=[NSMutableArray arrayWithCapacity:order.count];
    for(NSNumber *index in order)[deck addObject:items[index.unsignedIntegerValue]];
    return deck;
}

static NSArray *BTRotation(NSArray *items, NSString *last){
    NSArray *order=BTValues(bt_rotation,@{@"seed":@(arc4random_uniform(2147483646)+1),@"ids":BTQueueIDs(items),@"last":last ?: @""},NO);
    return BTStationHandles(items,order);
}

// Brief, event-driven updates. No display timer while a station is playing.
static void BTAnimatePanel(NSView *view, enum BTMotion kind, void (^update)(CGFloat)){
    double start=CACurrentMediaTime();
    __block double interval;
    BOOL (^draw)(double)=^BOOL(double elapsed){
        double sample[2]={0};
        BOOL done=bt_motion(kind,elapsed,NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion,sample,2);
        interval=sample[1];update(sample[0]);view.needsDisplay=YES;
        return done;
    };
    if(draw(0))return;
    [NSTimer scheduledTimerWithTimeInterval:interval repeats:YES block:^(NSTimer *timer){
        if(draw(CACurrentMediaTime()-start))[timer invalidate];
    }];
}

// Shown only while the stream opens. No artificial intermission.
@interface BTStationID:Canvas
@property(copy) NSString *channel;
@property(copy) NSString *program;
@property NSInteger lights;
@property NSInteger pulse;
@end
@implementation BTStationID
- (void)tune {
    NSInteger token=++_pulse;
    BTAnimatePanel(self,BTSignalLights,^(CGFloat value){if(token==self.pulse)self.lights=value;});
}
- (NSView *)hitTest:(NSPoint)p {return nil;}
- (void)drawRect:(NSRect)dirty {
    double commands[100];
    NSUInteger n = bt_receiver(NSWidth(self.bounds),NSHeight(self.bounds),_lights,0,commands,100);
    BTDrawCommands(commands,n,_channel,_program);
}
@end

@interface BTTelevision:Canvas
@property(copy) NSString *channel;
@property(nonatomic) NSInteger number;
@property(nonatomic,strong) NSDictionary *dial;
@property CGFloat afterglow;
@end
@implementation BTTelevision
- (NSInteger)number {return [_dial[@"number"] integerValue];}
- (void)setNumber:(NSInteger)value {
    NSInteger previous=self.number;
    NSDictionary *dial=BTDecode(0,^(uint8_t *out,size_t length){return bt_dial(previous,value,out,length);});
    if(![dial[@"changed"] boolValue])return;
    _dial=dial;_afterglow=0;self.needsDisplay=YES;
    if([dial[@"animate"] boolValue])BTAnimatePanel(self,BTAfterglow,^(CGFloat alpha){
        if(self.dial==dial)self.afterglow=alpha;
    });
}
- (void)drawRect:(NSRect)dirty {
    double commands[230];
    NSUInteger n=bt_receiver(NSWidth(self.bounds),NSHeight(self.bounds),-1,_afterglow,commands,230);
    BTDrawListing(commands,n,@[_channel ?: @"",_dial[@"digits"] ?: @"",_dial[@"previous"] ?: @""],nil);
}
@end
@interface BTChannelKey:ClassicKey
@property NSInteger position,pressToken;
@property CGFloat depth;
@end
@implementation BTChannelKey
- (void)clickFeedback {
    NSInteger token=++_pressToken;
    BTAnimatePanel(self,BTPressDepth,^(CGFloat value){
        if(self.pressToken==token)self.depth=value;
    });
}
- (void)drawRect:(NSRect)dirty {
    double commands[50];
    NSUInteger n = bt_receiver_key(NSWidth(self.bounds),NSHeight(self.bounds),_position,
                                    self.highlighted,self.hover,_depth,commands,50);
    [NSGraphicsContext saveGraphicsState];
    NSRectClip(self.bounds);
    BTDrawCommands(commands,n,self.title,self.symbol);
    [NSGraphicsContext restoreGraphicsState];
}
@end
@interface BTQuality:NSPopUpButton
@property(copy) NSString *symbol;
@property BOOL receiver;
@end
@implementation BTQuality
- (void)drawRect:(NSRect)dirty {
    if(!_receiver){[super drawRect:dirty];return;}
    double commands[50];
    NSUInteger n = bt_receiver_key(NSWidth(self.bounds),NSHeight(self.bounds),-1,NO,NO,0,commands,50);
    BTDrawCommands(commands,n,self.title,self.symbol);
}
@end
