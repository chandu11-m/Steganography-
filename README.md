# Image Steganography using LSB Technique

## Overview
This project implements Image Steganography using the Least Significant Bit (LSB) technique in C. It allows users to securely encode and decode secret data inside BMP images while preserving image quality.

## Features
- Encode secret data into BMP images
- Decode hidden data from stego images
- Uses LSB algorithm for data hiding
- Simple command-line interface
- File handling and bit manipulation in C

## Technologies Used
- C Programming
- BMP Image Processing
- File Handling
- Bit Manipulation

##Sample execution 
-For encoding : ./a.out -e <.bmp file> <.txt file > <out.bmp file>(this is optional)
-For decoding : ./a.out -d <output.bmp file> <out.txt file>(this file is optional)

## How the Project Works

### Encoding Process
1. The program takes:
   - Source BMP image
   - Secret text file
   - Output image name

2. The secret data is converted into binary format.

3. The Least Significant Bits of image pixels are modified to store the secret data.

4. A new image called the stego image is generated containing the hidden data.

### Decoding Process
1. The program reads the stego image.

2. It extracts the Least Significant Bits from the image pixels.

3. The extracted binary data is converted back into the original secret message.

4. The decoded secret data is stored in an output file.
