#include <stdio.h>
#include<stdlib.h>
#include <string.h>
#include <unistd.h>
#include "encode.h"
#include "types.h"
#include "common.h"
#define RED   "\033[1;31m"
#define GREEN "\033[1;32m"
#define RESET "\033[0m"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    // Seek to byte offset 18
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(width), 1, fptr_image);
    printf("width of the image = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(height), 1, fptr_image);
    printf("height of the image = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    fseek(fptr, 0, SEEK_END);

    // Return secret file size
    uint temp = ftell(fptr);
    printf("Secret file size is %u\n", temp);
    rewind(fptr);
    
    return temp;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    /* Step 1 -> check argv[2] is having .bmp or not
        Yes -> store the file name into encInfo -> src_image_fname = argv[2]
        No -> return e_failure */
    
    char *extn = strrchr(argv[2], '.');

    if(extn == NULL)
        return e_failure;
    
    if(strcmp(extn, ".bmp") == 0)
        encInfo->src_image_fname = argv[2];
    else
        return e_failure;

    /* Step 2 -> check argv[3] is having extn there or not
        Yes -> store the file name into encInfo -> secret_fname = argv[3]
        No -> return e_failure */

    extn = strrchr(argv[3], '.');

    if(extn == NULL)
        return e_failure;

    if(strcmp(extn, ".txt") == 0)
    {
        encInfo->secret_fname = argv[3];
        strcpy(encInfo->extn_secret_file, extn);
    }
    else
        return e_failure;
    
    /* Step 3 -> check argv[4] is NULL or not
        Yes -> store default name the encInfo -> stego_image_fname = "stego.bmp"
        No -> check argv[4] is having .bmp or not
                Yes -> store the file name into encInfo -> stego_image_fname = argv[4]
                No - > return e_failure */
        
    if(argv[4] == NULL)
        encInfo->stego_image_fname = "stego.bmp";
    else
    {
        extn = strrchr(argv[4], '.');
        if(extn == NULL)
            return e_failure;
        
        if(strcmp(extn, ".bmp") == 0)
            encInfo->stego_image_fname = argv[4];
        else
            return e_failure;
    }

    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    
    // Do error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "E: " RESET "Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    
    // Do error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "E: " RESET "Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    
    // Do error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, RED "E: " RESET "Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    // Step 1 -> encInfo -> image_capacity = call get_image_size_for_bmp(encoInfo -> fptr_src_image)
    encInfo -> image_capacity = get_image_size_for_bmp(encInfo -> fptr_src_image);

    // Step 2 -> encInfo -> size_secret_file = call get_file_size(encInfo -> fptr_secret)
    encInfo -> size_secret_file = get_file_size(encInfo -> fptr_secret);

    /* Step 3 -> check encInfo -> image_capacity > 16 + 32 + (strlen(encInfo -> extn_secret_file) * 8) + 32 + (encInfo -> size_secret_file * 8)
                Yes -> return e_success;
                No -> return e_failure */

    if(encInfo->image_capacity >= (16 + 32 + (strlen(encInfo -> extn_secret_file) * 8) + 32 + (encInfo -> size_secret_file * 8)))
        return e_success;
    else
        return e_failure;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    // Step 1 -> rewind source file pointer
    rewind(fptr_src_image);

    // Step 2 -> read 54 bytes from source file
    char buffer[54];
    fread(buffer, sizeof(char), 54, fptr_src_image);

    // Step 3 -> write 54 bytes to dest file
    fwrite(buffer, sizeof(char), 54, fptr_dest_image);

    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    /* char buffer[8];
        Step 1 -> read 8 bytes from source file
        Step 2 -> call encode_byte_to_lsb(magic_string[i], buffer)
        Step 3 -> write the buffer into dest file
        repeat this for strlen(magic_string) times from step 1 */

    char magic_str_buffer[8];
    int size = strlen(magic_string);
    for(int i = 0; i < size; i++)
    {
        fread(magic_str_buffer, 8, 1, encInfo->fptr_src_image);     // Read 8 bytes
        encode_byte_to_lsb(magic_string[i], magic_str_buffer);
        fwrite(magic_str_buffer, 8, 1, encInfo->fptr_stego_image);      // Write modified bytes
    }

    if(ftell(encInfo->fptr_src_image) == ftell(encInfo->fptr_stego_image))      // Check if both pointers match
        return e_success;
    else
        return e_failure;
}

Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    /* char buffer[32];
        Step 1 -> read 32 bytes from source file
        Step 2 -> call encode_size_to_lsb(size, buffer)
        Step 3 -> write the buffer into dest file */

    char extn_size_buffer[32];
    fread(extn_size_buffer, 32, 1, encInfo->fptr_src_image);
    encode_size_to_lsb(size, extn_size_buffer);
    fwrite(extn_size_buffer, 32, 1, encInfo->fptr_stego_image);   
    
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    /* char buffer[8];
        Step 1 -> read 8 bytes from source file
        Step 2 -> call encode_byte_to_lsb(file_extn[i], buffer)
        Step 3 -> write the buffer into dest file
        repeat this for strlen(file_extn) times from step 1 */

    char file_extn_buffer[8];
    int size = strlen(file_extn);
    for(int i = 0; i < size; i++)
    {
        fread(file_extn_buffer, 8, 1, encInfo->fptr_src_image);
        encode_byte_to_lsb(file_extn[i], file_extn_buffer);
        fwrite(file_extn_buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    /* char buffer[32];
        Step 1 -> read 32 bytes from source file
        Step 2 -> call encode_size_to_lsb(file_size, buffer)
        Step 3 -> write the buffer into dest file */

    char file_size_buffer[32];
    fread(file_size_buffer, 32, 1, encInfo->fptr_src_image);
    encode_size_to_lsb(file_size, file_size_buffer);
    fwrite(file_size_buffer, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    /* Step 1 -> read secret data from file and store it into encInfo -> secret_data
        char buffer[8];
        Step 2 -> read 8 bytes from source file
        Step 3 -> call encode_byte_to_lsb(encInfo -> secret_data[i], buffer)
        Step 4 -> write the buffer into dest file
        repeat this for encInfo -> size_secret_file times from step 2 */

    encInfo->secret_data = malloc(encInfo->size_secret_file);
    if(encInfo->secret_data == NULL)
        return e_failure;

    fread(encInfo->secret_data, encInfo->size_secret_file, 1, encInfo->fptr_secret);
    char buffer[8];
    for(int i = 0; i < encInfo->size_secret_file; i++)
    {
        fread(buffer, 8, 1, encInfo->fptr_src_image);
        encode_byte_to_lsb(encInfo->secret_data[i], buffer);
        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }
    free(encInfo->secret_data);
    encInfo->secret_data = NULL;
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while(fread(&ch, 1, 1, fptr_src) == 1)  // Read remaining bytes
    {
        fwrite(&ch, 1, 1, fptr_dest);   // Write to destination
    }

    if(ftell(fptr_src) == ftell(fptr_dest)) // Check if both pointers match
        return e_success;
    
    return e_failure;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    /* Repeat for 8 bits
        Extract LSB from data
        Put data bit into image LSB
        Shift data right */

    char temp;

    for(int i = 0 ; i < 8; i++)
    {
        temp = data & 1;
        image_buffer[i] = (image_buffer[i] & (~1))| temp;
        data = data >> 1;
    }

    return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    /* Repeat for 32 bits
        Extract LSB from size
        Clear LSB from image byte
        Put size bit into image LSB
        Shift size right */
    
    int temp;
    for(int i = 0; i < 32; i++)
    {
        temp = size & 1;
        imageBuffer[i] = (imageBuffer[i] & (~1)) | temp;
        size = size >> 1;
    }

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    /* Step 1 -> check open_files(encInfo) is returning e_success or not
        Yes -> print success and goto next step            
        No -> print error return e_failure */
    
    printf(GREEN "info: " RESET "Opening files...\n");
    sleep(1);
    if(open_files(encInfo) == e_success)
        printf(GREEN "info: " RESET "Files opened successfully\n");
    else
    {
        printf(RED "E: " RESET "Failed to open files\n");
        return e_failure;
    }

    /* Step 2 -> check check_capacity(encInfo) is returning e_success or not
        Yes -> print success and goto next step    
        No -> print error return e_failure */
            
    printf(GREEN "info: " RESET "Checking capacity...\n");
    sleep(1);

    if(check_capacity(encInfo) == e_success)
    {
        printf(GREEN "info: " RESET "Required capacity is available\n");
        sleep(1);
    }
    else
    {
        printf(RED "E: " RESET "Capacity exceeded\n");
        return e_failure;
    }

    /* Step 3 -> call copy_bmp_header(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
        Yes -> print success and goto next step
        No -> print error return e_failure */

    printf(GREEN "info: " RESET "Copying BMP file header...\n");
    sleep(1);
    if(copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
        printf(GREEN "info: " RESET "BMP file header copied successfully\n");
    else
    {
        printf(RED "E: " RESET "BMP file header copying failed\n");
        return e_failure;
    }

    // Step 4 -> call encode_magic_string(MAGIC_STRING, encInfo)

    printf(GREEN "info: " RESET "Encoding magic string...\n");
    sleep(1);
    if(encode_magic_string(MAGIC_STRING, encInfo) == e_success)
        printf(GREEN "info: " RESET "Magic string encoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Magic string encoding failed\n");
        return e_failure;
    }

    // Step 5 -> call encode_secret_file_extn_size(strlen(encInfo -> extn_secret_file), encInfo)

    printf(GREEN "info: " RESET "Encoding secret file extension size...\n");
    sleep(1);
    if(encode_secret_file_extn_size(strlen(encInfo->extn_secret_file), encInfo) == e_success)
        printf(GREEN "info: " RESET "Secret file extension size encoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Secret file extension size encoding failed\n");
        return e_failure;
    }

    // Step 6 -> call encode_secret_file_extn(encInfo -> extn_secret_file, encInfo)
    
    printf(GREEN "info: " RESET "Encoding secret file extension...\n");
    sleep(1);
    if(encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_success)
        printf(GREEN "info: " RESET "Secret file extension encoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Secret file extension encoding failed\n");
        return e_failure;
    }

    // Step 7 -> call encode_secret_file_size(encInfo -> size_secret_file, encInfo)
    
    printf(GREEN "info: " RESET "Encoding secret file size...\n");
    sleep(1);
    if(encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success)
        printf(GREEN "info: " RESET "Secret file size encoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Secret file size encoding failed\n");
        return e_failure;
    }

    // Step 8 -> call encode_secret_file_data(encInfo)
    
    printf(GREEN "info: " RESET "Encoding secret file data...\n");
    sleep(3);
    if(encode_secret_file_data(encInfo) == e_success)
        printf(GREEN "info: " RESET "Secret file data encoded successfully\n");
    else
    {
        printf(RED "E: " RESET "Secret file data encoding failed\n");
        return e_failure;
    }

    /* Step 9 -> copy_remaining_img_data(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
        Yes -> print success    
        No -> print error return e_failure */
            
    printf(GREEN "info: " RESET "Copying remaining image data...\n");
    sleep(1);
    if(copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
        printf(GREEN "info: " RESET "Copied successfully\n");
    else
    {
        printf(RED "E: " RESET "Copying failed\n");
        return e_failure;
    }

    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    return e_success;
}