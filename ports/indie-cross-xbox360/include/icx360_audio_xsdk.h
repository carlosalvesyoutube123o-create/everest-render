#ifndef ICX360_AUDIO_XSDK_H
#define ICX360_AUDIO_XSDK_H

#include "icx360_audio.h"

int icx360_audio_device_open(void);
int icx360_audio_device_pump(ICX360_AudioMixer *mixer, uint32_t timeout_ms);
void icx360_audio_device_close(void);

#endif
