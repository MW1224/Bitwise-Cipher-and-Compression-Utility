// Mayra Wang

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUM_OF_TABLES  7
#define ROWS           2
#define COLUMNS        2
#define ALPHABET       "ABCDEFGHIJKLMNOPQRSTUVWXYZ ."
#define NUM_OF_CHARS   28

// helper function for the encode function
// creates a 3D table (7 2x2 tables) and fills it in with the key
void fillTables(unsigned char *key, unsigned char table[NUM_OF_TABLES][ROWS][COLUMNS]) {
  // 0 if false, true if 1 (non-zero) for each char (A-Z, space and .)
  unsigned char usedChars[NUM_OF_CHARS] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
  char usedCharsIndex = 0;
  char uniqueKey[NUM_OF_CHARS];
  char uniqueKeyIndex = 0;
  
  // fill uniqueKey first (key without duplicates)
  for (int i=0; i<strlen(key); i++) {
    // use ASCII code of character at index i in the key to match with index in usedChars
    if ((key[i] >= 65) && (key[i]<=90)) { // if character at index i in key is a letter (A-Z)
      usedCharsIndex = key[i] - 65;
    } else if (key[i] == 32) { // space (' ') character
      usedCharsIndex = key[i] - 6; // index in usedChars is 26
    } else { // '.' character, value is 46
      usedCharsIndex = key[i] - 19; // index in usedChars is 27
    }

    if (!usedChars[usedCharsIndex]) { // char at i in key not used yet
      uniqueKey[uniqueKeyIndex] = key[i];
      uniqueKeyIndex++;
    }

    usedChars[usedCharsIndex] = 1; // next time we encounter this char, it will already be used
  }
  uniqueKey[uniqueKeyIndex] = '\0';

  // fill table with uniqueKey then leftover alphabet
  uniqueKeyIndex = 0;
  usedCharsIndex = 0;
  for (int tableNum = 0; tableNum < NUM_OF_TABLES; tableNum++) {
    for (int row = 0; row < ROWS; row++) {
      for (int col = 0; col < COLUMNS; col++) {
	if (uniqueKey[uniqueKeyIndex] != '\0') { // keep filling table with uniqueKey
	  table[tableNum][row][col] = uniqueKey[uniqueKeyIndex];
	  uniqueKeyIndex++;
	} else { // fill table with rest of alphabet
	  for (int i=0; i<strlen(ALPHABET); i++) {
	    if (!usedChars[i]) { // char is not in the table yet
	      table[tableNum][row][col] = ALPHABET[i];
	      usedChars[i] = 1;
	      break;
	    }
	  }
	}
      }
    }
  }
}

// helper function for encode function (gets letter's five-bit value from the table)
unsigned char getLetterEncoded(unsigned char table[NUM_OF_TABLES][ROWS][COLUMNS], unsigned char letter) {
  for (int tableNum=0; tableNum<NUM_OF_TABLES; tableNum++) {
    for (int row=0; row<ROWS; row++) {
      for (int col=0; col<COLUMNS; col++) {
	if (table[tableNum][row][col] == letter) {
	  return ((tableNum << 2) | (row << 1) | col); // 5-bit value using key
	}
      }
    }
  }

  return -1; // in case of error (which should not happen if valid key/message)
}

unsigned short encode(unsigned char *message, unsigned char *key, unsigned char *encodedMessage) {
  unsigned char table[NUM_OF_TABLES][ROWS][COLUMNS]; // 7 2x2 tables
  fillTables(key, table);
  unsigned short length = 0;

  // for each character in message, set the encodedMessage at same index to its five-bit value
  for (int i=0; i<strlen(message); i++) {
    encodedMessage[i] = getLetterEncoded(table, message[i]);
    length++;
  }

  return length;
}

unsigned short compress(unsigned char *encodedMessage, unsigned short encodedMessageSize, unsigned char *compressedMessage) {
  const unsigned char maxBits = 8; // compresses into 8 bits
  const unsigned char encodedBits = 5; // originally 5 bits for each character
  // masks from 0b00000000 00000000 to 0b11111111 11111111 (but in decimal format)
  const unsigned short masks[] = {0,1,3,7,15,31,63,127,255,511,1023,2047,4095,8191,16383,32767,65535};
  unsigned short size = -1;
  unsigned short tempBits = 0; // stores all leftover bits not yet in compressedMessage (int so 4 bytes/32 bits)
  unsigned char tempBitsSize = 0;

  for (int i=0; i<encodedMessageSize; i++) {
    // shift bits in tempBits left 5 bits to make room for the next 5-bit value
    tempBits = ((tempBits<<encodedBits) | encodedMessage[i]);
    tempBitsSize += encodedBits;

    // once have at least 8 bits, add a byte to the compressed message
    if (tempBitsSize >= maxBits) {
      size++;
      // set first 8 bits to compressedMessage at index size
      compressedMessage[size] = tempBits >> (tempBitsSize - maxBits);
      // remove the appropriate bits from the front of tempBits by using appropriate mask
      tempBits = masks[tempBitsSize-maxBits] & tempBits;
      tempBitsSize -= maxBits;
    }
  }

  if (tempBitsSize > 0) { // leftover bits (not multiple of 8)
      size++;
      compressedMessage[size] = tempBits << (maxBits - tempBitsSize);
  }
  
  return size + 1; // add one since index of last item is one less than actual size
}

unsigned short decompress(unsigned char *compressedMessage, unsigned short compressedMessageSize, unsigned char *decompressedMessage) {
  const unsigned char maxBits = 5;
  const unsigned char compressedBits = 8;
  // masks from 0b00000000 to 0b01111111 (but in decimal format)
  const unsigned char masks[] = {0,1,3,7,15,31,63,127};
  unsigned short size = -1;
  unsigned short tempBits = 0;
  unsigned char tempBitsSize = 0;

  for (int i=0; i<compressedMessageSize; i++) {
    // shift bits left 8 to make room for next byte (8 bits)
    tempBits = ((tempBits << compressedBits) | compressedMessage[i]);
    tempBitsSize += compressedBits;

    // keep taking out the first five bits and adding them as an element to decompressedMessage if
    // tempBits contains more than 5 bits to do so
    while (tempBitsSize >= maxBits) {
      size++;
      // shift bits appropriately to right to access first five bits
      decompressedMessage[size] = tempBits >> (tempBitsSize - maxBits);
      // use appropriate mask (depending on tempBitsSize) to remove the five bits
      tempBits = masks[tempBitsSize - maxBits] & tempBits;
      tempBitsSize -= maxBits;
    }
  }

  return size + 1;
}

unsigned short decode(unsigned char *decompressedMessage, unsigned short decompressedMessageSize, unsigned char *key, unsigned char *decodedMessage) {
  unsigned char table[NUM_OF_TABLES][ROWS][COLUMNS];
  fillTables(key, table);
  unsigned short length = 0;
  unsigned char tableNum, row, col;

  for (int i=0; i<decompressedMessageSize; i++) {
    tableNum = decompressedMessage[i] >> 2; // ###xx>>2 = ###
    row = (decompressedMessage[i] >> 1) & 1; // (xxx#x>>1) & 1 = xxx# & 1 = #
    col = decompressedMessage[i] & 1; // xxxx# & 1 = #

    // set the character in decodedMessage at index i to its character through the table
    decodedMessage[i] = table[tableNum][row][col];
    length++;
  }

  return length;
}

int main() {
  unsigned char   *keys[3] = {"THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG.", "BASIC", ""};
  unsigned char   *originalMessage[3] = {
	        "SECRET MESSAGE HERE.",
	        "FLASH DRIVE HIDDEN UNDER VENT IN BEDROOM.",
	        "TARGET ARRIVING ON FEB NINE AT ELEVEN FIFTEEN AT THE PALACE HOTEL. BRING BACKUP." };
  
  for (int k=0; k<3; k++) {
    printf("\n\n\n========================================================\nUSING KEY:");
    printf("\"%s\"\n========================================================\n", keys[k]);
    for (int m=0; m<3; m++) {
      unsigned short   messageSize = strlen(originalMessage[m]);
      unsigned short   encodedMessageSize, compressedMessageSize, decodedMessageSize, decompressedMessageSize;
      unsigned char    encodedMessage[messageSize];
      unsigned char    compressedMessage[messageSize];
      unsigned char    decompressedMessage[messageSize];
      unsigned char    decodedMessage[messageSize];

      // Display the original message
      printf("\nHere is the original message of %d characters: \n%s\n", messageSize, originalMessage[m]);

      // Encode the original message and write it to the encodedMessage array,
      // returning the number of encoded bytes
      encodedMessageSize = encode(originalMessage[m], keys[k], encodedMessage);

      // Display the encoded message
      printf("\nHere is the encoded message of %d bytes: \n", encodedMessageSize);
      for (int i=0; i<encodedMessageSize; i++) {
	if ((encodedMessage[i]&0b11111) > 15) printf("1"); else printf("0");
	if ((encodedMessage[i]&0b01111) > 7) printf("1"); else printf("0");
	if ((encodedMessage[i]&0b00111) > 3) printf("1"); else printf("0");
	if ((encodedMessage[i]&0b00011) > 1) printf("1"); else printf("0");
	if ((encodedMessage[i]&0b00001) > 0) printf("1"); else printf("0");
	printf("  ");
      }
      printf("\n");

      // Now compress the encoded message into the compressedMessage array,
      // returning the number of required 8-bit bytes
      compressedMessageSize = compress(encodedMessage, encodedMessageSize, compressedMessage);

      // Display the compressed message
      printf("\nHere is the compressed message of %d bytes:\n", compressedMessageSize);
      for (int i=0; i<compressedMessageSize; i++) {
      	printf("%d, ", compressedMessage[i]);
      }
      printf("\n");

      // Now decompress the compressed message back into 5-bit bytes
      decompressedMessageSize = decompress(compressedMessage, compressedMessageSize, decompressedMessage);

      // Display the decompressed message
      printf("\nHere is the decompressed message of %d bytes:\n", decompressedMessageSize);
      for (int i=0; i<decompressedMessageSize; i++) {
      	printf("%d, ", decompressedMessage[i]);
      }
      printf("\n");

      // Now decode the original message and write it to the decodedMessage array,
      // returning the number of decoded bytes
      decodedMessageSize = decode(decompressedMessage, decompressedMessageSize, keys[k], decodedMessage);

      // Display the decoded message
      printf("\nHere is the decoded message of %d characters:\n", decodedMessageSize);
      for (int i=0; i<decodedMessageSize; i++) {
      	printf("%c", decodedMessage[i]);
      }
      printf("\n\n--------------------------------------------------------\n");
    }
  }
}
