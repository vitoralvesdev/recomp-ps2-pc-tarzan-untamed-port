// Renderizador de GPU (OpenGL 4.6), o mesmo do port do Skate (native/original/graphics/gpu, PROVENANCE.md).
// TARZAN_RENDERER=software volta ao rasterizador por software do runtime.
#include "ps2_runtime.h"
#include "gs_shared_present.h"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>

std::unique_ptr<GSRasterBackend> makeDisneyNativeGpuBackend();

void selectTarzanRenderer(PS2Runtime& runtime) {
    if (const char* renderer = std::getenv("TARZAN_RENDERER"); renderer && std::strcmp(renderer, "software") == 0) return;
    runtime.gs().setDebugHistoryPaused(true);
    // O contexto do GS so compartilha texturas com o da janela se este estiver solto enquanto o backend cria o seu.
    GSSharedPresent::CaptureHostContext();
    runtime.gs().setRasterBackend(makeDisneyNativeGpuBackend());
    GSSharedPresent::RestoreHostContext();
    runtime.setHostPictureProvider([](PS2Runtime::HostPicture& picture) {
        GSSharedPresent::Frame frame;
        if (!GSSharedPresent::Acquire(frame)) return GSSharedPresent::Active(); // ainda sem imagem: preto
        picture = {frame.blank ? 0u : frame.texture, static_cast<int>(frame.width), static_cast<int>(frame.height),
                   frame.sequence};
        return true;
    });
    std::cout << "[renderizador] GPU (TARZAN_RENDERER=software desliga)" << std::endl;
}
