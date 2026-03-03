#ifndef WAV_PARSER_H
#define WAV_PARSER_H

#include <chunk_t.h>
#include <stdint.h>


extern chunk_t* globalChunks;
extern uint32_t globalSize;

extern volatile uint32_t samplesProcessed;
extern volatile uint32_t totalSamples;

extern int processingDone;

void loadWAV(const char* pFile, chunk_t** rArray, uint32_t* rLength);

uint8_t readChunkHeader(FILE* pFile, char pOutId[4], uint32_t* pOutSize);
float getDominantFrequency(float* pSamples, uint32_t pCount, uint32_t pSampleRate);
#endif