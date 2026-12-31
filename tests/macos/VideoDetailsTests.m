// Linked into the disposable test adapter by eval/check.sh.
#import <assert.h>
// Capture downloads without starting a network connection.
@interface BTArtworkProbe : Tube
@property NSInteger starts;
@property NSString *lastKey;
@property BTArtDownload *lastDownload;
@end
@implementation BTArtworkProbe
- (instancetype)init {
    if((self=[super init])){
        downloads=[NSMutableDictionary dictionary];
        images=[NSCache new];
    }
    return self;
}
- (void)startArtwork:(BTArtDownload *)download key:(NSString *)key {
    self.starts++;
    self.lastKey=key;
    self.lastDownload=download;
}
@end

static void testArtworkBindings(NSString *video) {
    Tile *a=[Tile new], *b=[Tile new];
    __weak Tube *released;
    BTArtDownload *pending;
    @autoreleasepool {
        BTArtworkProbe *host=[BTArtworkProbe new];
        released=host;
        NSImage *small=[[NSImage alloc] initWithSize:NSMakeSize(32,18)];
        NSImage *large=[[NSImage alloc] initWithSize:NSMakeSize(64,36)];
        [host loadArtwork:a video:video preview:NO];
        [host loadArtwork:b video:video preview:NO];
        assert(host.starts==1 && a.artBinding==b.artBinding && a.artBinding);
        BTArtDownload *first=host.lastDownload;
        NSString *thumbnail=host.lastKey;
        [host loadArtwork:a video:video preview:YES];
        assert(host.starts==2 && a.artBinding!=b.artBinding);
        [host finishArtwork:first key:thumbnail image:small];
        assert(!a.art && b.art==small);
        [host finishArtwork:host.lastDownload key:host.lastKey image:nil];
        [host loadArtwork:a video:video preview:YES];
        assert(host.starts==3);
        [host finishArtwork:host.lastDownload key:host.lastKey image:large];
        assert(a.art==large);
        [host loadArtwork:a video:video preview:NO];
        assert(host.starts==3 && a.art==small);
        [host loadArtwork:a video:@"../bad" preview:NO];
        assert(!a.art && !a.artBinding);
        [host loadArtwork:a video:@"abcdefghijk" preview:NO];
        pending=host.lastDownload;
        [host stopArtwork];
        [host finishArtwork:pending key:host.lastKey image:large];
        [host loadArtwork:a video:video preview:NO];
        assert(!a.art && host.starts==4);
    }
    assert(!released && pending);
}

// Record restoration without issuing a subtitle request.
@interface BTCaptionProbe : BTSubtitles
@property(copy) NSString *restored;
@end
@implementation BTCaptionProbe
- (void)selectTrack:(NSString *)key { self.restored=key; }
@end
static void testCaptionBindings(void) {
    BTCaptionProbe *view=[BTCaptionProbe new];
    NSDictionary *metadata=@{@"subtitles":@{@"en":@[
        @{@"ext":@"json3",@"name":@"Rejected",@"url":@"https://example.org/rejected"},
        @{@"ext":@"json3",@"name":@"Zulu",@"url":@"https://www.youtube.com/first"},
        @{@"ext":@"json3",@"name":@"Alpha",@"url":@"https://www.youtube.com/second"}]},
        @"automatic_captions":@{@"en":@[@{@"ext":@"json3",@"url":@"https://www.youtube.com/auto"}]}};
    [view prepare:metadata preferred:@"subtitles/en"];
    assert([view.restored isEqual:@"subtitles/en"] && view.tracks.count==2);
    assert(!view.urls[@1] && [view.urls[view.tracks[view.restored]].path isEqual:@"/first"]);
    assert([view.urls[view.tracks[@"automatic_captions/en"]].path isEqual:@"/auto"]);
    NSDictionary *menu=[view menuForTrack:@"automatic_captions/en"];
    assert([menu[@"items"] count]==3 && ![menu.description containsString:@"https://"]);
    [view prepare:nil preferred:@"subtitles/en"];
    assert(!view.tracks.count && !view.urls.count && [view.restored isEqual:@""]);
}

// Drive the real account adapter while binding all external effects to memory.
@interface BTAccountProbe : BTGoogle
@property(copy) NSString *reply,*mode,*refreshValue;
@property(copy) NSDictionary *record,*sent,*fields;
@end
@implementation BTAccountProbe
- (void)alert:(NSDictionary *)plan reply:(NSString *)reply picker:(NSPopUpButton *)picker {
    self.reply=reply;
}
- (void)authorize:(NSString *)mode progress:(NSDictionary *)plan {
    assert([plan[@"action"] isEqual:@"wait"]);
    self.mode=mode;
}
- (void)sendPlan:(NSDictionary *)plan fields:(NSDictionary *)fields page:(NSString *)page refresh:(NSString *)refresh {
    self.sent=plan;self.fields=fields;
    self.refreshValue=refresh;
}
- (void)store:(NSDictionary *)record { self.record=record; }
- (void)receive:(NSDictionary *)payload {
    NSDictionary *sent=self.sent[@"state"];
    NSData *data=[NSJSONSerialization dataWithJSONObject:payload options:0 error:nil];
    [self advance:@{@"event":@"response",@"requestPhase":sent[@"phase"],@"serial":sent[@"serial"],
        @"facts":@{@"status":@200}} local:@{@"data":data,@"refresh":self.refreshValue ?: @""}];
}
@end
static void testAccountAdapter(void) {
    assert(!BTActive);
    BTAccountProbe *probe=[BTAccountProbe new];
    BTActive=probe;
    probe.client=@{@"client_id":@"fixture",@"client_secret":@"fixture-secret",@"extra":@"unused"};
    NSDictionary *policy=BTValues(bt_account_policy,@{},NO);
    NSDictionary *browserFields=BTBoundFields(policy[@"authorizeFields"],@{@"client":probe.client,
        @"local":@{@"redirect":@"fixture-uri",@"state":@"fixture-nonce",@"challenge":@"fixture-challenge",
                    @"code_verifier":@"not-for-the-browser"}});
    assert(browserFields.count==4 && [browserFields[@"code_challenge"] isEqual:@"fixture-challenge"]);
    assert(!browserFields[@"client_secret"] && !browserFields[@"code_verifier"]);
    probe.account=@{@"refresh":@"fixture-refresh"};
    [probe advance:@{@"event":@"open",@"loaded":@YES,@"configured":@YES,@"valid":@YES}];
    assert([probe.reply isEqual:@"choose"]);
    [probe advance:@{@"event":probe.reply,@"choice":@0,@"replyTo":probe.flow[@"presentation"]}];
    assert([probe.mode isEqual:@"login"]);
    [probe advance:@{@"event":@"callback",@"facts":@{@"received":@YES}} local:@{@"code":@"fixture-code",
        @"redirect_uri":@"fixture-uri",@"code_verifier":@"fixture-verifier",@"extra":@"unused",@"grant_type":@"unused"}];
    assert(probe.fields.count==6 && [probe.fields[@"grant_type"] isEqual:@"authorization_code"]);
    assert([probe.fields[@"code"] isEqual:@"fixture-code"] && [probe.fields[@"client_secret"] isEqual:@"fixture-secret"]);
    assert(!probe.fields[@"extra"] && !probe.fields[@"refresh_token"]);
    NSArray *binding=probe.sent[@"request"][0][@"form"];
    assert(!BTBoundFields(binding,@{@"client":probe.client,@"request":probe.sent[@"request"][0],@"local":@{}}));
    assert([probe.sent[@"state"][@"phase"] isEqual:@"tokens"]);
    [probe receive:@{@"access_token":@"fixture-access"}];
    assert([probe.access isEqual:@"fixture-access"] && [probe.refreshValue isEqual:@"fixture-refresh"]);
    assert(![probe.sent.description containsString:@"fixture-"]);
    [probe receive:@{@"email":@"fixture@example.invalid",@"sub":@"fixture-user",@"email_verified":@YES}];
    assert([probe.record[@"refresh"] isEqual:@"fixture-refresh"] && [probe.record[@"sub"] isEqual:@"fixture-user"]);
    assert(![probe.flow.description containsString:@"fixture-"]);
    [probe advance:@{@"event":@"close"}];
    assert(!BTActive && !probe.access);
    BTActive=probe;
    probe.flow=@{@"phase":@"menu",@"offered":@[@"subscriptions"]};
    probe.client=@{@"client_id":@"fixture",@"client_secret":@"fixture-secret"};
    probe.account=@{@"refresh":@"fixture-refresh",@"email":@"fixture@example.invalid"};
    [probe advance:@{@"event":@"choose",@"choice":@0}];
    assert(probe.fields.count==4 && [probe.fields[@"grant_type"] isEqual:@"refresh_token"]);
    assert([probe.fields[@"refresh_token"] isEqual:@"fixture-refresh"] && !probe.fields[@"email"]);
    [probe receive:@{@"access_token":@"fixture-access",@"refresh_token":@"fixture-new",
                     @"scope":@"https://www.googleapis.com/auth/youtube.readonly"}];
    assert([probe.refreshValue isEqual:@"fixture-new"] && !probe.fields.count);
    [probe advance:@{@"event":@"close"}];
    assert(!BTActive);
}

static void testWindowControls(void) {
    NSDictionary *behavior=@{@"largeSearch":@YES,@"wholeSearch":@YES,@"seekMin":@0,@"seekMax":@1,
        @"continuousSeek":@NO,@"clockWeight":@1,@"centerClock":@YES};
    NSSearchField *search=(NSSearchField *)BTWindowControl(@{@"kind":@"search",@"label":@"Find"},behavior);
    assert(search.sendsWholeSearchString && search.controlSize==NSControlSizeLarge);
    NSSlider *slider=(NSSlider *)BTWindowControl(@{@"kind":@"slider"},behavior);
    assert(slider.minValue==0 && slider.maxValue==1 && !slider.continuous);
    NSTextField *clock=(NSTextField *)BTWindowControl(@{@"kind":@"clock",@"size":@13},behavior);
    assert(clock.alignment==NSTextAlignmentCenter && clock.font.pointSize==13);
    slider=(NSSlider *)BTWindowControl(@{@"kind":@"slider"},@{@"seekMin":@2,@"seekMax":@4,@"continuousSeek":@YES});
    assert(slider.minValue==2 && slider.maxValue==4 && slider.continuous);
}

void bt_test_VideoDetails(void) {
    @autoreleasepool {
        NSString *key=@"aqz-KE-bpKQ";
        NSData *extractedRows=[@"{\"id\":\"00000000001\"}\n{\"id\":\"00000000002\",\"channel\":\"Second\"}" dataUsingEncoding:NSUTF8StringEncoding];
        NSDictionary *watch=BTExtractorReply(extractedRows,@"00000000002",NO,YES);
        assert([watch[@"video"][@"channel"] isEqual:@"Second"] && ![watch[@"items"] count]);
        assert(!BTExtractorReply(extractedRows,@"00000000003",NO,YES)[@"video"]);
        NSDictionary *shelf=BTExtractorReply(extractedRows,@"",YES,YES);
        assert([shelf[@"items"] count]==2 && [shelf[@"creators"][1][0] isEqual:@"Second"]);
        assert([BTExtractorReply(nil,nil,NO,NO)[@"message"] isEqual:@"unavailable"]);
        testWindowControls();
        testArtworkBindings(key);
        testCaptionBindings();
        testAccountAdapter();
        NSDictionary *intent=BTValues(bt_browser_action,@{@"event":@"search",@"section":@0,
            @"text":@"https://youtube.com/watch?v=aqz-KE-bpKQ",@"host":@"youtube.com",
            @"scheme":@"https",@"query":@[@[@"v",key]]},YES);
        assert([intent[@"id"] isEqual:key]);
        assert(!BTMediaURL(@"http://fixture.googlevideo.com/video",NO));
        assert(!BTMediaURL(@"https://user@fixture.googlevideo.com/video",NO));
        assert(!BTMediaURL(@"https://fixture.googlevideo.com.example.org/video",NO));
        assert(!BTMediaURL(NSNull.null,NO));
        assert(!BTMediaURL(@"https://fixture.googlevideo.com/video",YES));
        assert(BTMediaURL(@"https://www.youtube.com/captions",YES));
        NSString *videoURL=@"https://fixture.googlevideo.com/video?a=1%2B2&b=3";
        NSString *audioURL=@"https://fixture.googlevideo.com/audio";
        NSDictionary *sources=BTMediaPlan(@{@"formats":@[
            NSNull.null,
            @{@"url":@"https://example.org/track",@"format_id":@"140",@"protocol":@"https"},
            @{@"url":audioURL,@"format_id":@"140",@"protocol":@"https",@"vcodec":@"none",@"acodec":@"mp4a",
              @"language":@"en",@"language_preference":@10,@"http_headers":NSNull.null},
            @{@"url":videoURL,@"protocol":@"https",@"height":@2160,@"vcodec":@"vp9",@"acodec":@"none",
              @"http_headers":@{@"User-Agent":@"test client",@"Cookie":@"private fixture"}},
            @{@"manifest_url":@"https://fixture.googlevideo.com/master",@"height":@1080,@"vcodec":@"avc1",@"acodec":@"mp4a"}
        ]},YES);
        assert([sources[@"streams"] count]==1 && [sources[@"levels"] count]==1);
        NSDictionary *resolution=BTValues(bt_quality,@{@"levels":sources[@"levels"][0],@"limit":@2160},NO);
        BTQuality *qualityMenu=[[BTQuality alloc] initWithFrame:NSZeroRect pullsDown:NO];
        BTBindOptions(qualityMenu,resolution[@"menu"],resolution[@"levels"]);
        assert(qualityMenu.selectedItem.tag==2160);
        assert([qualityMenu.selectedItem.representedObject[@"height"] integerValue]==2160);
        [qualityMenu selectItemWithTag:0];
        assert([qualityMenu.selectedItem.representedObject[@"bufferSeconds"] doubleValue]==6.0);
        assert([qualityMenu.selectedItem.representedObject[@"width"] integerValue]==0);
        NSDictionary *track=sources[@"tracks"][@"2160"];
        assert([track[@"video"] isEqual:videoURL] && [track[@"audio"] isEqual:audioURL]);
        assert([track[@"ua"] isEqual:@"test client"] && [sources[@"original"] isEqual:@"en"]);
        NSDictionary *decoder=BTValues(bt_direct,@{@"tracks":sources[@"tracks"],@"height":@2160,@"languages":sources[@"languages"],
            @"dubs":sources[@"dubs"],@"state":@{},@"original":@"en",@"position":@3.25},YES);
        assert([decoder[@"audio"] isEqual:audioURL] && [decoder[@"video"] isEqual:videoURL]);
        assert(([decoder[@"options"] containsObject:@[@"hwdec",@"videotoolbox-copy"]]));
        assert(([decoder[@"options"] containsObject:@[@"user-agent",@"test client"]]));
        assert(![decoder.description containsString:@"private fixture"]);
        assert(([decoder[@"options"] containsObject:@[@"start",@"3.250"]]));
        assert(([decoder[@"options"] containsObject:@[@"mute",@"yes"]]));
        NSDictionary *sheet=BTValues(bt_captions,@{@"events":@[
            @{@"tStartMs":@1200,@"segs":@[@{@"utf8":@"second"}]},
            @{@"tStartMs":@0,@"dDurationMs":@800,@"segs":@[@{@"utf8":@"first"}]}
        ]},NO);
        assert(([sheet[@"lines"] isEqual:@[@"first",@"second"]]));
        assert(([sheet[@"times"] isEqual:@[@0,@0.8,@1.2,@4.2]]));
        NSDictionary *fetch=BTValues(bt_track_step,@{@"event":@"restore",@"key":@"en",@"available":@YES},NO);
        assert([fetch[@"action"] isEqual:@"fetch"]);
        NSDictionary *install=BTValues(bt_track_step,@{@"state":fetch[@"state"],@"event":@"response",
            @"count":@2,@"token":fetch[@"state"][@"generation"]},NO);
        assert([install[@"action"] isEqual:@"install"]);
        NSDictionary *initial=BTValues(bt_inspector,@{@"event":@"open",@"id":key,
            @"metadata":@{@"channel":NSNull.null,@"uploader":@" News ",@"title":@" Title "}},NO);
        NSDictionary *about=initial[@"views"][0];
        assert([about[@"channel"] isEqual:@"News"] && [about[@"lines"][0][@"text"] isEqual:@"Title"]);
        NSDictionary *start=BTValues(bt_inspector,@{@"event":@"comments",@"state":initial[@"state"]},NO);
        assert([start[@"commands"] containsObject:@"fetch"] && [start[@"requests"] count]==1);
        NSArray *commentRows=@[@{@"author":NSNull.null,@"text":@"  Sample ",@"is_pinned":@YES,
                                  @"author_is_uploader":@1,@"like_count":@3}];
        NSMutableDictionary *deliveryFacts=[@{@"event":@"delivery",@"state":start[@"state"],@"token":@1} mutableCopy];
        [deliveryFacts addEntriesFromDictionary:BTCommentDelivery(commentRows,1)];
        assert([BTValues(bt_inspector,deliveryFacts,NO)[@"views"][0][@"retry"] boolValue]);
        [deliveryFacts addEntriesFromDictionary:BTCommentDelivery(nil,0)];
        assert([BTValues(bt_inspector,deliveryFacts,NO)[@"views"][0][@"retry"] boolValue]);
        [deliveryFacts addEntriesFromDictionary:BTCommentDelivery(@[],0)];
        assert([BTValues(bt_inspector,deliveryFacts,NO)[@"state"][@"discussion"][@"loaded"] boolValue]);
        [deliveryFacts addEntriesFromDictionary:BTCommentDelivery(commentRows,0)];
        NSDictionary *complete=BTValues(bt_inspector,deliveryFacts,NO);
        assert([complete[@"commands"] containsObject:@"release"] && [complete[@"state"][@"discussion"][@"loaded"] boolValue]);
        NSDictionary *document=complete[@"views"][0];
        assert([document[@"lines"][1][@"text"] isEqual:@"YouTube user   ·   Creator   ·   Pinned"]);
        assert([document[@"lines"][2][@"text"] isEqual:@"Sample"]);
        assert([document[@"lines"][3][@"text"] isEqual:@"3 likes"]);
        NSDictionary *creator=BTValues(bt_creator,@{@"video":key,@"visible":@YES},NO);
        assert([creator[@"action"] isEqual:@"resolve"]);
        NSDictionary *receiver=BTValues(bt_tuner,@{@"state":@{},@"event":@"install",@"feeds":@[@"Art",@"Space"]},NO);
        NSDictionary *step=BTValues(bt_tuner,@{@"state":receiver[@"state"],@"event":@"step",@"delta":@(-1)},NO);
        assert([step[@"state"][@"topic"] integerValue]==1 && [step[@"plan"][@"resetPlayer"] boolValue]);
        NSDictionary *ended=BTValues(bt_tuner,@{@"state":step[@"state"],@"event":@"ended",@"currentItem":@YES,@"count":@2},NO);
        assert([ended[@"state"][@"slot"] integerValue]==1);
        assert([ended[@"playback"][@"slot"] integerValue]==1);
        assert([ended[@"playback"][@"heading"] isEqual:@"ON AIR   /   Space"]);
        NSDictionary *received=BTValues(bt_tuner,@{@"event":@"received",@"state":step[@"state"],
            @"token":step[@"request"],@"current":step[@"request"]},NO);
        assert([received[@"commands"] isEqual:@[@"rotate"]]);
        NSDictionary *clip=@{@"id":@"00000000001"},*otherClip=@{@"id":@"00000000002"};
        NSArray *stationItems=@[clip,clip,@{@"id":@"00000000003",@"is_live":@YES},otherClip];
        NSMutableDictionary *delivery=[@{@"event":@"received",@"state":step[@"state"],@"items":stationItems,
            @"token":step[@"request"],@"current":step[@"request"]} mutableCopy];
        NSDictionary *ready=BTValues(bt_tuner,delivery,YES);
        assert(([ready[@"commands"] isEqual:@[@"bind",@"cache",@"play"]]));
        NSArray *deck=BTStationHandles(stationItems,ready[@"order"]);
        assert(deck.count==2 && [deck containsObject:clip] && [deck containsObject:otherClip]);
        assert(BTRotation(deck,clip[@"id"]).firstObject==otherClip);
        delivery[@"state"]=ready[@"state"];
        NSDictionary *duplicate=BTValues(bt_tuner,delivery,YES);
        assert(duplicate && ![duplicate[@"commands"] count] && ![duplicate[@"order"] count]);
        NSDictionary *loaded=BTValues(bt_tuner,@{@"event":@"resolved",@"state":step[@"state"],
            @"token":step[@"request"],@"current":step[@"request"],@"count":@2},NO);
        assert([loaded[@"playback"][@"slot"] integerValue]==0);
        NSDictionary *again=BTValues(bt_tuner,@{@"event":@"received",@"state":loaded[@"state"],
            @"token":step[@"request"],@"current":step[@"request"]},NO);
        assert(again && ![again[@"commands"] count]);
        NSDictionary *index=BTValues(bt_library,@{@"library":@"Saved",@"item":@{@"id":key},@"previous":@[@{@"id":key}]},YES);
        assert([index[@"contains"] boolValue] && [index[@"ids"][0] isEqual:key]);
        NSDictionary *dialog=BTValues(bt_account_flow,@{@"event":@"open",@"loaded":@YES,
            @"configured":@YES,@"valid":@YES},NO);
        assert([dialog[@"dialog"][0][@"actions"][0] isEqual:@"login"]);
        NSDictionary *login=BTValues(bt_account_flow,@{@"event":@"choose",@"state":dialog[@"state"],@"choice":@0},NO);
        NSDictionary *grant=BTValues(bt_account_flow,@{@"event":@"callback",@"state":login[@"state"],
            @"facts":@{@"received":@YES}},NO);
        assert([grant[@"action"] isEqual:@"exchange"] && ![grant[@"state"][@"youtube"] boolValue]);
        NSDictionary *loadingAudio=BTValues(bt_soundtrack,@{@"event":@"load"},NO);
        NSDictionary *loadedAudio=BTValues(bt_soundtrack,@{@"event":@"loaded",@"state":loadingAudio[@"state"],
            @"token":@1,@"tags":@[@"ar",@"en"],@"names":@[@"Arabic",@"English"]},NO);
        assert([loadedAudio[@"accepted"] boolValue] && [loadedAudio[@"select"] integerValue]==-1);
        NSDictionary *directAudio=BTValues(bt_soundtrack,@{@"event":@"direct",@"tags":@[@"en",@"fr"],@"original":@"en"},NO);
        NSDictionary *staged=BTValues(bt_soundtrack,@{@"event":@"stage",@"index":@1,@"state":directAudio[@"state"]},NO);
        NSMutableDictionary *change=[@{@"tracks":sources[@"tracks"],@"height":@2160,@"languages":@[@"en",@"fr"],
            @"state":staged[@"state"],@"dubs":sources[@"dubs"],@"original":@"en",@"position":@13} mutableCopy];
        assert(!BTValues(bt_direct,change,NO));
        change[@"dubs"]=@{@"fr":@{@"url":@"https://fixture.googlevideo.com/french"}};
        assert([BTValues(bt_direct,change,NO)[@"audio"] hasSuffix:@"/french"]);
        change[@"attached"]=@YES;
        change[@"playerMuted"]=@YES;
        NSDictionary *handoff=BTValues(bt_direct,change,NO);
        assert([handoff[@"muted"] boolValue]);
        assert(bt_decoder_slot(false,true,false,true)==1 && bt_decoder_slot(false,false,true,false)==0);
        assert(bt_decoder_slot(true,true,true,false)==3 && bt_decoder_slot(true,false,false,true)==0);
        assert(([handoff[@"options"] containsObject:@[@"mute",@"yes"]]));
        change[@"playerMuted"]=@NO;
        assert(![BTValues(bt_direct,change,YES)[@"muted"] boolValue]);
        change[@"attached"]=@NO;
        assert([BTValues(bt_direct,change,YES)[@"muted"] boolValue]);
        change[@"height"]=@1440;
        assert(!BTValues(bt_direct,change,NO));
        assert(bt_audio_checkmark(1,2,0)==1 && bt_audio_checkmark(-1,2,0)==-1);
        NSDictionary *policy=BTValues(bt_account_policy,@{},NO);
        assert([policy[@"login"][@"scope"] isEqual:@"openid email"]);
        assert([policy[@"connect"][@"scope"] hasSuffix:@"/youtube.readonly"]);
        NSDictionary *client=@{@"client_id":@"fixture.apps.googleusercontent.com",@"client_secret":@"fixture",@"extra":@"ignored"};
        assert(BTConfig(client,policy).count==2);
        assert(!BTConfig(@{@"client_id":@"fixture.apps.googleusercontent.com"},policy));
        NSDictionary *account=BTValues(bt_account_flow,@{@"event":@"open",@"loaded":@YES,@"valid":@YES,
            @"configured":@YES,@"signedIn":@YES,@"connected":@NO},NO);
        assert([account[@"dialog"][0][@"actions"][0] isEqual:@"connect"]);
        assert(!BTParseCallback(@"GET //example.org/?state=test&code=x HTTP/1.1\r\n\r\n",@"test"));
        assert(!BTParseCallback(@"GET /?state=test&code=x# HTTP/1.1\r\n\r\n",@"test"));
        assert(BTParseCallback(@"GET /?state=test&code=fixture HTTP/1.1\r\n\r\n",@"test"));
        assert(!BTParseCallback(@"GET /?state=test&%73tate=test&code=x HTTP/1.1\r\n\r\n",@"test"));
        assert(!BTParseCallback(@"GET /?state=other&code=x HTTP/1.1\r\n\r\n",@"test"));
        assert(!BTParseCallback(@"GET http://example.org/?state=test&code=x HTTP/1.1\r\n\r\n",@"test"));
        NSDictionary *identity=BTValues(bt_account_step,@{@"event":@"identity",@"verified":@YES,@"matches":@NO},NO);
        assert([identity[@"action"] isEqual:@"error"]);
        NSDictionary *callback=BTValues(bt_account_step,@{@"event":@"callback",@"received":@YES},NO);
        assert([callback[@"action"] isEqual:@"exchange"]);
        assert([BTFeeds(@[],@"",NO)[@"prompt"] boolValue]);
        assert(![BTFeeds(@[@"Art"],@"",NO)[@"prompt"] boolValue]);
        NSDictionary *guide=BTValues(bt_page_event,@{@"action":@"load",@"target":@5,@"current":@9,@"limit":@16,
            @"queries":@[@"Space"],@"search":@""},NO)[@"page"][0];
        assert([guide[@"progress"][@"token"] integerValue]==10);
        NSDictionary *batch=BTValues(bt_complete,@{@"progress":guide[@"progress"],@"index":@0,
            @"current":@10,@"token":@10,@"count":@1,@"channels":@[@"UCSMOQeBJ2RAnuFungnQOxLg"],@"shelves":@[@"Space"]},NO);
        assert([batch[@"accepted"] boolValue] && [batch[@"stations"] count]==1);
        NSDictionary *late=BTValues(bt_complete,@{@"progress":batch[@"progress"],@"index":@0,
            @"current":@11,@"token":@10},YES);
        assert(![late[@"accepted"] boolValue] && [late[@"progress"][@"pending"] count]==1);
        NSDictionary *request = creator[@"extract"];
        assert([request[@"args"] containsObject:@"--no-playlist"] && [request[@"seconds"] integerValue]==45);
        NSDictionary *view = start[@"views"][0];
        assert([view[@"channel"] isEqual:@"News"]);
        assert([view[@"announcement"] isEqual:@"Loading top comments…"]);
        NSDictionary *visit = @{@"tab":@3,@"terms":@"Space",@"token":@3,@"finished":@[@YES]};
        NSDictionary *transition=BTValues(bt_page_event,@{@"progress":visit,@"target":@4,
            @"current":@3,@"populated":@YES,@"offset":@121.5,@"action":@"load",@"capture":@YES},NO);
        NSDictionary *push=transition[@"snapshot"];
        assert([push[@"store"] integerValue] == 1);
        NSDictionary *restored=BTValues(bt_page_event,@{@"history":push[@"history"],@"progress":transition[@"page"][0][@"progress"],
            @"current":@4,@"target":@3,@"action":@"back",@"capture":@NO},NO);
        NSDictionary *pop=restored[@"snapshot"];
        NSDictionary *resume=restored[@"page"][0][@"progress"];
        assert([resume[@"token"] integerValue]==5 && [resume[@"terms"] isEqual:@"Space"]);
        assert([pop[@"restore"][0][@"page"][@"offset"] doubleValue]==121.5);
        assert([pop[@"history"][@"pages"] count] == 0 && [pop[@"restore"] count] == 1);
        NSDictionary *page = pop[@"restore"][0][@"page"];
        assert([page[@"search"] isEqual:@"Space"] && [page[@"plan"][@"save"] boolValue]);
        NSArray *library = BTValues(bt_library,@{
            @"library":@"BoxSets", @"item":@{@"channel_id":@"UCSMOQeBJ2RAnuFungnQOxLg"}, @"previous":@[]
        },NO);
        assert(library.count == 1 && [library.firstObject[@"channel_id"] isEqual:@"UCSMOQeBJ2RAnuFungnQOxLg"]);
        NSString *expectedWatch = [@"https://www.youtube.com/watch?v=" stringByAppendingString:key];
        assert([[start[@"requests"][0][@"args"] lastObject] isEqual:expectedWatch]);
        assert([BTResourceURL(key,BTWatchURL) isEqual:expectedWatch]);
        assert(!BTResourceURL(@"../invalid",BTThumbnailURL));
        assert([BTResourceURL(key,BTPreviewURL) hasSuffix:@"/hqdefault.jpg"]);
        NSDictionary *invalid=BTValues(bt_inspector,@{@"event":@"comments",@"state":@{@"id":@"--arbitrary-option"}},NO);
        assert([invalid[@"requests"] count]==1 && ![invalid[@"requests"][0][@"args"] count]);
        assert(BTInfoChannelID(@"UCSMOQeBJ2RAnuFungnQOxLg"));
        assert(!BTInfoChannelID(@"UCSMOQeBJ2RAnuFungnQOxL/"));
        assert(!BTInfoChannelID(@""));
        NSDictionary *metrics=BTInspectorOpen(@{@"id":key,@"channel_follower_count":@1,@"view_count":@2,
            @"like_count":@(-1),@"comment_count":@1},@[@"channel_follower_count",@"view_count",@"like_count",@"comment_count"]);
        NSDictionary *summary=metrics[@"views"][0];
        assert([summary[@"byline"] isEqual:@"1 subscriber"] && [summary[@"lines"] count]==2);
        assert([summary[@"lines"][0][@"text"] isEqual:@"2 views   ·   1 comment"]);
        double components[3];
        assert(bt_color([summary[@"lines"][0][@"color"] doubleValue],1,components,3)==1);
        assert(bt_color([summary[@"lines"][1][@"color"] doubleValue],1,components,3)==4);
        for(id amount in @[@1,@2,NSNull.null]){
            NSDictionary *open=BTInspectorOpen(@{@"id":key,@"like_count":amount},@[@"like_count"]);
            NSString *likes=open[@"state"][@"data"][@"counts"][1];
            if([amount isEqual:@1])assert([likes isEqual:@"1 like"]);
            else if([amount isEqual:@2])assert([likes isEqual:@"2 likes"]);
            else assert(likes && !likes.length);
        }
        NSString *suffix=[key stringByAppendingFormat:@"%Cextra",(unichar)0];
        NSData *malformed=[NSJSONSerialization dataWithJSONObject:@{@"id":suffix,@"comments":@[]} options:0 error:nil];
        assert(!BTParseComments(malformed,suffix));
        assert(!BTParseComments(nil,key));
        assert(!BTParseComments([@"{}" dataUsingEncoding:NSUTF8StringEncoding],key));
        NSMutableArray *items=[NSMutableArray array];
        NSDictionary *payload=@{@"id":key,@"comments":items};
        NSData *(^data)(void)=^NSData *{return [NSJSONSerialization dataWithJSONObject:payload options:0 error:NULL];};
        assert(BTParseComments(data(),key)!=nil && !BTParseComments(data(),key).count);
        [items addObjectsFromArray:@[NSNull.null,@{@"text":NSNull.null},@{@"text":@"  "},@{@"parent":@"123",@"text":@"reply"},@{@"text":@"One",@"parent":@"root"}]];
        assert(BTParseComments(data(),key).count==1);
        assert(!BTParseComments(data(),@"other"));
        for(int i=0;i<24;i++)[items addObject:@{@"text":@"Example"}];
        assert(BTParseComments(data(),key).count==20);
        if(getenv("BT_TEST_COMMENTS_STDIN")){
            NSData *raw=[NSFileHandle.fileHandleWithStandardInput readDataToEndOfFile];
            NSArray *parsed=BTParseComments(raw,key);
            assert(parsed.count>0 && parsed.count<=20);
            printf("Parsed %lu live top-level comments\n",(unsigned long)parsed.count);
        }
        puts("Video details tests passed");
    }
}
