#include <stdio.h>
#include <stdlib.h>

#include <pthread.h>
#include <unistd.h>

#include <chunk_t.h>
#include <output.h>
#include <wav_parser.h>

void* processThread(void* pArg)
{
	const char* pName = (const char*)pArg;
	loadWAV(pName, &globalChunks, &globalSize);
	
	return NULL;
}

void* progressThread(void* pArg)
{
	while(!processingDone)
	{
		int percent = (int)((samplesProcessed * 100.0) / totalSamples);
		if (totalSamples == 0) percent = 0; // Avoid divid by Zero error

		if (percent > 100)
		{
			percent = 100;
		}

		int bars = percent / 2;

		printf("\r[");
		for (int i = 0; i < 50; i++)
		{
			if (i <= bars)
			{
				printf("=");
			}
			else
			{
				printf(" ");
			}
		}

		printf("] %3d%%", percent); 
		fflush(stdout);

		usleep(50000); // Wait
	}

	printf("\r[==================================================] 100%%\n");

	return NULL;
}


int main(int argc,char** argv)
{
	if(argc < 2)
	{
		printf("Please give a WAV file!\n");
		return 1;
	}

	printf("Loading [ %s ]!\n", argv[1]);

	pthread_t process;
	pthread_t progress;
	pthread_create(&process, NULL, processThread, argv[1]);
	pthread_create(&process, NULL, progressThread, NULL);

	pthread_join(process, NULL);
	pthread_join(process, NULL);

	if(globalChunks)
	{
		output(globalChunks, globalSize);
		free(globalChunks);
		printf("[ song.h ] generated with %u chunks.\n", globalSize);
	}
	else
	{
		printf("Failed to read [ %s ] as a WAV file or no chunks found.\n", argv[1]);
	}

	return 0;
}