#pragma once
#include <set>
#include <map>
#include <deque>
enum { KEY_UP=265,KEY_DOWN=264,KEY_LEFT=263,KEY_RIGHT=262,KEY_W=87,KEY_A=65,KEY_S=83,KEY_D=68,KEY_X=88,KEY_SPACE=32,KEY_C=67,KEY_ESCAPE=256,KEY_Z=90,KEY_KP_0=320,KEY_V=86,KEY_KP_1=321,KEY_Q=81,KEY_E=69,KEY_LEFT_SHIFT=340,KEY_ONE=49,KEY_RIGHT_SHIFT=344,KEY_THREE=51,KEY_ENTER=257,KEY_TAB=258,KEY_LEFT_CONTROL=341,KEY_RIGHT_CONTROL=345,KEY_I=73,KEY_J=74,KEY_K=75,KEY_L=76 };
enum { GAMEPAD_BUTTON_LEFT_FACE_UP=1,GAMEPAD_BUTTON_LEFT_FACE_RIGHT,GAMEPAD_BUTTON_LEFT_FACE_DOWN,GAMEPAD_BUTTON_LEFT_FACE_LEFT,GAMEPAD_BUTTON_RIGHT_FACE_UP,GAMEPAD_BUTTON_RIGHT_FACE_RIGHT,GAMEPAD_BUTTON_RIGHT_FACE_DOWN,GAMEPAD_BUTTON_RIGHT_FACE_LEFT,GAMEPAD_BUTTON_LEFT_TRIGGER_1,GAMEPAD_BUTTON_LEFT_TRIGGER_2,GAMEPAD_BUTTON_RIGHT_TRIGGER_1,GAMEPAD_BUTTON_RIGHT_TRIGGER_2,GAMEPAD_BUTTON_MIDDLE_LEFT,GAMEPAD_BUTTON_MIDDLE,GAMEPAD_BUTTON_MIDDLE_RIGHT,GAMEPAD_BUTTON_LEFT_THUMB,GAMEPAD_BUTTON_RIGHT_THUMB };
enum { GAMEPAD_AXIS_LEFT_X,GAMEPAD_AXIS_LEFT_Y,GAMEPAD_AXIS_RIGHT_X,GAMEPAD_AXIS_RIGHT_Y };
inline std::set<int> keys; inline std::deque<int> queue; inline std::set<int> pads; inline std::set<std::pair<int,int>> buttons; inline std::map<std::pair<int,int>,float> axes;
inline bool IsKeyDown(int k){return keys.count(k)!=0;}
inline int GetKeyPressed(){if(queue.empty())return 0;int k=queue.front();queue.pop_front();return k;}
inline bool IsGamepadAvailable(int i){return pads.count(i)!=0;}
inline const char* GetGamepadName(int){return "stub";}
inline bool IsGamepadButtonDown(int i,int b){return buttons.count({i,b})!=0;}
inline float GetGamepadAxisMovement(int i,int a){return axes[{i,a}];}
