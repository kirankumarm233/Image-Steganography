/* 

DOCUMENTATION:
NAME        : Kiran Kumar M
ID          : 26012_084
START DATE  : 26/08/2026
END DATE    : 23/09/2026
DESCRIPTION : Project 2 - Steganography

SAMPLE INPUT AND SAMPLE OUTPUT

Sample 1: Valid Input for CLA

INPUT:

For Encoding: ./a.out -e beautiful.bmp secret.txt

For Decoding: ./a.out -d stego.bmp

OUTPUT: 

|---------- Encoding Operation ----------|

info: Validating arguments...
info: Arguments validated successfully
info: Opening files...
info: Files opened successfully
info: Checking capacity...
width of the image = 1024
height of the image = 768
Secret file size is 18
info: Required capacity is available
info: Copying BMP file header...
info: BMP file header copied successfully
info: Encoding magic string...
info: Magic string encoded successfully
info: Encoding secret file extension size...
info: Secret file extension size encoded successfully
info: Encoding secret file extension...
info: Secret file extension encoded successfully
info: Encoding secret file size...
info: Secret file size encoded successfully
info: Encoding secret file data...
info: Secret file data encoded successfully
info: Copying remaining image data...
info: Copied successfully
info: Encoding successful

Encoded Secret.txt contains "Hello, Kiran here!".


|---------- Decoding Operation ----------|

info: Validating arguments...
info: Arguments validated successfully
info: Opening Stego image file...
info: Stego image file opened successfully
info: Decoding magic string...
info: Magic string decoded successfully
info: Decoding secret file extension size...
info: Secret file extension size decoded successfully
info: Decoding secret file extension...
info: Secret file extension decoded successfully
info: Opening Output file...
info: Output file opened successfully
info: Decoding secret file size...
info: Secret file size decoded successfully
info: Decoding secret file data...
info: Secret file data decoded successfully
info: Decoding successful

Decoded recovered.txt file contains "Hello, Kiran here!".

Sample 2: Invalid Input for CLA

INPUT:

For Encoding: ./a.out -e beautiful.bmp

For Decoding: ./a.out -d

OUTPUT: 

|---------- Encoding Operation ----------|

info: Validating arguments...
E: Invalid number of arguments

|---------- Decoding Operation ----------|

info: Validating arguments...
E: Invalid number of arguments

*/

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#define RED   "\033[1;31m"
#define GREEN "\033[1;32m"
#define RESET "\033[0m"

OperationType check_operation_type(char *);

int main(int argc, char *argv[])
{
    // Step 1 -> check operation type
        // If encode -> perform encoding
        // If decode -> perform decoding

    if(argc < 2)
    {
        printf(RED "E: " RESET "Invalid number of arguments\n");
        return e_failure;
    }

    OperationType operation = check_operation_type(argv[1]);

    if(operation == e_encode)
    {
        printf("|---------- Encoding Operation ----------|\n\n");
        EncodeInfo encInfo;
        printf(GREEN "info: " RESET "Validating arguments...\n");
        sleep(1);

        if(argc < 4 || argc > 5) // a.out -e <source_file> <secret_data_file> <output_file>
        {
            printf(RED "E: " RESET "Invalid number of arguments\n");
            return e_failure;
        }

        if(read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            printf(GREEN "info: " RESET "Arguments validated successfully\n");
            if(do_encoding(&encInfo) == e_success)
                printf(GREEN "info: " RESET "Encoding successful\n");
            else
            {
                printf(RED "E: " RESET "Encoding failed!\n");
                return e_failure;
            }
        }
        else
        {
            printf(RED "E: " RESET "Arguments validation failed!\n");
            return e_failure;
        }
    }
    else if(operation == e_decode)
    {
        printf("|---------- Decoding Operation ----------|\n\n");
        DecodeInfo decInfo;
        printf(GREEN "info: " RESET "Validating arguments...\n");
        sleep(1);

        if(argc < 3 || argc > 4) // a.out -d <encoded_bmp_file> <output_file_name>
        {
            printf(RED "E: " RESET "Invalid number of arguments\n");
            return e_failure;
        }

        if(read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf(GREEN "info: " RESET "Arguments validated successfully\n");
            if(do_decoding(&decInfo) == e_success)
                printf(GREEN "info: " RESET "Decoding successful\n");
            else
            {
                printf(RED "E: " RESET "Decoding failed!\n");
                return e_failure;
            }
        }
        else
        {
            printf(RED "E: " RESET "Arguments validation failed!\n");
            return e_failure;
        }
    }
    else
    {
        printf(RED "E: " RESET "Invalid operation\n");
        return e_failure;
    }

    return e_success;
}

OperationType check_operation_type(char *symbol)
{
    // Step 1 -> check symbol is -e or not
        // Yes -> return e_encode
    // Step 2 -> check symbol is -d or not
        // Yes -> return e_decode
    // return e_unsupported

    if(strcmp(symbol, "-e") == 0)
        return e_encode;

    if(strcmp(symbol, "-d") == 0)
        return e_decode;
    
    return e_unsupported;
}
