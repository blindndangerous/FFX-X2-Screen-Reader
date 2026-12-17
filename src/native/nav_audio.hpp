#pragma once
#include "navigation.hpp"
#include "speech_capture.hpp"
#include <atomic>
namespace ffx {
enum class Setting : unsigned;
namespace nav {struct Scene;}
struct ButterflyCue;
inline std::atomic<unsigned> navAudioContextRevision{1};
inline unsigned navAudioContextSerial() noexcept {return navAudioContextRevision.load(std::memory_order_acquire);}
// Native gate/resource events retire synthetic movement immediately. A copied
// scene carries this serial through route computation and native dispatch; an
// old route cannot become current again when a gate closes and reopens.
inline std::atomic<unsigned> navCollisionRevision{1};
inline unsigned navCollisionSerial() noexcept {return navCollisionRevision.load(std::memory_order_acquire);}
// Native route failures and their later worker retirement share one announcement.
inline std::atomic<bool> navRouteStopReported{false};
inline bool claimNavRouteStopSpeech() noexcept {return !navRouteStopReported.exchange(true,std::memory_order_acq_rel);}
// Native publishes only the settled ordinary-interaction route token. The
// preparation owner checks it before emitting arrival speech and audio.
inline std::atomic<unsigned> navArrivalConfirmation{0};
// Native pedestal push sets this after it speaks a push direction and clears it
// when the push stops; while set, the push re-speaks its own direction on a
// camera cut and the general field camera cue stays quiet.
inline std::atomic<bool> pedestalPushOwnsCamera{false};
struct NavAudioState {unsigned contextSerial=navAudioContextSerial(); float pan=0,front=1,steps=0; unsigned walls=0; bool beacon=false,active=false; };
struct NavLeg { Point start,goal,final; NativeRouteTarget target; unsigned epoch=0; bool arrived=false;
    unsigned collisionSerial=navCollisionSerial();bool pendingCollision=false;unsigned arrivalSerial=0;
    Point arrivalInside;bool arrivalUnreachable=false;
    unsigned panelRevision=0,panelSample=0;ULONGLONG panelCapturedAt=0;double panelCorridor=0; };
bool navLeg(NavLeg&);
void publishNavAudio(const NavAudioState&);
void pauseNavAudio();
// Native owner grants ordinary field/minigame continuous audio only in its
// actual context. Previews and independent timing events keep their own gates.
// The mixer reads copied atomics, never native map/script pointers.
void setFieldAudioAllowed(bool);
void pauseNavRouteAudio();
void stopNavPreview();
void previewNavAudio(bool walls);
void startNavAudio();
void navAudioArrival();
void navAudioLightningWarning(unsigned epoch);
void navAudioCancelLightningWarning();
void navAudioOverdriveBeep(float frequency,unsigned epoch);
void navAudioTimingBeep(float frequency,unsigned epoch,Setting gate);
void navAudioCancelGagazetBeep();
void navAudioCancelOverdriveBeep();
void routeNavAudio(const std::vector<Point>&,const Entity&);
void routeNavAudio(const std::vector<Point>&,const Entity&,bool assisted);
void updateNavAudio(Point,bool moving);
void resetNavAudio();
void clearNavRoute();
void loseNavRoute(const wchar_t* reason);
void captureNavCamera();
// Preparation owner only: the target whose direction was just spoken, so a
// later field camera cut can say where it now is.
void noteNavCameraTarget(const Entity&);
void refreshNavCollision();
bool navRouteKnown();
void refreshSelectedBeacon();
void publishPositionalCue(float pan,float proximity,bool active,unsigned epoch);
void publishButterflyCue(const ButterflyCue&);
void updateNavTarget(const Entity&);
// Sole preparation owner supplies copied state; no Native getter is entered.
struct FieldCueSample {
    Point player,forward;
    unsigned epoch=0,context=0;
    int floor=-1;
    bool camera=false;
};
// The provider owns field sampling and assisted arrival. Both paths use the
// same worker for waypoints, bearings, remembered camera targets and sound.
bool fieldApproachReached(const Entity&);
void beginFieldCues(const FieldCueSample&,const speechq::Header&,const Entity&,Mesh&&,const std::vector<Point>&,bool assisted);
void followFieldCues(const FieldCueSample&,const speechq::Header&,Point position,Point center,bool assisted,bool confirmed);
void updateOwnedNavAudio(const nav::Scene&,const Mesh&,const std::vector<Entity>&,const speechq::Header&,const std::wstring& pedestal);
}
