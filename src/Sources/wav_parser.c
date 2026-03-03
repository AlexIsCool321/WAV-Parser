#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include <string.h>

#include <math.h>

#include <wav_parser.h>
#include <chunk_t.h>


chunk_t* globalChunks = NULL;
uint32_t globalSize = 0;

volatile uint32_t samplesProcessed = 0;
volatile uint32_t totalSamples = 0;

int processingDone = 0;


void loadWAV(const char* pFile, chunk_t** rArray, uint32_t* rLength)
{
	*rArray = NULL;
	*rLength = 0;

	FILE* reader = fopen(pFile,"rb");
	if (!reader)
	{
		printf("Failed to open : [ %s ]!\n", pFile);
		return;
	}

	char riff[4];
	char wave[4];
	uint32_t fileSize;

	if (fread(riff, 1, 4, reader) != 4 || fread(&fileSize, 4, 1, reader) != 1 || fread(wave, 1, 4, reader) != 4)
	{
		fclose(reader);
		return;
	}
	if (strncmp(riff, "RIFF", 4) != 0 || strncmp(wave, "WAVE", 4) != 0)
	{
		fclose(reader);
		return;
	}

	uint16_t audioFormat	= 0;
	uint16_t channels		= 0;
	uint16_t bitsPerSample	= 0;

	uint32_t sampleRate	= 0;
	uint32_t dataSize	= 0;

	long dataOffset = 0;
	char chunkId[4];
	uint32_t chunkSize;

	while(readChunkHeader(reader, chunkId, &chunkSize))
	{
		uint32_t paddedSize = (chunkSize + 1) &~ 1;

		if(memcmp(chunkId, "fmt ", 4) == 0)
		{
			fread(&audioFormat,	sizeof(uint16_t), 1, reader);
			fread(&channels,	sizeof(uint16_t), 1, reader);
			fread(&sampleRate,	sizeof(uint32_t), 1, reader);
			
			fseek(reader, 6, SEEK_CUR);
			fread(&bitsPerSample, sizeof(uint16_t), 1, reader);

			if(chunkSize > 16)
			{
				fseek(reader, chunkSize - 16, SEEK_CUR);
			}
		}
		else if (memcmp(chunkId, "data", 4) == 0)
		{
			dataOffset = ftell(reader);
			dataSize = chunkSize;
			fseek(reader, paddedSize, SEEK_CUR);
		}
		else
		{
			fseek(reader, paddedSize, SEEK_CUR);
		}
	}

	if(dataSize == 0)
	{
		fclose(reader);
		return;
	}

	reader = fopen(pFile, "rb");
	if(!reader) return;
	
	fseek(reader, dataOffset, SEEK_SET);
	uint8_t* raw = malloc(dataSize);
	if (!raw)
	{
		fclose(reader);
		return;
	}
	
	if (fread(raw, dataSize, 1, reader) != 1)
	{
		free(raw);
		fclose(reader);
		return;
	}
	fclose(reader);

	// Convert to float
	if (audioFormat == 1 && bitsPerSample == 16)
	{ 
		totalSamples = (dataSize / 2) / channels;
		float* samples = malloc(sizeof(float) * totalSamples);
		int16_t* s16 = (int16_t*)raw;
		for (uint32_t i = 0; i < totalSamples; i++)
		{
			samples[i] = s16[i * channels] / 32768.0f;
		}
		free(raw);

		// Chunking
		uint32_t windowSize = (totalSamples < 2048) ? totalSamples : 2048;
		uint32_t capacity = 128;
		chunk_t* chunks = malloc(sizeof(chunk_t) * capacity);
		uint32_t chunkCount = 0;
		float lastFreq = -1.0f;
		uint32_t chunkStart = 0;

		for(uint32_t i = 0; i < totalSamples;)
		{
			uint32_t size = (i + windowSize <= totalSamples) ? windowSize : (totalSamples - i);
			float freq = getDominantFrequency(&samples[i], size, sampleRate);

			if (lastFreq < 0.0f)
			{
				lastFreq = freq;
				chunkStart = i;
			}
			else if (fabsf(freq - lastFreq) > 10.0f)
			{
				if (chunkCount >= capacity)
				{
					capacity *= 2;
					chunks = realloc(chunks, sizeof(chunk_t) * capacity);
				}

				chunks[chunkCount].frequency = lastFreq;
				chunks[chunkCount].length = (float)(i - chunkStart) / sampleRate;
				chunkCount++;
				lastFreq = freq;
				chunkStart = i;
			}

			i += size;
			samplesProcessed = i; // Update progress
		}

		if (chunkCount == 0)
		{
			lastFreq = getDominantFrequency(samples, totalSamples, sampleRate);
			chunks[0].frequency = lastFreq;
			chunks[0].length = (float)totalSamples / sampleRate;
			chunkCount = 1;
		}
		else
		{
			chunks[chunkCount].frequency = lastFreq;
			chunks[chunkCount].length = (float)(totalSamples - chunkStart) / sampleRate;
			chunkCount++;
		}

		free(samples);
		*rArray		= chunks;
		*rLength	= chunkCount;
	}
	else
	{
		printf("Unsupported WAV format!\n");
		free(raw);
		return;
	}

	processingDone = 1;
}

uint8_t readChunkHeader(FILE* pFile, char pOutId[4], uint32_t* pOutSize)
{
	if (fread(pOutId, 1, 4, pFile) != 4) return 0;
	if (fread(pOutSize, sizeof(uint32_t), 1, pFile) != 1) return 0;

	return 1;
}

float getDominantFrequency(float* pSamples, uint32_t pCount, uint32_t pSampleRate)
{
	if (pCount == 0) return 0.0f;
	
	float maxMag	= 0.0f; 
	uint32_t maxBin	= 0;

	for (uint32_t k = 0; k < pCount / 2; k++)
	{
		float real = 0.0f;
		float imag = 0.0f;
		for (uint32_t n = 0; n < pCount; n++)
		{
			float angle = 2.0f * M_PI * k * n / pCount;
			real += pSamples[n] * cosf(angle);
			imag -= pSamples[n] * sinf(angle);
		}
		float mag = (real * real + imag * imag);
		if (mag > (maxMag * maxMag))
		{
			maxMag = mag;
			maxBin = k;
		}
	}
	return (float)maxBin * pSampleRate / pCount;
}