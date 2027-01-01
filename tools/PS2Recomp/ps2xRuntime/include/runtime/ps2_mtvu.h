// VU1 e envio de graficos numa thread propria (PS2X_MTVU=0 desliga).
//
// A thread do EE continua lendo o VIF1 (e tratando stalls e interrupcoes); o que escreve na VU1 ou no GS
// vira um trabalho nesta fila, executado na ordem. Quem precisar ver o resultado chama wait().
#ifndef PS2_MTVU_H
#define PS2_MTVU_H

#include <cstddef>
#include <functional>

namespace Ps2Mtvu
{
    // Ligada, e quem chama nao e a propria thread da VU1.
    bool deferring();
    // Enfileira o trabalho. So chamar com deferring() verdadeiro. bytes: dados que o trabalho segura.
    void post(std::function<void()> job, size_t bytes);
    // Executa agora (desligada ou ja na thread da VU1) ou enfileira.
    void run(std::function<void()> job);
    // Espera a fila esvaziar. Nao faz nada na thread da VU1. Nao chamar segurando locks do GS.
    void wait();
}

#endif
