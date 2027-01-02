#pragma once
#include <cstddef>
#include <cstdint>
class PSPadBackend { public: bool readState(int port,int slot,uint8_t* data,size_t size); };
