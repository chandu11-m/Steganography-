/*
Name : M.Chandana
Date : 03-11-2025
Descripton : The project focuses on embedding secret data inside a digital image such that the changes are 
             imperceptable for the human eye.The LSB method replaces the least significant bits of pixel 
             values with message bits providing simple,effective and secure data hiding.
Sample execution: 
                    For encoding : ./a.out -e <.bmp file> <.txt file > <out.bmp file>(this is optional)
                    For decoding : ./a.out -d <output.bmp file> <out.txt file>(this file is optional)
*/

#include <stdio.h>                                                  
#include <string.h>                                                 
#include "encode.h"                                               
#include "decode.h"                                                 
#include "types.h"                                                  

/* Function declaration */
OperationType check_operation_type(char *symbol);// Function to check operation type is encode or decode

int main(int argc, char *argv[])
{
    if (argc >= 4 && check_operation_type(argv[1]) == e_encode)// Check encode or not
    {                      
        EncodeInfo enc_info;   // Declare Structure to store encoding info

        // Validate command-line arguments for encoding
        if (read_and_validate_encode_args(argv, &enc_info) == e_success)
        {
            printf("INFO   : Starting Encoding Process...\n");        

            // function call to encoding
            if (do_encoding(&enc_info) == e_success)
            {
                printf("INFO   : Encoding completed successfully.\n"); // Success message
            }
            else
            {
                printf("ERROR : Encoding failed.\n");  // Failure message
                return e_failure;   // Exit program with failure status
            }
        }
        else
        {
            printf("ERROR : Invalid arguments for encoding.\n");  // If argument validation failed
            return e_failure;   // Exit program
        }
    }

    // ---------- DECODING SECTION ----------
    else if (argc >= 3 && check_operation_type(argv[1]) == e_decode)  // check opearation is decode 
    {
        DecodeInfo dec_info;     // declaring a Structure to store decoding info

        // Validate command-line arguments for decoding
        if (read_and_validate_decode_args(argv, &dec_info) == e_success)
        {
            printf("INFO : Starting Decoding Process...\n");

            // Perform decoding
            if (do_decoding(&dec_info) == e_success)
            {
                printf("INFO : Decoding completed successfully.\n");  // Success message
            }
            else
            {
                printf("ERROR : Decoding failed.\n");  // Failure message
                return e_failure;   // Exit program with failure status
            }
        } 
        else
        {
            printf("ERROR : Invalid arguments for decoding.\n"); // Invalid arguments provided
            return e_failure;  // Exit program
        }
    }
    else
    {
        // If the user didn’t provide enough arguments or used an invalid
        printf("ERROR : Unsupported operation or insufficient arguments.\n");
        return e_failure;    // Exit with failure
    }

    return e_success;    // Program executed successfully
}

/* -------------------------------------------------------------
 * Function Name : check_operation_type
 * Description   : Checks if the operation is encoding (-e) or decoding (-d)
 * Input         : symbol → The command-line argument (argv[1])
 * Return        : e_encode, e_decode, or e_unsupported
 * ------------------------------------------------------------- */
OperationType check_operation_type(char *symbol)
{
    if (strcmp(symbol, "-e") == 0)    // Compare input with "-e"
    {
        return e_encode;  // Return encode operation
    }
    else if (strcmp(symbol, "-d") == 0)  // Compare input with "-d"
    {
        return e_decode;   // Return decode operation
    }
    else
    {
        return e_unsupported;  
         // Return unsupported for invalid flag
    }
}

