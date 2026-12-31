#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

int64_t bt_host_window(bool mounted, const uint8_t *facts, size_t length);

enum BTSampleAction { BTSampleIgnore, BTSamplePause, BTSampleResume };
int64_t bt_sample_play(bool current, bool playing);
bool bt_sample_resize(bool current, int64_t width, int64_t height);
double bt_sample_skip(bool current, double position, double offset, double duration);

enum BTCaptionClock { BTIdleClock, BTClearClock, BTNativeClock, BTDirectClock };
int64_t bt_caption_clock(const uint64_t *,size_t,bool,bool);
void bt_caption_detach(uint64_t *,size_t);
enum BTCaptionDelivery { BTNoCaptionChange, BTPanelCaption, BTRasterCaption, BTClearCaption };
enum BTCaptionField { BTTrackGeneration, BTCueIndex, BTCaptionTarget, BTRedrawCaption, BTCaptionFields };
int64_t bt_caption_frame(const double *,size_t,double,uint64_t,bool,bool,bool,uint64_t *,size_t);
bool bt_caption_raster(int64_t,int64_t,int64_t,int64_t,int64_t *,size_t);
void bt_caption_layout(bool,double,double,double,double,double,double *,size_t);
uint64_t bt_host_method(const uint8_t *,size_t,uint8_t *,size_t);
uint64_t bt_selector(const uint8_t *,size_t,uint8_t *,size_t);
bool bt_can_play(int64_t mask, bool active, bool visible, bool minimized, bool pip, bool background);

enum BTDisplayEvent { BTOverlayTick, BTOverlayActivity, BTCinemaDismiss, BTCinemaPresent, BTCinemaEntered };
enum BTDisplayField { BTCinemaMode, BTFaded, BTLastInput, BTCloseDetails, BTClearFocus, BTLayout, BTBareSurface,
    BTChangeChrome, BTHideChrome, BTHideShades, BTFadeDuration, BTFadeAlpha, BTTrackMouse, BTDisplayFields };
void bt_display(int64_t, bool, bool, double, double, bool, bool, bool, bool, bool, bool, bool, bool, bool, double *, size_t);
void bt_pointer(bool, bool, bool, bool, bool, bool, bool, bool, int64_t, bool, bool, uint8_t *, size_t);
enum BTWindowAction { BTPass, BTConsume, BTGuideOpen, BTGuideMove, BTTuneChannel, BTExpand, BTToggle };
enum BTWindowGesture { BTKeyInput, BTCellInput, BTPageInput, BTStepInput };
enum BTInputField { BTInputReveal, BTInputBlur, BTInputRow, BTInputColumn, BTInputFields };
enum BTGuideField { BTGuideRow, BTGuideColumn, BTGuideCapacity, BTGuideFields };
int64_t bt_window_input(int64_t, int64_t, int64_t, int64_t *, size_t, int64_t,
                        bool, bool, bool, bool, bool, bool, bool, bool, bool, bool,
                        const int64_t *, size_t, int64_t *, size_t);
bool bt_panel_adjust(bool, double, double, double, double, double, double, double, double, double, double, double, double *, size_t);

enum BTDecoderClock { BTClockRunning = 1, BTClockAlign = 2 };
double bt_frame_retry(double elapsed, bool display, bool picture, bool closed);
enum BTFrameStorage { BTRejectFrame, BTReuseFramePool, BTReplaceFramePool };
int64_t bt_frame_storage(bool,int64_t,int64_t,int64_t,int64_t);
bool bt_frame_burst(double);
uint64_t bt_player_chrome(double, double, bool, bool, double *, size_t);
uint64_t bt_decoder_slot(bool, bool, bool, bool);
int64_t bt_decoder_clock(bool, bool, bool, double);
enum BTPlayerPhase { BTLoadingPhase, BTDirectPhase, BTPlayingPhase, BTPausedPhase, BTExhaustedPhase,
    BTInterruptedPhase, BTMissingPhase, BTUnsupportedPhase, BTTimeoutPhase, BTErrorPhase };
enum BTStatusField { BTStatusLoading, BTStatusHeight, BTStatusFields };
uint64_t bt_player_status(int64_t,int64_t,int64_t *,size_t,uint8_t *,size_t);
enum BTEngineEvent { BTBegin, BTPulse, BTInitialQuality, BTChangeQuality, BTDirectFailed, BTInitialFailed, BTDirectOpened, BTChangeAudio, BTResetEngine };
enum BTEngineCommand {
    BTPauseEngine, BTSync, BTShowResolution, BTRecord, BTLoadSource, BTExhausted, BTAdvance, BTSkip, BTInterrupt,
    BTOpenDirect, BTAttach, BTPlayEngine, BTShowPaused, BTReplaceItem, BTConfigureItem, BTSelectAuto, BTCloseDirect, BTSeek,
    BTChooseAdaptiveAudio, BTRejectAudio, BTCommitAudio, BTResumeDirect, BTOpenPaused, BTStageAudio,
    BTRestorePosition, BTApplyRate, BTDiscoverAudio, BTTuned, BTFitInline, BTDetach, BTShowExhausted, BTBeep, BTReleaseSources
};
enum BTEngineField { BTSourceIndex, BTStarted, BTStartTime, BTSwitchOffset, BTSwitchPaused, BTOpenIntent, BTSaveQuality, BTRestoreRate, BTEngineFields };
uint64_t bt_engine(int64_t, bool, bool, bool, bool, bool, bool, bool, double, double, int64_t, int64_t,
                   bool, bool, int64_t, double *, size_t, uint8_t *, size_t);
enum BTBrowserContent { BTWaitForLayout, BTShelves, BTGuidePage, BTReceiverPage };
int64_t bt_browser_view(int64_t, double, uint64_t, int64_t *, size_t);
enum BTPlacement { BTWindowStyle, BTMediaSlot, BTInspectorSlot, BTDetailsTitle, BTVisibilitySlot, BTRedrawBrowser, BTPlacementCount };
bool bt_window_layout(double w, double h, uint64_t tabs, bool live, bool cinema, bool author, bool inspector, bool browsing,
                      double *frames, size_t length, double *controls, size_t count, uint64_t *placement, size_t fields);
void bt_guide_reset(int64_t *, size_t);
typedef uint64_t BTTransform(const uint8_t *, size_t, bool, uint8_t *, size_t);
int64_t bt_audio_checkmark(int64_t, int64_t, int64_t);
extern BTTransform bt_quality, bt_soundtrack, bt_media, bt_direct, bt_creator, bt_inspector;
extern BTTransform bt_caption_tracks, bt_browser_action, bt_library;
extern BTTransform bt_home, bt_rotation, bt_tuner, bt_complete;
extern BTTransform bt_bind_media, bt_open_video, bt_subscriptions, bt_account_policy, bt_account_flow, bt_account_step, bt_programs;
uint64_t bt_results(const uint8_t *,size_t,const uint8_t *,size_t,bool,bool,uint8_t *,size_t);
extern BTTransform bt_page_event, bt_shelves, bt_feeds, bt_finish_feeds;
extern BTTransform bt_listings, bt_captions, bt_track_step;
int64_t bt_color(double, double, double *, size_t);
uint64_t bt_chrome(double, double, uint64_t, double *, size_t);
uint64_t bt_button(double,double,int64_t,int64_t,bool,bool,bool,bool,bool,bool,bool,bool,bool,bool,double,double,double *,size_t);
uint64_t bt_source_fields(uint8_t *,size_t);
bool bt_playback_address(const uint8_t *,size_t,const uint8_t *,size_t,bool,bool);
bool bt_channel_id(const uint8_t *, size_t);
uint64_t bt_duration(int64_t, const uint8_t *, size_t, uint8_t *, size_t);
uint64_t bt_comments(const uint8_t *, size_t, const uint8_t *, size_t, uint8_t *, size_t);
extern BTTransform bt_window_event, bt_transport;
uint64_t bt_transport_index(bool, bool);
int64_t bt_expand_action(bool, bool, bool);
uint64_t bt_dial(uint64_t, uint64_t, uint8_t *, size_t);
uint64_t bt_receiver(double, double, int64_t, double, double *, size_t);
uint64_t bt_receiver_key(double, double, int64_t, bool, bool, double, double *, size_t);
void bt_guide_surface(double, double, int64_t *, size_t, double *, size_t, double *, size_t);
void bt_tile_frames(double, double, uint64_t, bool, double *, size_t);
bool bt_inline_fit(bool, bool, double, double, double, double, double, double, double *, size_t);
bool bt_source_fit(bool,double,double,double,double,double,double,double *,size_t);
void bt_panel_fit(double, double, double, double, double, double, double *, size_t);
void bt_mini_origin(double,double,double,double,double,double,bool,double,double,double *,size_t);
bool bt_mini_size(double, double, double, double, double, double, bool, double, double, double *, size_t);
void bt_inspector_frames(double, double, double *, size_t);
enum BTRefreshField { BTRefreshPanel, BTRefreshMini, BTRefreshGuide, BTRefreshDeck, BTRefreshEngine, BTRefreshFields };
void bt_refresh(bool, bool, bool, bool, bool, bool, bool, uint8_t *, size_t);
enum BTDeckField { BTAuthorHidden, BTAuthorEnabled, BTPlaying, BTSeekable, BTMaximum, BTPosition,
                   BTControlsReady, BTUpdateTimeline, BTDetailFrame, BTDeckFields=BTDetailFrame+4 };
size_t bt_deck_view(bool, bool, bool, bool, double, double, bool, bool, bool, bool, bool, double, double,
                    double *, size_t, uint8_t *, size_t);
double bt_caption_inset(bool, bool, bool, bool);
uint64_t bt_row_chrome(double,double,bool,bool,uint64_t,const double *,size_t,double *,size_t);
uint64_t bt_seek_chrome(double,double,double,double,bool,bool,double,double,double,double *,size_t);
uint64_t bt_guide_well(double,double,double,double,double,double *,size_t);
uint64_t bt_board_paint(double,double,double,double *,size_t);
uint64_t bt_texture_batch(const double *,size_t,uint64_t,double *,size_t);
bool bt_listing_bounds(const double *,size_t,double,double,double *,size_t);
uint64_t bt_cell_paint(double,double,bool,bool,bool,bool,bool,bool,bool,uint64_t,double,double,double *,size_t);
enum BTArtworkAction { BTArtClear, BTArtDisplay, BTArtJoin, BTArtFetch };
enum BTArtworkDelivery { BTArtIgnore, BTArtRelease, BTArtPublish };
int64_t bt_artwork_request(bool,bool,bool,bool);
int64_t bt_artwork_delivery(bool,bool);
enum BTResource { BTWatchURL, BTUploadsURL, BTThumbnailURL, BTPreviewURL };
uint64_t bt_resource(const uint8_t *,size_t,int64_t,uint8_t *,size_t);
enum BTMotion { BTSignalLights, BTAfterglow, BTPressDepth };
bool bt_motion(int64_t, double, bool, double *, size_t);
