#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
Status do_encoding(EncodeInfo *encInfo)
{
    /*call the functions one by one if any of the functions returns e_failure then stop the function there itself*/
    /* Open all files */
    if (open_files(encInfo) != e_success)
    {
        return e_failure;   // stop execution if files cannot be opened
    }

    /* Check if image have enough space to encode*/
    if (check_capacity(encInfo) != e_success)
    {
        printf("Error in check_capacity\n");
        return e_failure;   // stop execution if capacity is insufficient
    }
    

    /* Copy header of Source Image to Stego Image */
    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) != e_success)
    {
        printf("Error in copy_bmp_header\n");
        return e_failure;
    }

    /* Store Magic String */
    if (encode_magic_string(MAGIC_STRING, encInfo) != e_success)
    {
        printf("Error in encode_magic_string\n");
        return e_failure;
    }

    /*encode secret file extension size*/
    if(encode_secret_file_extn_size(32, encInfo) != e_success)
    {
        printf("Error in encode_secret_file_extn_size\n");
        return e_failure;
    }

    /* Encode secret file extenstion */
    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) != e_success)
    {
        printf("Error in encode_secret_file_extn\n");
        return e_failure;
    }

    /* Encode secret file size */
    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) != e_success)
    {
        printf("Error in encode_secret_file_size\n");
        return e_failure;
    }

    /* Encode secret file data*/
    if (encode_secret_file_data(encInfo) != e_success)
    {
        printf("Error in encode_secret_file_data\n");
        return e_failure;
    }

    /* Copy remaining image bytes from src to stego image after encoding */
    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) != e_success)
    {
        printf("Error in copy_remaining_img_data\n");
        return e_failure;
    }
    /*close all the files*/
    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_stego_image);
    fclose(encInfo->fptr_secret);

    return e_success;
}

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    fseek(fptr,0,SEEK_END);
    return ftell(fptr);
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
    if(argv[2] != NULL)//Check whether the file name is there or not (before .)
    {
        if(strstr(argv[2],".bmp") != NULL)//check the extension .bmp 
        {
            encInfo -> src_image_fname = argv[2];//if both the conditions are true then store the source file name into stucture
        }
    }
    else
    {
        return e_failure;
    }
    if (argv[3] != NULL)//Check whether the file name is there or not (before .)
    {
        //checking for extensions of the secret file wheather it is .txt or .c or .h or .sh
        if (strstr(argv[3], ".txt") != NULL || strstr(argv[3], ".c") == NULL ||
        strstr(argv[3], ".h") != NULL || strstr(argv[3], ".sh") != NULL)
        {
            encInfo -> secret_fname = argv[3];
        }
    }
    else
    {
        return e_failure;
    }
    if(argv[4] == NULL)
    {
        //if no output bmp file is given with inputs to store encoded file then create defaultly 
        encInfo -> stego_image_fname = "steganography.bmp";
    }
    if(argv[4] != NULL)//if output is given already then validate its extension
    {
        if(strstr(argv[4],".bmp") != NULL)//validing the extension of the output bmp file
        {
            encInfo -> stego_image_fname = argv[4];//store the name into the structure
        }   
    }
    else
    {
        return e_failure;
    }
    return e_success;//return success if all the validations are true
}

Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");//it will print the last error in the program 
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");//it is a standard library function in stdio.h it will prints the last error that occured in the program
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

/*check the capacity of the image*/
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo -> image_capacity = get_image_size_for_bmp(encInfo -> fptr_src_image);
    encInfo -> size_secret_file = get_file_size(encInfo -> fptr_secret);
    char * extn = strstr(encInfo -> secret_fname, ".txt");
    int extn_size = strlen(extn);
    int total_bytes = 54 + (strlen(MAGIC_STRING) * 8) + 32 + (extn_size * 8) + 32 + (encInfo -> size_secret_file *8); 
    /*32 is the size of extension, int is 4 bytes, 4*8 is 32*/
    //check the condition if image capacity is greater than total bytes or not
    if((encInfo -> image_capacity) > total_bytes)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

Status copy_bmp_header(FILE *fptr_src_image,FILE *fptr_dest_image)
{
    char buffer[54];//declaring an array
    rewind(fptr_src_image);
    fread(buffer,54,1,fptr_src_image);//reading 54 bytes header data from the source image file and storing in an array
    fwrite(buffer,54,1,fptr_dest_image);//writing 54 bytes header data from the array to destination image file
    //ftell will tell the address of cursor position,so we can check with the addresses that copying of bmp header is done or not
    if(ftell(fptr_src_image) == ftell(fptr_dest_image))
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

/*The purpose of majic string function is,it will act as a flag to validate encoding done or not*/
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char str[8];
    for(int i = 0 ; i < strlen(magic_string) ; i++ )
    {
        fread(str,8,1,encInfo -> fptr_src_image);
        encode_byte_to_lsb(magic_string[i],str);
        fwrite(str,8,1,encInfo -> fptr_stego_image);
    }
    return e_success;
}
// Encode secret file extension size into image
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char buffer[32];
    fread(buffer,32,1,encInfo -> fptr_src_image);// Read 32 bytes from source image
    encode_size_to_lsb(size,buffer);// Encode the 32-bit size value into these bytes
    fwrite(buffer,32,1,encInfo -> fptr_stego_image);// Write modified bytes to stego image
    return e_success;
}

// Encode secret file extension into image
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char str[8];
    for(int i = 0 ; i < strlen(file_extn) ; i++ )
    {
        fread(str,8,1,encInfo -> fptr_src_image);// Read 8 bytes from source image
        encode_byte_to_lsb(file_extn[i],str);// Encode one character (8 bits) into these bytes
        fwrite(str,8,1,encInfo -> fptr_stego_image);//Write modified bytes to stego image
    }
    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    fread(buffer,32,1,encInfo -> fptr_src_image);
    encode_size_to_lsb(file_size,buffer);
    fwrite(buffer,32,1,encInfo -> fptr_stego_image);
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    rewind(encInfo -> fptr_secret);
    fread(encInfo -> secret_data, encInfo -> size_secret_file, 1, encInfo -> fptr_secret);
    char buffer[8];
    for (size_t i = 0; i < encInfo -> size_secret_file; i++) 
    {
        fread(buffer, 8, 1, encInfo -> fptr_src_image);
        encode_byte_to_lsb(encInfo -> secret_data[i], buffer);
        fwrite(buffer, 8, 1, encInfo -> fptr_stego_image);
    }
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;
    // Read until end of source image and copy each byte
    while (fread(&ch, 1, 1, fptr_src) == 1)
    {
        fwrite(&ch, 1, 1, fptr_dest);//write this data to the destination file
    }
    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for(int i = 0 ; i < 8 ; i++ )
    {
        // Clear the LSB of the current image byte, then set it to the i-th bit of 'data'
        image_buffer[i] = (image_buffer[i] &(~1)) | ((data>>i)&1);
    }
    return e_success;
}
// Encode 32-bit integer 'size' into LSBs of 32 bytes in imageBuffer
Status encode_size_to_lsb(int size, char *imageBuffer)
{
    for(int i = 0 ; i < 32 ; i++ )
    {
        // Clear the LSB of the current image byte, then set it to the i-th bit of 'size'
        imageBuffer[i] = imageBuffer[i] &(~1) | ((size>>i)&1);
    }
    return e_success;
}