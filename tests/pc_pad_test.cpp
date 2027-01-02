// Teste da logica dos controles (src/host/pc_pad.cpp) com o raylib simulado em tests/stubs; nao prova hardware real.
#include "runtime/ps2_pad.h"
#include "ps2_host_backend.h"
#include "pc_pad.h"
#include <cstdio>
static uint8_t d[32];
static int pressed(int port=0){PSPadBackend().readState(port,0,d,32);return (uint16_t)~(d[2]|(d[3]<<8));}
static int failed=0;
#define CHECK(x) do{ if(!(x)){std::printf("FAIL %d: %s\n",__LINE__,#x);failed=1;} }while(0)
int main(){
 CHECK(pressed()==0 && d[4]==128 && d[7]==128);
 pads={0,1}; keys={KEY_W,KEY_SPACE,KEY_L};                 // teclado com controle ligado
 CHECK(pressed()==(0x0010|0x4000) && d[7]==1 && d[6]==128 && d[4]==255);
 keys.clear(); buttons={{1,GAMEPAD_BUTTON_MIDDLE_RIGHT}};  // so o segundo aparelho responde
 axes[{1,GAMEPAD_AXIS_LEFT_X}]=1.0f; axes[{0,GAMEPAD_AXIS_LEFT_X}]=0.1f;
 CHECK(pressed()==0x0008 && d[6]==255 && d[7]==128);
 CHECK(pressed(1)==0 && d[6]==128);                        // porta 1 parada
 buttons.clear(); axes.clear(); queue={KEY_ENTER}; tarzanCaptureHostPadEvents(); // toque curto
 CHECK(pressed()==0x0008); CHECK(pressed()==0);
 std::puts(failed?"FAILED":"OK"); return failed;
}
