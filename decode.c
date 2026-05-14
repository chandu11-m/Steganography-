#include <stdio.h>                                          
#include <string.h>                                         
#include "decode.h"                                         
#include "types.h"                                          
#include "common.h"                                        


/* -------------------------------------------------------------
 * Function Name : read_and_validate_decode_args
 * Description   : Validates command-line arguments for decoding
 * Input         : argv[] → Command-line arguments
 *                 decInfo → Structure to store decode information
 * Return        : e_success if valid, otherwise e_failure
 * ------------------------------------------------------------- */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (argv[2] == NULL || strstr(argv[2], ".bmp") == NULL)  // Check if BMP file name provided
        return e_failure;

    decInfo->stego_image_fname = argv[2];    // Store stego image name

    if (argv[3] != NULL)      // If output file name given
        decInfo->output_fname = argv[3];
    else
        decInfo->output_fname = "decoded.txt";  // Default output file name

    return e_success;   // Validation success
}


/* -------------------------------------------------------------
 * Function Name : open_decode_files
 * Description   : Opens stego image file and output text file
 * Input         : decInfo → Structure with file names
 * Return        : e_success if both files open successfully
 * ------------------------------------------------------------- */
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");  // Open image in read mode
    if (decInfo->fptr_stego_image == NULL)  // If image file failed
    {
        perror("fopen");
        return e_failure;
    }

    decInfo->fptr_output = fopen(decInfo->output_fname, "w");    // Open output text file
    if (decInfo->fptr_output == NULL)    // If output file failed
    {
        perror("fopen");
        fclose(decInfo->fptr_stego_image);
        return e_failure;
    }

    return e_success;   // Both files opened
}


/* -------------------------------------------------------------
 * Function Name : decode_byte_from_lsb
 * Description   : Decodes one character from 8 LSBs of image bytes
 * Input         : data → Pointer to store decoded character
 *                 image_buffer → Array of 8 bytes from image
 * Return        : e_success after decoding
 * ------------------------------------------------------------- */
Status decode_byte_from_lsb(char *data, unsigned char *image_buffer)
{
    unsigned char ch = 0;       // To store one decoded char
    for (int i = 0; i < 8; i++)    // Process 8 bits
        ch |= (image_buffer[i] & 1) << i;   // Extract LSB bits
    *data = ch;     // Store decoded char
    return e_success;
}


/* -------------------------------------------------------------
 * Function Name : decode_size_from_lsb
 * Description   : Decodes integer size (4 bytes) from 32 LSBs
 * Input         : size → Pointer to store decoded size
 *                 image_buffer → Array of 32 bytes from image
 * Return        : e_success after decoding
 * ------------------------------------------------------------- */
Status decode_size_from_lsb(long int *size, unsigned char *image_buffer)
{
    *size = 0;          // Initialize to 0
    for (int i = 0; i < 32; i++)  // Process 32 bits
        *size |= (image_buffer[i] & 1) << i;  // Extract and combine bits
    return e_success;
}


/* -------------------------------------------------------------
 * Function Name : decode_magic_string
 * Description   : Verifies presence of MAGIC_STRING in image
 * Input         : magic_string → Predefined code word
 *                 decInfo → Decode structure with file pointers
 * Return        : e_success if found, else e_failure
 * ------------------------------------------------------------- */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET); // Skip BMP header (54 bytes)

    char buffer[strlen(magic_string) + 1];    // Temp decoded string
    unsigned char image_buffer[8];    // Buffer for 8 bits/char

    for (int i = 0; i < strlen(magic_string); i++) // Loop through each char
    {
        if (fread(image_buffer, 1, 8, decInfo->fptr_stego_image) != 8)    // Read 8 bytes
            return e_failure;

        unsigned char ch = 0;
        for (int bit = 0; bit < 8; bit++)    // Extract 8 bits
            ch |= (image_buffer[bit] & 1) << bit;
        buffer[i] = ch;
    }

    buffer[strlen(magic_string)] = '\0';  // Null terminate
    return (strcmp(buffer, magic_string) == 0) ? e_success : e_failure;   // Compare with original
}


/* -------------------------------------------------------------
 * Function Name : decode_secret_file_extn_size
 * Description   : Extracts size of secret file extension from image
 * Input         : decInfo → Decode structure
 * Return        : e_success after decoding
 * ------------------------------------------------------------- */
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    unsigned char image_buffer[32];   // Buffer for 32 bits
    if (fread(image_buffer, 1, 32, decInfo->fptr_stego_image) != 32)      // Read from image
        return e_failure;

    decode_size_from_lsb(&decInfo->extn_size, image_buffer);// Decode extension size
    return e_success;
}


/* -------------------------------------------------------------
 * Function Name : decode_secret_file_extn
 * Description   : Extracts secret file extension (.txt, .c, etc.)
 * Input         : decInfo → Decode structure
 * Return        : e_success after decoding
 * ------------------------------------------------------------- */
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    for (int i = 0; i < decInfo->extn_size; i++)   // Loop through extension chars
    {
        unsigned char image_buffer[8];
        if (fread(image_buffer, 1, 8, decInfo->fptr_stego_image) != 8)
            return e_failure;

        decode_byte_from_lsb(&decInfo->extn_secret_file[i], image_buffer);// Decode one character
    }

    decInfo->extn_secret_file[decInfo->extn_size] = '\0';   // Null terminate extension
    return e_success;
}


/* -------------------------------------------------------------
 * Function Name : decode_secret_file_size
 * Description   : Extracts total size of hidden data from image
 * Input         : decInfo → Decode structure
 * Return        : e_success after decoding
 * ------------------------------------------------------------- */
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    unsigned char image_buffer[32];      // Buffer for 32 bits
    if (fread(image_buffer, 1, 32, decInfo->fptr_stego_image) != 32)      // Read from image
        return e_failure;

    decode_size_from_lsb(&decInfo->size_secret_file, image_buffer);       // Decode size
    return e_success;
}


/* -------------------------------------------------------------
 * Function Name : decode_secret_file_data
 * Description   : Extracts secret file content from image and writes it to output
 * Input         : decInfo → Decode structure with output file pointer
 * Return        : e_success after decoding
 * ------------------------------------------------------------- */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    unsigned char image_buffer[8];    // Buffer for each char
    char ch;

    for (long i = 0; i < decInfo->size_secret_file; i++)  // Loop for file size
    {
        if (fread(image_buffer, 1, 8, decInfo->fptr_stego_image) != 8)
            return e_failure;

        decode_byte_from_lsb(&ch, image_buffer);   // Decode one character
        fputc(ch, decInfo->fptr_output);   // Write to output file
    }

    return e_success;
}


/* -------------------------------------------------------------
 * Function Name : do_decoding
 * Description   : Coordinates all decoding steps sequentially
 * Input         : decInfo → Decode structure
 * Return        : e_success if decoding completes successfully
 * ------------------------------------------------------------- */
Status do_decoding(DecodeInfo *decInfo)
{
    // Step 1: Open files
    if (open_decode_files(decInfo) == e_failure)
    {
        printf("ERROR : Opening decode files failed.\n");
        return e_failure;
    }
    printf("INFO : Decode files opened successfully.\n");

    // Step 2: Decode magic string
    if (decode_magic_string(MAGIC_STRING, decInfo) == e_failure)
    {
        printf("ERROR : Decoding magic string failed.\n");
        return e_failure;
    }
    printf("INFO : Magic string decoded successfully.\n");

    // Step 3: Decode file extension size
    if (decode_secret_file_extn_size(decInfo) == e_failure)
    {
        printf("ERROR : Decoding secret file extension size failed.\n");
        return e_failure;
    }
    printf("INFO : Secret file extension size decoded successfully.\n");

    // Step 4: Decode file extension
    if (decode_secret_file_extn(decInfo) == e_failure)
    {
        printf("ERROR : Decoding secret file extension failed.\n");
        return e_failure;
    }
    printf("INFO : Secret file extension decoded successfully.\n");

    // Step 5: Decode file size
    if (decode_secret_file_size(decInfo) == e_failure)
    {
        printf("ERROR : Decoding secret file size failed.\n");
        return e_failure;
    }
    printf("INFO : Secret file size decoded successfully.\n");

    // Step 6: Decode file data
    if (decode_secret_file_data(decInfo) == e_failure)
    {
        printf("ERROR : Decoding secret file data failed.\n");
        return e_failure;
    }
    printf("INFO : Secret file data decoded successfully.\n");

    // Step 7: Success message
    printf("INFO : Decoding successful! Data written to %s\n", decInfo->output_fname);

    fclose(decInfo->fptr_output);       // Close output file
    fclose(decInfo->fptr_stego_image);    // Close stego image file

    return e_success;
}
