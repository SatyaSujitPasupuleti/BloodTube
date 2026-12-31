#pragma once
// Fit once, at presentation time. Never bake a border into the video pixels.
static inline CGRect BTPanelFit(CGSize size, CGRect panel){
    double rect[4];
    bt_panel_fit(size.width,size.height,panel.origin.x,panel.origin.y,
                 panel.size.width,panel.size.height,rect,4);
    return BTFrame(rect,0);
}
static void BTCopyFrame(uint8_t *content,size_t stride,const uint8_t *input,size_t sourceStride,int w,int h){
    for(int y=0;y<h;y++)memcpy(content+y*stride,input+y*sourceStride,4*w);
}
static CGRect BTSourceFit(CGSize size, CGRect box, BOOL fresh, CGRect previous){
    double rect[4];
    return bt_source_fit(fresh,size.width,size.height,box.origin.x,box.origin.y,box.size.width,box.size.height,rect,4)
        ? BTFrame(rect,0) : previous;
}
