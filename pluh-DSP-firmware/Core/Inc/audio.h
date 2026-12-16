#ifndef AUDIO_H
#define AUDIO_H
#include "main.h"

/* Starts I2S DMA reception. */
void audio_init(I2S_HandleTypeDef *hi2s);

#endif
