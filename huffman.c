#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CHARS 256
#define MAX_CODE_LENGTH MAX_CHARS

// Huffman tree node structure
typedef struct HuffmanNode {
    char data;                  // Character for leaf nodes
    int frequency;              // Frequency of the character
    struct HuffmanNode *left;   // Left child
    struct HuffmanNode *right;  // Right child
} HuffmanNode;

// Min-priority queue node structure
typedef struct MinHeapNode {
    HuffmanNode *node;          // Pointer to a Huffman tree node
    struct MinHeapNode *next;   // Pointer to the next node in the linked list
} MinHeapNode;

// Min-priority queue structure (implemented as a sorted linked list)
typedef struct MinHeap {
    MinHeapNode *head;
} MinHeap;

// Function to create a new Huffman node
HuffmanNode* createHuffmanNode(char data, int frequency) {
    HuffmanNode* node = (HuffmanNode*)malloc(sizeof(HuffmanNode));
    node->data = data;
    node->frequency = frequency;
    node->left = node->right = NULL;
    return node;
}

// Function to create a new MinHeap node
MinHeapNode* createMinHeapNode(HuffmanNode* huffmanNode) {
    MinHeapNode* minHeapNode = (MinHeapNode*)malloc(sizeof(MinHeapNode));
    minHeapNode->node = huffmanNode;
    minHeapNode->next = NULL;
    return minHeapNode;
}

// Function to initialize a MinHeap
MinHeap* createMinHeap() {
    MinHeap* minHeap = (MinHeap*)malloc(sizeof(MinHeap));
    minHeap->head = NULL;
    return minHeap;
}

// Function to insert a Huffman node into the MinHeap
void insertMinHeap(MinHeap* minHeap, HuffmanNode* huffmanNode) {
    MinHeapNode* newNode = createMinHeapNode(huffmanNode);
    if (!minHeap->head || huffmanNode->frequency < minHeap->head->node->frequency) {
        newNode->next = minHeap->head;
        minHeap->head = newNode;
    } else {
        MinHeapNode* current = minHeap->head;
        while (current->next && huffmanNode->frequency >= current->next->node->frequency) {
            current = current->next;
        }
        newNode->next = current->next;
        current->next = newNode;
    }
}

// Function to extract the minimum frequency Huffman node from the MinHeap
HuffmanNode* extractMin(MinHeap* minHeap) {
    if (!minHeap->head) {
        return NULL;
    }
    MinHeapNode* temp = minHeap->head;
    HuffmanNode* huffmanNode = temp->node;
    minHeap->head = minHeap->head->next;
    free(temp);
    return huffmanNode;
}

// Function to build the Huffman tree
HuffmanNode* buildHuffmanTree(int* frequencies) {
    MinHeap* minHeap = createMinHeap();
    for (int i = 0; i < MAX_CHARS; i++) {
        if (frequencies[i] > 0) {
            insertMinHeap(minHeap, createHuffmanNode((char)i, frequencies[i]));
        }
    }

    while (minHeap->head && minHeap->head->next) { // While there are at least two nodes
        HuffmanNode* left = extractMin(minHeap);
        HuffmanNode* right = extractMin(minHeap);

        HuffmanNode* newNode = createHuffmanNode('$', left->frequency + right->frequency);
        newNode->left = left;
        newNode->right = right;

        insertMinHeap(minHeap, newNode);
    }

    HuffmanNode* root = extractMin(minHeap);
    free(minHeap);
    return root;
}

// Recursive function to generate Huffman codes
void generateCodes(HuffmanNode* root, char* code, int top, char** huffmanCodes) {
    if (root->left) {
        code[top] = '0';
        generateCodes(root->left, code, top + 1, huffmanCodes);
    }

    if (root->right) {
        code[top] = '1';
        generateCodes(root->right, code, top + 1, huffmanCodes);
    }

    if (!root->left && !root->right) { // Leaf node
        code[top] = '\0';
        huffmanCodes[(unsigned char)root->data] = (char*)malloc(sizeof(char) * (strlen(code) + 1));
        strcpy(huffmanCodes[(unsigned char)root->data], code);
    }
}

// Function to free Huffman tree memory
void freeHuffmanTree(HuffmanNode* node) {
    if (node == NULL) {
        return;
    }
    freeHuffmanTree(node->left);
    freeHuffmanTree(node->right);
    free(node);
}

// Function to encode a string
char* encodeString(const char* text, char** huffmanCodes) {
    if (!text || !huffmanCodes) return NULL;

    // Calculate required buffer size
    size_t encoded_length = 0;
    for (int i = 0; i < strlen(text); i++) {
        unsigned char c = text[i];
        if (huffmanCodes[c]) {
            encoded_length += strlen(huffmanCodes[c]);
        } else {
            // Handle characters not present in the frequency map (shouldn't happen with full alphabet)
            fprintf(stderr, "Error: Character '%c' not found in Huffman codes.\n", c);
            return NULL;
        }
    }

    char* encoded_text = (char*)malloc(sizeof(char) * (encoded_length + 1));
    if (!encoded_text) {
        perror("Failed to allocate memory for encoded text");
        return NULL;
    }
    encoded_text[0] = '\0';

    for (int i = 0; i < strlen(text); i++) {
        unsigned char c = text[i];
        strcat(encoded_text, huffmanCodes[c]);
    }

    return encoded_text;
}

// Function to decode a string
char* decodeString(const char* encoded_text, HuffmanNode* root) {
    if (!encoded_text || !root) return NULL;

    size_t decoded_capacity = 1024; // Initial capacity
    char* decoded_text = (char*)malloc(sizeof(char) * decoded_capacity);
    if (!decoded_text) {
        perror("Failed to allocate memory for decoded text");
        return NULL;
    }
    decoded_text[0] = '\0';
    size_t decoded_len = 0;

    HuffmanNode* current = root;
    for (int i = 0; i < strlen(encoded_text); i++) {
        if (encoded_text[i] == '0') {
            current = current->left;
        } else {
            current = current->right;
        }

        if (!current->left && !current->right) { // Leaf node
            if (decoded_len + 1 >= decoded_capacity) {
                decoded_capacity *= 2;
                char* new_decoded_text = (char*)realloc(decoded_text, sizeof(char) * decoded_capacity);
                if (!new_decoded_text) {
                    perror("Failed to reallocate memory for decoded text");
                    free(decoded_text);
                    return NULL;
                }
                decoded_text = new_decoded_text;
            }
            decoded_text[decoded_len++] = current->data;
            decoded_text[decoded_len] = '\0'; // Null-terminate after each character for safety
            current = root; // Reset to root for next character
        }
    }
    return decoded_text;
}

int main() {
    const char* originalText = "this is an example of huffman encoding";
    printf("Original Text: \"%s\"\n", originalText);

    // 1. Calculate character frequencies
    int frequencies[MAX_CHARS] = {0};
    for (int i = 0; i < strlen(originalText); i++) {
        frequencies[(unsigned char)originalText[i]]++;
    }

    // 2. Build Huffman tree
    HuffmanNode* root = buildHuffmanTree(frequencies);
    if (!root) {
        fprintf(stderr, "Error: Huffman tree could not be built (empty or invalid input).\n");
        return 1;
    }

    // 3. Generate Huffman codes
    char* huffmanCodes[MAX_CHARS] = {NULL};
    char code[MAX_CODE_LENGTH];
    generateCodes(root, code, 0, huffmanCodes);

    printf("\nHuffman Codes:\n");
    for (int i = 0; i < MAX_CHARS; i++) {
        if (huffmanCodes[i]) {
            printf("'%c': %s\n", (char)i, huffmanCodes[i]);
        }
    }

    // 4. Encode the original string
    char* encodedText = encodeString(originalText, huffmanCodes);
    if (!encodedText) {
        fprintf(stderr, "Error: Failed to encode text.\n");
        freeHuffmanTree(root);
        for (int i = 0; i < MAX_CHARS; i++) free(huffmanCodes[i]);
        return 1;
    }
    printf("\nEncoded Text: %s\n", encodedText);

    // Calculate compression ratio (approximate, not byte-accurate as encodedText is a string of '0's and '1's)
    size_t originalBits = strlen(originalText) * 8; // Assuming 8 bits per char
    size_t encodedBits = strlen(encodedText); // Number of bits in the encoded string
    double compressionRatio = (double)originalBits / encodedBits;

    printf("Original bits: %zu\n", originalBits);
    printf("Encoded bits: %zu\n", encodedBits);
    printf("Compression Ratio (Original/Encoded): %.2f\n", compressionRatio);


    // 5. Decode the encoded string
    char* decodedText = decodeString(encodedText, root);
    if (!decodedText) {
        fprintf(stderr, "Error: Failed to decode text.\n");
        free(encodedText);
        freeHuffmanTree(root);
        for (int i = 0; i < MAX_CHARS; i++) free(huffmanCodes[i]);
        return 1;
    }
    printf("Decoded Text: \"%s\"\n", decodedText);

    // Verify if original and decoded texts match
    if (strcmp(originalText, decodedText) == 0) {
        printf("\nVerification: Original and decoded texts match!\n");
    } else {
        printf("\nVerification: Mismatch between original and decoded texts.\n");
    }

    // Clean up allocated memory
    free(encodedText);
    free(decodedText);
    freeHuffmanTree(root);
    for (int i = 0; i < MAX_CHARS; i++) {
        if (huffmanCodes[i]) {
            free(huffmanCodes[i]);
        }
    }

    return 0;
}