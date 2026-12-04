#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "decode.h"
#include "types.h"
#include "common.h"
#define RED   "\033[1;31m"
#define GREEN "\033[1;32m"
#define RESET "\033[0m"


Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    /* Step 1 -> check argv[2] is having .bmp or not
        Yes -> store the file name into decInfo -> stego_image_fname = argv[2]
        No -> return e_failure */
    
    char *extn = strrchr(argv[2], '.');

    if(extn == NULL)
        return e_failure;
    
    if(strcmp(extn, ".bmp") == 0)
        decInfo->stego_image_fname = argv[2];
    else
        return e_failure;
    
    /* Step 2 -> check argv[3] is NULL or not
        Yes -> store default name the decInfo -> buffer_output_fname = "recovered"
        No -> store the file name into decInfo -> buffer_output_fname = argv[3] */
        
    if(argv[3] == NULL)
        decInfo->buffer_output_fname = "recovered";
    else
        decInfo->buffer_output_fname = argv[3];

    return e_success;
}

Status open_stego_image_file(DecodeInfo *decInfo)
{
    // Stego Image file
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");
    
    // Do error handling
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "E: " RESET "Unable to open file %s\n", decInfo->stego_image_fname);

        return e_failure;
    }

    return e_success;
}

Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    /* Repeat for 8 bits
        Extract LSB from image buffer
        Shift the bit to its corresponding position
        Combine the bit into decoded data */

    char temp;
    *data = 0;

    for(int i = 0 ; i < 8; i++)
    {
        temp = image_buffer[i] & 1;
        *data = *data | (temp << i);
    }

    return e_success;
}

Status decode_size_from_lsb(int *size, char *image_buffer)
{
    /* Repeat for 32 bits
        Extract LSB from image byte
        Put image bit into size
        Shift image bit to its corresponding position */

    int temp = 0;
    *size = 0;
    for(int i = 0; i < 32; i++)
    {
        temp = image_buffer[i] & 1;
        *size = *size | (temp << i);
    }

    return e_success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    /* Step 1 -> read 8 bytes from stego image
        Step 2 -> call decode_byte_from_lsb() to decode one character
        Step 3 -> store the decoded character into decoded_magic
        repeat this for strlen(magic_string) times */

    char magic_str_buffer[8];
    char decoded_magic[10];
    int size = strlen(magic_string);
    for(int i = 0; i < size; i++)
    {
        fread(magic_str_buffer, 8, 1, decInfo->fptr_stego_image); 
        decode_byte_from_lsb(&decoded_magic[i], magic_str_buffer);
    }
    decoded_magic[size] = '\0';

    if(strcmp(decoded_magic, magic_string) == 0)
        return e_success;
    else
        return e_failure;
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    /* Read 32 bytes from stego image
        Decode the extension size from the image bytes */
    char extn_size_buffer[32];
    fread(extn_size_buffer, 32, 1, decInfo->fptr_stego_image);
    decode_size_from_lsb(&decInfo->size_secret_file_extn, extn_size_buffer);
    
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    /* Read 8 bytes from stego image
        Decode one extension character
        Repeat for the extension size
        Add null character at the end */

    char file_extn_buffer[8];
    int size = decInfo->size_secret_file_extn;
    if(size < 0 || size > 4)
        return e_failure;

    for(int i = 0; i < size; i++)
    {
        fread(file_extn_buffer, 8, 1, decInfo->fptr_stego_image);
        decode_byte_from_lsb(&decInfo->extn_secret_file[i], file_extn_buffer);
    }

    decInfo->extn_secret_file[size] = '\0';

    return e_success;
}

Status open_output_file(DecodeInfo *decInfo)
{
    // Output file
    decInfo->fptr_output = fopen(decInfo->output_fname, "w");
    
    // Do error handling
    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "E: " RESET "Unable to open file %s\n", decInfo->output_fname);

        return e_failure;
    }

    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    /* Read 32 bytes from stego image
        Decode the secret file size */

    int size;
    char file_size_buffer[32];
    fread(file_size_buffer, 32, 1, decInfo->fptr_stego_image);
    decode_size_from_lsb(&size, file_size_buffer);

    if(size < 0)
        return e_failure;
        
    decInfo->size_secret_file = size;
       
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    /* Read 8 bytes from stego image
        Decode one byte of secret data
        Write decoded byte into output file
        Repeat for the secret file size */
        
    char buffer[8];
    char data;
    for(int i = 0; i < decInfo->size_secret_file; i++)
    {
        fread(buffer, 8, 1, decInfo->fptr_stego_image);
        decode_byte_from_lsb(&data, buffer);
        fwrite(&data, 1, 1, decInfo->fptr_output);
    }

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    /* Step 1 -> check open_stego_image_file(decInfo) is returning e_success or not
        Yes -> print success and goto next step
        No -> print error return e_failure */

    printf(GREEN "info: " RESET "Opening Stego image file...\n");
    sleep(1);
    if(open_stego_image_file(decInfo) == e_success)
        printf(GREEN "info: " RESET "Stego image file opened successfully\n");
    else
    {
        printf(RED "E: " RESET "Failed to open the file\n");
        return e_failure;
    }

    // Step 2 -> Skip 54 byte header
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    // Step 3 -> call decode_magic_string(MAGIC_STRING, decInfo)

    printf(GREEN "info: " RESET "Decoding magic string...\n");
    sleep(1);
    if(decode_magic_string(MAGIC_STRING, decInfo) == e_success)
        printf(GREEN "info: " RESET "Magic string decoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Magic string decoding failed\n");
        return e_failure;
    }

    // Step 4 -> call decode_secret_file_extn_size(decInfo)

    printf(GREEN "info: " RESET "Decoding secret file extension size...\n");
    sleep(1);
    if(decode_secret_file_extn_size(decInfo) == e_success)
        printf(GREEN "info: " RESET "Secret file extension size decoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Secret file extension size decoding failed\n");
        return e_failure;
    }

    // Step 5 -> call decode_secret_file_extn(decInfo)

    printf(GREEN "info: " RESET "Decoding secret file extension...\n");
    sleep(1);
    if(decode_secret_file_extn(decInfo) == e_success)
        printf(GREEN "info: " RESET "Secret file extension decoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Secret file extension decoding failed\n");
        return e_failure;
    }

    // Step 6 -> construct output filename

    if(strlen(decInfo->buffer_output_fname) + strlen(decInfo->extn_secret_file) >= sizeof(decInfo->output_fname))
        return e_failure;

    strcpy(decInfo->output_fname, decInfo->buffer_output_fname);
    strcat(decInfo->output_fname, decInfo->extn_secret_file);

    /* Step 7 -> check open_output_file(decInfo) is returning e_success or not
        Yes -> print success and goto next step    
        No -> print error return e_failure */
            
    printf(GREEN "info: " RESET "Opening Output file...\n");
    sleep(1);
    if(open_output_file(decInfo) == e_success)
        printf(GREEN "info: " RESET "Output file opened successfully\n");
    else
    {
        printf(RED "E: " RESET "Failed to open the file\n");
        return e_failure;
    }

    // Step 8 -> call decode_secret_file_size(decInfo)

    printf(GREEN "info: " RESET "Decoding secret file size...\n");
    sleep(1);
    if(decode_secret_file_size(decInfo) == e_success)
        printf(GREEN "info: " RESET "Secret file size decoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Secret file size decoding failed\n");
        return e_failure;
    }

    // Step 9 -> call decode_secret_file_data(decInfo)

    printf(GREEN "info: " RESET "Decoding secret file data...\n");
    sleep(3);
    if(decode_secret_file_data(decInfo) == e_success)
        printf(GREEN "info: " RESET "Secret file data decoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Secret file data decoding failed\n");
        return e_failure;
    }

    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_output);
    
    return e_success;
}