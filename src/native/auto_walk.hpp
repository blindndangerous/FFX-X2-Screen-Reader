#pragma once
#include "navigation.hpp"
#include "controller_model.hpp"
namespace ffx {
bool autoWalkSteeringGoal(Point&);
struct NavLeg;
void startAutoWalk(const NavLeg& leg,bool announce);
void startAutoWalk();
void startAutoWalk(bool announce);
// hold=false starts or refuses within the call, for a caller that reports the
// outcome at once.
void startAutoWalk(bool announce,bool hold);
void stopAutoWalk();
// A pedestal contact or push takes over movement and owns its outcome.
// Crossings and replacement commands also provide their own feedback.
void handoffAutoWalk(const char* reason);
void cancelAutoWalkResume();
// Stops for a lost route. Unlike stopAutoWalk it is not a player command, so a
// pending battle resume survives; a walk it ends is never resumed.
void releaseAutoWalk();
// Backslash toggle: stops an active walk and says so. False when no walk is active.
bool toggleAutoWalkOff();
// True only while a battle-confirmed resume is pending, including field recovery.
bool autoWalkResumePending();
// Stops like stopAutoWalk but keeps a pending battle resume. For field resets only.
void suspendAutoWalk();
// Called once on the native thread when a walk stopped by a battle may resume.
// The handler re-requests a route to the copied destination; it returns false
// when no request could be queued.
using AutoWalkResume=bool(*)(const NativeRouteTarget&);
void setAutoWalkResume(AutoWalkResume);
// Native thread: a stalled walk is asking its handler for a fresh route.
bool autoWalkReroutePending();
bool autoWalkActive();
bool autoWalkEntrancePending(); // Native owner only, before the Bevelle approach starts.
void updateAutoWalk();
void autoWalkKeyboard(uint8_t* keys);
void autoWalkController(pad::State& state);
void autoWalkPlayerInput(unsigned vk);
// Each input path publishes Insert, Numpad Insert or Caps Lock state before
// reporting key presses. autoWalkKeyboard uses its own local physical scan.
void autoWalkReaderModifier(bool held);
// Low-level observation retains modifiers consumed before native input.
void autoWalkReaderHook(bool held);
bool autoWalkReaderChord(unsigned vk);
unsigned autoWalkInputRevision(); // Copied manual-input cancellation token for delayed routes.
void installAutoWalk();
using NavigationKeyboardAssist=void(*)(uint8_t*);
using NavigationControllerAssist=void(*)(pad::State&);
void setNavigationInputAssist(NavigationKeyboardAssist,NavigationControllerAssist);
}
