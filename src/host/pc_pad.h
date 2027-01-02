#pragma once

// Chamada pela thread da janela a cada quadro: guarda os toques de tecla que o jogo ainda nao leu e registra no
// log os controles conectados.
void tarzanCaptureHostPadEvents();
