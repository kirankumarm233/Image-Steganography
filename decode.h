#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>
#include "types.h" // Contains user defined types

typedef struct _DecodeInfo
{
    // Stego Image info
    char *stego_image_fname;
    char extn_secret_file[5];
    long size_secret_file;
    FILE *fptr_stego_image;

    // Output File Info
    char *buffer_output_fname;
    char output_fname[50];
    int size_secret_file_extn;
    FILE *fptr_output;

} DecodeInfo;

// Decoding function prototype

// Read and validate Decode args from argv
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

// Perform the decoding
Status do_decoding(DecodeInfo *decInfo);

// Get File pointer for i/p file
Status open_stego_image_file(DecodeInfo *decInfo);

// Decode a byte from LSB of image data array
Status decode_byte_from_lsb(char *data, char *image_buffer);

// Decode a size from lsb
Status decode_size_from_lsb(int *size, char *image_buffer);

// Decode Magic String
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

// Decode extension size
Status decode_secret_file_extn_size(DecodeInfo *decInfo);

// Decode secret file extension
Status decode_secret_file_extn(DecodeInfo *decInfo);

// Get File pointer for o/p file
Status open_output_file(DecodeInfo *decInfo);

// Decode secret file size
Status decode_secret_file_size(DecodeInfo *decInfo);

// Decode secret file data
Status decode_secret_file_data(DecodeInfo *decInfo);

#endif