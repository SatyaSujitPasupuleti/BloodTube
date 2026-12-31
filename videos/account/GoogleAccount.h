#pragma once
// Desktop OAuth client. The only object sent to the video browser is a public
// channel ID. Browser cookies and Google tokens never reach an external player.
#import <Cocoa/Cocoa.h>
#import <Security/Security.h>
#import <CommonCrypto/CommonDigest.h>
#import <netinet/in.h>
#import <poll.h>
#import <unistd.h>
#import <sys/socket.h>

static NSString *BTString(id value) { return [value isKindOfClass:NSString.class] ? value : @""; }
static NSDictionary *BTDict(id value) { return [value isKindOfClass:NSDictionary.class] ? value : @{}; }
static NSDictionary *BTJSON(NSData *data) {
    return data.length ? BTDict([NSJSONSerialization JSONObjectWithData:data options:0 error:nil]) : @{};
}
static NSDictionary *BTBoundFields(NSArray *bindings, NSDictionary *sources) {
    NSMutableDictionary *fields=[NSMutableDictionary dictionary];
    for(NSDictionary *field in bindings){
        NSString *value=BTString(sources[field[@"source"]][field[@"key"]]);
        if(!value.length)return nil;
        fields[field[@"name"]]=value;
    }
    return fields;
}
static NSString *BTQuery(NSDictionary *fields) {
    NSCharacterSet *allowed=[NSCharacterSet characterSetWithCharactersInString:@"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._~"];
    NSMutableArray *pairs=[NSMutableArray array];
    for(NSString *key in fields)
        [pairs addObject:[NSString stringWithFormat:@"%@=%@",key,[fields[key] stringByAddingPercentEncodingWithAllowedCharacters:allowed]]];
    return [pairs componentsJoinedByString:@"&"];
}
static NSString *BTBase64URL(NSData *data) {
    NSString *s=[data base64EncodedStringWithOptions:0];
    return [[[s stringByReplacingOccurrencesOfString:@"+" withString:@"-"] stringByReplacingOccurrencesOfString:@"/" withString:@"_"] stringByReplacingOccurrencesOfString:@"=" withString:@""];
}
static NSString *BTRandom(void) {
    unsigned char b[32];
    if(SecRandomCopyBytes(kSecRandomDefault,sizeof b,b)!=errSecSuccess)return nil;
    return BTBase64URL([NSData dataWithBytes:b length:sizeof b]);
}
static NSString *BTChallenge(NSString *verifier) {
    unsigned char digest[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256(verifier.UTF8String,(CC_LONG)verifier.length,digest);
    return BTBase64URL([NSData dataWithBytes:digest length:sizeof digest]);
}
static NSDictionary *BTKey(void) {
    return @{(__bridge id)kSecClass:(__bridge id)kSecClassGenericPassword,
             (__bridge id)kSecAttrService:@"local.bloodtube.videos.classic.Google",
             (__bridge id)kSecAttrAccount:@"desktop"};
}
static NSDictionary *BTLoad(void) {
    NSMutableDictionary *query=[BTKey() mutableCopy];
    query[(__bridge id)kSecReturnData]=@YES;
    CFTypeRef out=NULL;
    OSStatus status=SecItemCopyMatching((__bridge CFDictionaryRef)query,&out);
    if(status==errSecItemNotFound)return @{};
    if(status!=errSecSuccess)return nil;
    NSDictionary *data=BTJSON(CFBridgingRelease(out));
    return data.count?data:nil;
}
static BOOL BTStore(NSDictionary *data) {
    NSDictionary *key=BTKey();
    if(!data.count) {
        OSStatus status=SecItemDelete((__bridge CFDictionaryRef)key);
        return status==errSecSuccess || status==errSecItemNotFound;
    }
    NSDictionary *fields=@{(__bridge id)kSecValueData:[NSJSONSerialization dataWithJSONObject:data options:0 error:nil]};
    NSMutableDictionary *add=[key mutableCopy]; [add addEntriesFromDictionary:fields];
    OSStatus result=SecItemAdd((__bridge CFDictionaryRef)add,NULL);
    if(result==errSecDuplicateItem)
        result=SecItemUpdate((__bridge CFDictionaryRef)key,(__bridge CFDictionaryRef)fields);
    return result==errSecSuccess;
}
static NSDictionary *BTConfig(NSDictionary *data,NSDictionary *policy) {
    NSString *cid=BTString(data[@"client_id"]),*secret=BTString(data[@"client_secret"]);
    NSDictionary *plan=BTValues(bt_account_step,@{@"event":@"client",
        @"clientSuffixMatches":@([cid hasSuffix:policy[@"clientSuffix"]]),@"hasSecret":secret.length ? @YES : @NO},NO);
    if(![plan[@"action"] isEqual:@"accept"])return nil;
    return @{@"client_id":cid,@"client_secret":secret};
}

// Only the browser redirect is HTTP. Bind one ephemeral port on IPv4 loopback.
// Ignore unrelated requests and malformed or duplicate query parameters.
static int BTListen(NSString **redirect) {
    int fd=socket(AF_INET,SOCK_STREAM,0);
    if(fd<0)return -1;
    struct sockaddr_in addr={.sin_len=sizeof(addr),.sin_family=AF_INET,.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
    socklen_t n=sizeof addr;
    if(bind(fd,(struct sockaddr *)&addr,n) || listen(fd,4) || getsockname(fd,(struct sockaddr *)&addr,&n)){
        close(fd);return -1;
    }
    *redirect=[NSString stringWithFormat:@"http://127.0.0.1:%d/",ntohs(addr.sin_port)];
    return fd;
}
static NSDictionary *BTParseCallback(NSString *request,NSString *state) {
    NSArray *line=[[[request componentsSeparatedByString:@"\r\n"] firstObject] componentsSeparatedByString:@" "];
    if(line.count!=3)return nil;
    NSURLComponents *parts=[NSURLComponents componentsWithString:line[1]];
    if(!parts)return nil;
    NSMutableDictionary *fields=[NSMutableDictionary dictionary];
    for(NSURLQueryItem *q in parts.queryItems)fields[q.name]=q.value ?: @"";
    NSDictionary *decision=BTValues(bt_account_step,@{@"event":@"redirect",@"method":line[0],
        @"hasScheme":@((BOOL)(parts.scheme!=nil)),@"hasHost":@((BOOL)(parts.host!=nil)),@"hasFragment":@((BOOL)(parts.fragment!=nil)),
        @"path":parts.percentEncodedPath ?: @"",@"names":[parts.queryItems valueForKey:@"name"] ?: @[],
        @"matches":@([fields[@"state"] isEqual:state]),@"hasCode":BTString(fields[@"code"]).length ? @YES : @NO},NO);
    if(![decision[@"action"] isEqual:@"accept"])return nil;
    return fields;
}
static NSDictionary *BTWaitForBrowser(int fd,NSString *state,NSProgress *cancel,NSDictionary *policy) {
    NSTimeInterval end=NSProcessInfo.processInfo.systemUptime+[policy[@"browserSeconds"] doubleValue];
    while(!cancel.cancelled && NSProcessInfo.processInfo.systemUptime<end){
        struct pollfd p={.fd=fd,.events=POLLIN};
        int ready=poll(&p,1,250);
        if(ready<0 && errno!=EINTR)break;
        if(ready<=0)continue;
        int c=accept(fd,NULL,NULL);
        if(c<0)continue;
        int yes=1; setsockopt(c,SOL_SOCKET,SO_NOSIGPIPE,&yes,sizeof yes);
        NSMutableData *buffer=[NSMutableData data];
        NSTimeInterval deadline=NSProcessInfo.processInfo.systemUptime+[policy[@"callbackSeconds"] doubleValue];
        NSDictionary *fields=nil;
        while(buffer.length<[policy[@"callbackBytes"] unsignedIntegerValue] && !cancel.cancelled && NSProcessInfo.processInfo.systemUptime<deadline){
            struct pollfd client={.fd=c,.events=POLLIN};
            int r=poll(&client,1,250);
            if(r==0)continue;
            char bytes[2048];
            ssize_t n=r<0?-1:recv(c,bytes,MIN(sizeof bytes,[policy[@"callbackBytes"] unsignedIntegerValue]-buffer.length),0);
            if(n<=0)break;
            [buffer appendBytes:bytes length:n];
            NSString *request=[[NSString alloc] initWithData:buffer encoding:NSASCIIStringEncoding];
            if([request containsString:@"\r\n\r\n"]){fields=BTParseCallback(request,state);break;}
        }
        NSString *response=policy[fields ? @"accepted" : @"rejected"];
        send(c,response.UTF8String,[response lengthOfBytesUsingEncoding:NSUTF8StringEncoding],0);close(c);
        if(fields)return fields;
    }
    return nil;
}

@interface BTGoogle : NSObject <NSURLSessionTaskDelegate>
@property(nonatomic,weak) NSWindow *window;
@property(nonatomic,strong) NSURLSession *session;
@property(nonatomic,strong) NSProgress *cancel;
@property(nonatomic,strong) NSAlert *progress;
@property(nonatomic,strong) NSDictionary *account,*policy,*client,*flow;
@property(nonatomic,copy) NSString *access;
@end
static BTGoogle *BTActive;

@implementation BTGoogle
- (void)finish {
    [self.cancel cancel];
    [self.session invalidateAndCancel];self.session=nil;self.access=nil;
    if(self.progress.window.sheetParent)[self.window endSheet:self.progress.window];
    if(BTActive==self)BTActive=nil;
}
- (NSAlert *)sheet:(NSDictionary *)plan {
    NSAlert *a=[NSAlert new];
    a.messageText=[plan[@"useEmail"] boolValue]?self.account[@"email"]:plan[@"title"];
    a.informativeText=plan[@"body"];
    for(NSString *title in plan[@"buttons"])[a addButtonWithTitle:title];
    return a;
}
- (void)alert:(NSDictionary *)plan reply:(NSString *)reply picker:(NSPopUpButton *)picker {
    if(!self.window || !plan){[self finish];return;}
    NSAlert *a=[self sheet:plan];a.accessoryView=picker;
    NSNumber *presentation=self.flow[@"presentation"];
    [a beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r){
        [self advance:@{@"event":reply,@"replyTo":presentation,@"choice":@(r-NSAlertFirstButtonReturn),@"row":@(picker.indexOfSelectedItem)}
                local:plan];
    }];
}
- (void)advance:(NSDictionary *)facts { [self advance:facts local:nil]; }
// Local values are bound to a single callback and never serialized into Blood.
- (void)advance:(NSDictionary *)facts local:(NSDictionary *)local {
    if(self!=BTActive)return;
    NSMutableDictionary *input=[facts mutableCopy];input[@"state"]=self.flow ?: @{};
    input[@"hasClient"]=@((BOOL)(self.client!=nil));
    NSDictionary *plan=BTValues(bt_account_flow,input,NO);
    if(!plan){[self finish];return;}
    self.flow=plan[@"state"];
    NSDictionary *request=[plan[@"request"] firstObject];
    for(NSString *op in plan[@"commands"]){
        if([op isEqual:@"error"] || [op isEqual:@"menu"]){
            NSDictionary *dialog=[plan[[op isEqual:@"menu"] ? @"dialog" : @"error"] firstObject];
            [self alert:dialog reply:plan[@"reply"] picker:nil];
        }else if([op isEqual:@"picker"])[self subscriptions:local reply:plan[@"reply"]];
        else if([op isEqual:@"browse"]){
            NSDictionary *channel=local[@"channels"][[plan[@"row"] unsignedIntegerValue]];
            [NSNotificationCenter.defaultCenter postNotificationName:@"BTBrowseChannel" object:channel[@"id"] userInfo:@{@"title":channel[@"title"]}];
        }else if([op isEqual:@"reload"])[self menu];
        else if([op isEqual:@"import"])[self importClient];
        else if([op isEqual:@"console"])[NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:self.policy[@"console"]]];
        else if([op isEqual:@"authorize"])[self authorize:plan[@"action"] progress:[plan[@"progress"] firstObject]];
        else if([op isEqual:@"access"])self.access=local[@"access"];
        else if([op isEqual:request[@"command"]]){
            NSDictionary *sources=@{@"client":self.client ?: @{},@"stored":self.account ?: @{},@"local":local ?: @{},@"request":request};
            NSDictionary *form=BTBoundFields(request[@"form"],sources);
            if(!form){[self advance:@{@"event":@"missingField"}];return;}
            [self sendPlan:plan fields:form page:local[request[@"pageSource"]] refresh:sources[request[@"refreshSource"]][@"refresh"]];
        }
        else if([op isEqual:@"readTokens"])[self tokens:BTJSON(local[@"data"])];
        else if([op isEqual:@"readProfile"])[self profile:BTJSON(local[@"data"]) refresh:local[@"refresh"]];
        else if([op isEqual:@"readChannels"]){
            NSDictionary *page=BTModel(bt_subscriptions,local[@"data"],YES);
            [self advance:@{@"event":@"channels",@"count":@([page[@"channels"] count]),@"more":@((BOOL)([page[@"more"] length]>0))} local:page];
        }else if([op isEqual:@"forget"])[self store:nil];
        else if([op isEqual:@"logout"])[self store:self.client];
        else if([op isEqual:@"store"])[self store:local];
        else if([op isEqual:@"finish"])[self finish];
        else NSAssert(NO,@"Unsupported account command %@",op);
    }
}
- (void)URLSession:(NSURLSession *)session task:(NSURLSessionTask *)task willPerformHTTPRedirection:(NSHTTPURLResponse *)response newRequest:(NSURLRequest *)request completionHandler:(void (^)(NSURLRequest *))handler {
    handler(nil);
}
- (void)sendPlan:(NSDictionary *)plan fields:(NSDictionary *)fields page:(NSString *)page refresh:(NSString *)refresh {
    NSDictionary *request=[plan[@"request"] firstObject];
    NSString *url=request[@"endpoint"];
    NSMutableDictionary *query=[[request[@"query"] firstObject] mutableCopy];
    if(query){
        if([request[@"pageKey"] length])query[request[@"pageKey"]]=page;
        url=[url stringByAppendingString:BTQuery(query)];
    }
    if(!self.session){
        NSURLSessionConfiguration *config=NSURLSessionConfiguration.ephemeralSessionConfiguration;
        config.HTTPCookieStorage=nil; config.URLCache=nil; config.timeoutIntervalForRequest=[self.policy[@"requestSeconds"] doubleValue];
        self.session=[NSURLSession sessionWithConfiguration:config delegate:self delegateQueue:NSOperationQueue.mainQueue];
    }
    NSMutableURLRequest *req=[NSMutableURLRequest requestWithURL:[NSURL URLWithString:url]];
    req.HTTPMethod=request[@"method"];
    if([request[@"grant"] length]){
        req.HTTPBody=[BTQuery(fields) dataUsingEncoding:NSUTF8StringEncoding];
        [req setValue:request[@"contentType"] forHTTPHeaderField:@"Content-Type"];
    }else [req setValue:[request[@"authorization"] stringByAppendingString:self.access] forHTTPHeaderField:@"Authorization"];
    NSDictionary *sent=plan[@"state"];
    [[self.session dataTaskWithRequest:req completionHandler:^(NSData *data,NSURLResponse *response,NSError *error){
        NSInteger status=error?0:[(NSHTTPURLResponse *)response statusCode];
        [self advance:@{@"event":@"response",@"requestPhase":sent[@"phase"],
            @"serial":sent[@"serial"],@"facts":@{@"status":@(status)}}
                local:@{@"data":data ?: NSData.data,@"refresh":refresh ?: @""}];
    }] resume];
}
- (void)subscriptions:(NSDictionary *)plan reply:(NSString *)reply {
    NSPopUpButton *picker=[[NSPopUpButton alloc] initWithFrame:BTBounds(plan[@"frame"]) pullsDown:NO];
    for(NSDictionary *channel in plan[@"channels"])
        [picker.menu addItemWithTitle:channel[@"title"] action:nil keyEquivalent:@""];
    [picker selectItemAtIndex:[plan[@"selected"] integerValue]];
    [self alert:plan reply:reply picker:picker];
}
- (void)store:(NSDictionary *)record {
    BOOL saved=BTStore(record);
    if(saved)self.account=record;
    [self advance:@{@"event":@"stored",@"succeeded":@(saved)}];
}
- (void)tokens:(NSDictionary *)tokens {
    NSString *access=BTString(tokens[@"access_token"]),*refresh=BTString(tokens[@"refresh_token"]);
    [self advance:@{@"event":@"tokens",@"facts":@{
        @"access":access.length ? @YES : @NO,@"refresh":refresh.length ? @YES : @NO,
        @"storedRefresh":BTString(self.account[@"refresh"]).length ? @YES : @NO,
        @"explicitScope":tokens[@"scope"] ? @YES : @NO,@"scopes":BTString(tokens[@"scope"])}}
        local:@{@"access":access,@"refresh":refresh}];
}
- (void)profile:(NSDictionary *)profile refresh:(NSString *)refresh {
    NSString *email=BTString(profile[@"email"]),*sub=BTString(profile[@"sub"]);
    NSMutableDictionary *saved=[self.client mutableCopy];
    [saved addEntriesFromDictionary:@{@"refresh":refresh,@"email":email,@"sub":sub,@"youtube":self.flow[@"youtube"]}];
    [self advance:@{@"event":@"profile",@"changed":@((BOOL)![saved isEqual:self.account]),@"facts":@{
        @"email":email.length ? @YES : @NO,@"subject":sub.length ? @YES : @NO,
        @"verified":@([profile[@"email_verified"] isEqual:@YES]),
        @"storedSubject":self.account[@"sub"] ? @YES : @NO,@"matches":@([self.account[@"sub"] isEqual:sub])}} local:saved];
}
- (void)authorize:(NSString *)mode progress:(NSDictionary *)plan {
    NSString *redirect=nil,*state=BTRandom(),*verifier=BTRandom();
    int fd=BTListen(&redirect);
    if(fd<0 || !state || !verifier){if(fd>=0)close(fd);[self advance:@{@"event":@"listen"}];return;}
    NSMutableDictionary *params=[self.policy[mode] mutableCopy];
    NSDictionary *fields=BTBoundFields(self.policy[@"authorizeFields"],@{@"client":self.client ?: @{},
        @"local":@{@"redirect":redirect,@"state":state,@"challenge":BTChallenge(verifier)}});
    if(!fields){close(fd);[self advance:@{@"event":@"missingField"}];return;}
    [params addEntriesFromDictionary:fields];
    NSURL *url=[NSURL URLWithString:[self.policy[@"authorize"] stringByAppendingString:BTQuery(params)]];
    if(![NSWorkspace.sharedWorkspace openURL:url]){close(fd);[self advance:@{@"event":@"browser"}];return;}
    self.cancel=[NSProgress progressWithTotalUnitCount:1];
    if(!plan){close(fd);[self finish];return;}
    NSAlert *wait=[self sheet:plan];self.progress=wait;
    [wait beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r){
        if(r==NSAlertFirstButtonReturn)[self advance:@{@"event":@"cancel"}];
    }];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
        NSDictionary *result=BTWaitForBrowser(fd,state,self.cancel,self.policy);
        close(fd);
        dispatch_async(dispatch_get_main_queue(),^{
            if(self!=BTActive || self.cancel.cancelled)return;
            [self.window endSheet:wait.window returnCode:NSModalResponseStop];
            self.progress=nil;[NSApp activateIgnoringOtherApps:YES];
            BOOL received=result!=nil, denied=result[@"error"]!=nil;
            [self advance:@{@"event":@"callback",@"facts":@{@"received":@(received),@"denied":@(denied)}}
                    local:@{@"code":result[@"code"] ?: @"",@"redirect_uri":redirect,@"code_verifier":verifier}];
        });
    });
}
- (void)importClient {
    NSOpenPanel *panel=[NSOpenPanel openPanel];panel.title=self.policy[@"importTitle"];panel.prompt=self.policy[@"importPrompt"];
    [panel beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse response){
        if(response!=NSModalResponseOK){[self advance:@{@"event":@"cancel"}];return;}
        NSNumber *size=nil;[panel.URL getResourceValue:&size forKey:NSURLFileSizeKey error:nil];
        NSDictionary *config=size && size.unsignedIntegerValue<=[self.policy[@"maxBytes"] unsignedIntegerValue] ? BTConfig(BTDict(BTJSON([NSData dataWithContentsOfURL:panel.URL])[@"installed"]),self.policy) : nil;
        [self advance:@{@"event":@"imported",@"valid":config ? @YES : @NO} local:config];
    }];
}
- (void)menu {
    self.client=BTConfig(self.account,self.policy);
    [self advance:@{@"event":@"open",@"loaded":self.account ? @YES : @NO,
        @"configured":@((BOOL)(self.account.count>0)),@"valid":self.client ? @YES : @NO,
        @"signedIn":@((BOOL)(self.account[@"refresh"]!=nil)),@"connected":@([self.account[@"youtube"] boolValue])}];
}
@end

static void BTAccountMenu(NSWindow *window) {
    BTActive=[BTGoogle new];BTActive.window=window;
    BTActive.policy=BTValues(bt_account_policy,@{},NO);
    if(!BTActive.policy){[BTActive finish];return;}
    BTActive.account=BTLoad();[BTActive menu];
}
