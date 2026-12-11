#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wav.h"

int check_format(WAVHEADER header);
int get_block_size(WAVHEADER header);

int main(int argc, char *argv[])
{
    // Ensure proper usage
    if (argc != 3)
    {
        printf("Usage: ./reverse input.wav output.wav\n");
        return 1;
    }

    // Open input file for reading
    FILE *input = fopen(argv[1], "rb");
    if (input == NULL)
    {
        printf("Could not open %s.\n", argv[1]);
        return 1;
    }

    // Read header
    WAVHEADER header;
    if (fread(&header, sizeof(WAVHEADER), 1, input) != 1)
    {
        printf("Could not read header.\n");
        fclose(input);
        return 1;
    }

    // Use check_format to ensure WAV format
    if (!check_format(header))
    {
        printf("Input is not a WAV file.\n");
        fclose(input);
        return 1;
    }

    // Open output file for writing
    FILE *output = fopen(argv[2], "wb");
    if (output == NULL)
    {
        printf("Could not create %s.\n", argv[2]);
        fclose(input);
        return 1;
    }

    // Write header to file
    if (fwrite(&header, sizeof(WAVHEADER), 1, output) != 1)
    {
        printf("Could not write header.\n");
        fclose(input);
        fclose(output);
        return 1;
    }

    // Use get_block_size to calculate size of block
    int block_size = get_block_size(header);
    if (block_size <= 0)
    {
        printf("Invalid block size.\n");
        fclose(input);
        fclose(output);
        return 1;
    }

    // Write reversed audio to file
    // Find the end of the file to know how much audio data there is
    fseek(input, 0, SEEK_END);
    long file_size = ftell(input);
    long data_size = file_size - (long) sizeof(WAVHEADER);
    long num_blocks = data_size / block_size;

    uint8_t *buffer = malloc(block_size);
    if (buffer == NULL)
    {
        printf("Out of memory.\n");
        fclose(input);
        fclose(output);
        return 1;
    }

    // Walk backwards, one block at a time
    for (long i = num_blocks - 1; i >= 0; i--)
    {
        fseek(input, sizeof(WAVHEADER) + i * block_size, SEEK_SET);
        if (fread(buffer, block_size, 1, input) != 1)
        {
            break;
        }
        fwrite(buffer, block_size, 1, output);
    }

    free(buffer);
    fclose(input);
    fclose(output);
    return 0;
}

int check_format(WAVHEADER header)
{
    // Bytes 8-11 must spell "WAVE"
    if (header.format[0] == 'W' && header.format[1] == 'A' &&
        header.format[2] == 'V' && header.format[3] == 'E')
    {
        return 1;
    }
    return 0;
}

int get_block_size(WAVHEADER header)
{
    // One block = one sample for every channel
    return header.numChannels * header.bitsPerSample / 8;
}
