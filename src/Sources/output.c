#include <output.h>

#include <stdio.h>
#include <stdlib.h>

#include <string.h>

void output(chunk_t* pArray, uint16_t pLength)
{
	FILE* writing;

	writing = fopen("song.h", "w");

	fprintf(writing, "#ifndef SONG_H\n");
	fprintf(writing, "#define SONG_H\n");
	fprintf(writing, "\n");
	fprintf(writing, "#include <note_t.h>\n");
	fprintf(writing, "\n");
	fprintf(writing, "#define SONG_LENGTH %i\n", pLength);
	fprintf(writing, "\n");
	fprintf(writing, "note_t song[SONG_LENGTH] = \n");
	fprintf(writing, "{\n");

	for (uint16_t i = 0; i < pLength; i++)
	{
		char chunk[1024];
		snprintf(chunk, sizeof(chunk), "\t{.frequency = %f,\t\t.length = %f}", pArray[i].frequency, pArray[i].length);
		
		if (i != (pLength - 1)) strcat(chunk, ",");
		strcat(chunk, "\n");

		fprintf(writing, chunk);
	}

	fprintf(writing, "}\n");
	fprintf(writing, "\n");
	fprintf(writing, "#endif\n");

	fclose(writing);
}